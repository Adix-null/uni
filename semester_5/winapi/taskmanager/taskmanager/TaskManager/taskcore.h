#pragma once

#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

enum TmColumn
{
    TM_COLUMN_NAME = 0,
    TM_COLUMN_PID = 1,
    TM_COLUMN_MEMORY = 2,
    TM_COLUMN_THREADS = 3,
    TM_COLUMN_PARENT_PID = 4,
    TM_COLUMN_LIFETIME = 5,
    TM_COLUMN_COUNT = 6
};

typedef struct TmProcess
{
    DWORD processId;
    DWORD parentProcessId;
    DWORD threadCount;
    WCHAR name[MAX_PATH];
    ULONGLONG memoryBytes;
    ULONGLONG lifetimeSeconds;
    BOOL hasMemory;
    BOOL hasLifetime;
} TmProcess;

UINT TmEnumerateProcesses(TmProcess* buffer, UINT capacity, DWORD* error);

BOOL TmGetProcessImagePath(DWORD processId, WCHAR* buffer, UINT bufferChars);

void TmFormatMemory(ULONGLONG bytes, WCHAR* buffer, UINT bufferChars);
void TmFormatLifetime(ULONGLONG totalSeconds, WCHAR* buffer, UINT bufferChars);

int TmCompareProcesses(const TmProcess* left, const TmProcess* right, int column, BOOL ascending);
BOOL TmTerminateProcess(DWORD processId, DWORD* error);

#ifdef __cplusplus
}

struct TaskCoreApi
{
    UINT (*enumerateProcesses)(TmProcess*, UINT, DWORD*) = nullptr;
    BOOL (*getProcessImagePath)(DWORD, WCHAR*, UINT) = nullptr;
    void (*formatMemory)(ULONGLONG, WCHAR*, UINT) = nullptr;
    void (*formatLifetime)(ULONGLONG, WCHAR*, UINT) = nullptr;
    int (*compareProcesses)(const TmProcess*, const TmProcess*, int, BOOL) = nullptr;
    BOOL (*terminateProcess)(DWORD, DWORD*) = nullptr;
};
#endif
