#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <wchar.h>
#include <strsafe.h>

#include "taskcore.h"

#define TM_EXPORT extern "C" __declspec(dllexport)

namespace
{
template <typename T>
int CompareValues(T left, T right)
{
    return left < right ? -1 : (left > right ? 1 : 0);
}

bool CalculateLifetimeSeconds(const FILETIME& creationTime, const FILETIME& currentTime, ULONGLONG& totalSeconds)
{
    ULARGE_INTEGER creation{};
    creation.LowPart = creationTime.dwLowDateTime;
    creation.HighPart = creationTime.dwHighDateTime;

    ULARGE_INTEGER current{};
    current.LowPart = currentTime.dwLowDateTime;
    current.HighPart = currentTime.dwHighDateTime;
    if (current.QuadPart < creation.QuadPart)
    {
        return false;
    }

    totalSeconds = (current.QuadPart - creation.QuadPart) / 10000000ULL;
    return true;
}

void ReadProcessMetrics(TmProcess& process, const FILETIME& currentTime)
{
    HANDLE processHandle = OpenProcess(
        PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, process.processId);
    if (!processHandle)
    {
        return;
    }

    PROCESS_MEMORY_COUNTERS_EX memoryCounters{};
    memoryCounters.cb = static_cast<DWORD>(sizeof(memoryCounters));
    if (GetProcessMemoryInfo(
            processHandle,
            reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memoryCounters),
            static_cast<DWORD>(sizeof(memoryCounters))))
    {
        process.memoryBytes = memoryCounters.WorkingSetSize;
        process.hasMemory = TRUE;
    }

    FILETIME creationTime{};
    FILETIME exitTime{};
    FILETIME kernelTime{};
    FILETIME userTime{};
    ULONGLONG seconds = 0;
    if (GetProcessTimes(processHandle, &creationTime, &exitTime, &kernelTime, &userTime) &&
        CalculateLifetimeSeconds(creationTime, currentTime, seconds))
    {
        process.lifetimeSeconds = seconds;
        process.hasLifetime = TRUE;
    }
    CloseHandle(processHandle);
}

bool IsValueAvailable(const TmProcess& process, int column)
{
    switch (column)
    {
    case TM_COLUMN_MEMORY:
        return process.hasMemory != FALSE;
    case TM_COLUMN_LIFETIME:
        return process.hasLifetime != FALSE;
    default:
        return true;
    }
}

int CompareAscending(const TmProcess& left, const TmProcess& right, int column)
{
    switch (column)
    {
    case TM_COLUMN_NAME:
        return CompareValues(_wcsicmp(left.name, right.name), 0);
    case TM_COLUMN_PID:
        return CompareValues(left.processId, right.processId);
    case TM_COLUMN_MEMORY:
        return CompareValues(left.memoryBytes, right.memoryBytes);
    case TM_COLUMN_THREADS:
        return CompareValues(left.threadCount, right.threadCount);
    case TM_COLUMN_PARENT_PID:
        return CompareValues(left.parentProcessId, right.parentProcessId);
    case TM_COLUMN_LIFETIME:
        return CompareValues(left.lifetimeSeconds, right.lifetimeSeconds);
    default:
        return 0;
    }
}
}

TM_EXPORT UINT TmEnumerateProcesses(TmProcess* buffer, UINT capacity, DWORD* error)
{
    if (error)
    {
        *error = ERROR_SUCCESS;
    }

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        if (error)
        {
            *error = GetLastError();
        }
        return 0;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (!Process32FirstW(snapshot, &entry))
    {
        if (error)
        {
            *error = GetLastError();
        }
        CloseHandle(snapshot);
        return 0;
    }

    FILETIME currentTime{};
    GetSystemTimeAsFileTime(&currentTime);

    UINT total = 0;
    do
    {
        if (total < capacity && buffer)
        {
            TmProcess& process = buffer[total];
            process = TmProcess{};
            process.processId = entry.th32ProcessID;
            process.parentProcessId = entry.th32ParentProcessID;
            process.threadCount = entry.cntThreads;
            StringCchCopyW(process.name, ARRAYSIZE(process.name), entry.szExeFile);
            ReadProcessMetrics(process, currentTime);
        }
        ++total;
    } while (Process32NextW(snapshot, &entry));

    const DWORD lastError = GetLastError();
    CloseHandle(snapshot);
    if (lastError != ERROR_NO_MORE_FILES)
    {
        if (error)
        {
            *error = lastError;
        }
        return 0;
    }
    return total;
}

TM_EXPORT BOOL TmGetProcessImagePath(DWORD processId, WCHAR* buffer, UINT bufferChars)
{
    if (!buffer || bufferChars == 0)
    {
        return FALSE;
    }

    HANDLE processHandle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!processHandle)
    {
        return FALSE;
    }
    DWORD length = bufferChars;
    const BOOL result = QueryFullProcessImageNameW(processHandle, 0, buffer, &length);
    CloseHandle(processHandle);
    return result;
}

TM_EXPORT void TmFormatMemory(ULONGLONG bytes, WCHAR* buffer, UINT bufferChars)
{
    const unsigned long long tenthsOfMegabyte = (bytes * 10 + 524288) / 1048576;
    StringCchPrintfW(buffer, bufferChars, L"%llu.%llu MB", tenthsOfMegabyte / 10, tenthsOfMegabyte % 10);
}

TM_EXPORT void TmFormatLifetime(ULONGLONG totalSeconds, WCHAR* buffer, UINT bufferChars)
{
    const unsigned long long days = totalSeconds / 86400;
    const unsigned long long hours = (totalSeconds / 3600) % 24;
    const unsigned long long minutes = (totalSeconds / 60) % 60;
    const unsigned long long seconds = totalSeconds % 60;
    if (days > 0)
    {
        StringCchPrintfW(buffer, bufferChars, L"%llud %02llu:%02llu:%02llu", days, hours, minutes, seconds);
    }
    else
    {
        StringCchPrintfW(buffer, bufferChars, L"%02llu:%02llu:%02llu", hours, minutes, seconds);
    }
}

TM_EXPORT int TmCompareProcesses(const TmProcess* left, const TmProcess* right, int column, BOOL ascending)
{
    if (!left || !right)
    {
        return 0;
    }

    const bool leftAvailable = IsValueAvailable(*left, column);
    const bool rightAvailable = IsValueAvailable(*right, column);
    if (leftAvailable != rightAvailable)
    {
        return leftAvailable ? -1 : 1;
    }
    if (!leftAvailable)
    {
        return 0;
    }

    const int result = CompareAscending(*left, *right, column);
    return ascending ? result : -result;
}

TM_EXPORT BOOL TmTerminateProcess(DWORD processId, DWORD* error)
{
    if (error)
    {
        *error = ERROR_SUCCESS;
    }

    if (processId <= 4 || processId == GetCurrentProcessId())
    {
        if (error)
        {
            *error = ERROR_ACCESS_DENIED;
        }
        return FALSE;
    }

    HANDLE processHandle = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
    if (!processHandle)
    {
        if (error)
        {
            *error = GetLastError();
        }
        return FALSE;
    }

    const BOOL terminated = TerminateProcess(processHandle, 1);
    const DWORD terminateError = terminated ? ERROR_SUCCESS : GetLastError();
    CloseHandle(processHandle);
    if (error)
    {
        *error = terminateError;
    }
    return terminated;
}
