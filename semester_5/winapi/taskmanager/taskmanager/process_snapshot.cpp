#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "process_snapshot.h"

#include <strsafe.h>

namespace
{
ProcessSnapshotResult SnapshotFailure(const TCHAR* operation, DWORD error)
{
    return { ProcessSnapshotStatus::failed, error, operation };
}

std::basic_string<TCHAR> CsvField(const TCHAR* value)
{
    std::basic_string<TCHAR> field = _T("\"");
    for (const TCHAR* character = value; *character; ++character)
    {
        if (*character == _T('"'))
        {
            field += _T("\"\"");
        }
        else
        {
            field += *character;
        }
    }
    field += _T("\"");
    return field;
}

bool WriteLogBytes(HANDLE file, const void* data, size_t byteCount)
{
    const BYTE* current = static_cast<const BYTE*>(data);
    while (byteCount > 0)
    {
        const DWORD chunkSize = static_cast<DWORD>(
            std::min<size_t>(byteCount, MAXDWORD));
        DWORD written = 0;
        if (!WriteFile(file, current, chunkSize, &written, nullptr))
        {
            return false;
        }
        if (written == 0)
        {
            SetLastError(ERROR_WRITE_FAULT);
            return false;
        }
        current += written;
        byteCount -= written;
    }
    return true;
}
}

ProcessSnapshotResult AppendProcessSnapshot(
    HWND owner,
    const std::vector<ProcessSnapshotRow>& rows)
{
    std::vector<TCHAR> filePath(32768, 0);
    StringCchCopy(filePath.data(), filePath.size(), _T("process_snapshot.log"));

    OPENFILENAME dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = _T("Log files (*.log)\0*.log\0Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0\0");
    dialog.lpstrFile = filePath.data();
    dialog.nMaxFile = static_cast<DWORD>(filePath.size());
    dialog.lpstrDefExt = _T("log");
    dialog.lpstrTitle = _T("Append process snapshot");
    dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetSaveFileName(&dialog))
    {
        const DWORD dialogError = CommDlgExtendedError();
        return dialogError
            ? SnapshotFailure(_T("Could not open snapshot file dialog"), dialogError)
            : ProcessSnapshotResult{ ProcessSnapshotStatus::cancelled, ERROR_SUCCESS, nullptr };
    }

    HANDLE file = CreateFile(
        filePath.data(),
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        return SnapshotFailure(_T("Could not open snapshot log"), GetLastError());
    }

    LARGE_INTEGER fileSize{};
    if (!GetFileSizeEx(file, &fileSize))
    {
        const DWORD error = GetLastError();
        CloseHandle(file);
        return SnapshotFailure(_T("Could not inspect snapshot log"), error);
    }
    if (fileSize.QuadPart == 0)
    {
        const BYTE unicodeBom[] = { 0xFF, 0xFE };
        if (!WriteLogBytes(file, unicodeBom, sizeof(unicodeBom)))
        {
            const DWORD error = GetLastError();
            CloseHandle(file);
            return SnapshotFailure(_T("Could not write snapshot log"), error);
        }
    }

    SYSTEMTIME now{};
    GetLocalTime(&now);
    TCHAR timestamp[32]{};
    StringCchPrintf(timestamp, ARRAYSIZE(timestamp),
        _T("%04u-%02u-%02u %02u:%02u:%02u"),
        now.wYear, now.wMonth, now.wDay,
        now.wHour, now.wMinute, now.wSecond);

    std::basic_ostringstream<TCHAR> contents;
    contents << _T("Snapshot,") << CsvField(timestamp) << _T("\r\n")
        << _T("Process,PID,Memory,Threads,Parent PID,Lifetime\r\n");
    for (const ProcessSnapshotRow& row : rows)
    {
        contents << CsvField(row.name.c_str()) << _T(",")
            << row.processId << _T(",")
            << CsvField(row.memory.c_str()) << _T(",")
            << row.threadCount << _T(",")
            << row.parentProcessId << _T(",")
            << CsvField(row.lifetime.c_str()) << _T("\r\n");
    }

    const std::basic_string<TCHAR> text = contents.str();
    if (!WriteLogBytes(file, text.data(), text.size() * sizeof(TCHAR)))
    {
        const DWORD error = GetLastError();
        CloseHandle(file);
        return SnapshotFailure(_T("Could not write snapshot log"), error);
    }

    CloseHandle(file);
    return { ProcessSnapshotStatus::appended, ERROR_SUCCESS, nullptr };
}
