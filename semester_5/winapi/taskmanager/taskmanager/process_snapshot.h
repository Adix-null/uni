#pragma once

#include <windows.h>
#include <tchar.h>
#include <string>
#include <vector>

struct ProcessSnapshotRow
{
    std::basic_string<TCHAR> name;
    DWORD processId;
    std::basic_string<TCHAR> memory;
    DWORD threadCount;
    DWORD parentProcessId;
    std::basic_string<TCHAR> lifetime;
};

enum class ProcessSnapshotStatus
{
    appended,
    cancelled,
    failed
};

struct ProcessSnapshotResult
{
    ProcessSnapshotStatus status;
    DWORD error;
    const TCHAR* operation;
};

ProcessSnapshotResult AppendProcessSnapshot(
    HWND owner,
    const std::vector<ProcessSnapshotRow>& rows);
