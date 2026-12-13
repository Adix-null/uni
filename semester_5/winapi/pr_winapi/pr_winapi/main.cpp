#define NOMINMAX
#include <windows.h>
#include <cstring>
#include <string>

#include "TaskManager/taskcore.h"
#include "taskmanager_ui.h"

namespace
{
template <typename Function>
bool ResolveTaskCoreExport(HMODULE module, const char* name, Function& function)
{
    const FARPROC address = GetProcAddress(module, name);
    static_assert(sizeof(address) == sizeof(function));
    std::memcpy(&function, &address, sizeof(function));
    return function != nullptr;
}

bool LoadTaskCore(HMODULE& module, TaskCoreApi& api, const char*& failedStep)
{
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    if (length == 0 || length >= ARRAYSIZE(path))
    {
        failedStep = "GetModuleFileName";
        return false;
    }

    wchar_t* lastSlash = wcsrchr(path, L'\\');
    if (!lastSlash || wcslen(path) + wcslen(L"TaskManager.dll") >= ARRAYSIZE(path))
    {
        failedStep = "Build TaskManager.dll path";
        return false;
    }
    *(lastSlash + 1) = L'\0';
    wcscat(path, L"TaskManager.dll");

    failedStep = "LoadLibrary(TaskManager.dll)";
    module = LoadLibraryW(path);
    if (!module)
    {
        return false;
    }

#define RESOLVE_TASKCORE(member, exportName) \
    if (!ResolveTaskCoreExport(module, exportName, api.member)) \
    { \
        failedStep = exportName; \
        FreeLibrary(module); \
        module = nullptr; \
        return false; \
    }

    RESOLVE_TASKCORE(enumerateProcesses, "TmEnumerateProcesses")
    RESOLVE_TASKCORE(getProcessImagePath, "TmGetProcessImagePath")
    RESOLVE_TASKCORE(formatMemory, "TmFormatMemory")
    RESOLVE_TASKCORE(formatLifetime, "TmFormatLifetime")
    RESOLVE_TASKCORE(compareProcesses, "TmCompareProcesses")
    RESOLVE_TASKCORE(terminateProcess, "TmTerminateProcess")

#undef RESOLVE_TASKCORE
    return true;
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand)
{
    HMODULE taskCoreModule = nullptr;
    TaskCoreApi taskCore;
    const char* failedStep = nullptr;
    if (!LoadTaskCore(taskCoreModule, taskCore, failedStep))
    {
        const std::string message = std::string("Could not load TaskManager.dll (")
            + (failedStep ? failedStep : "unknown step")
            + ").\nMake sure it is in the same folder as the executable.";
        MessageBoxA(nullptr, message.c_str(), "Task Manager", MB_OK | MB_ICONERROR);
        return 1;
    }

    const int result = RunTaskManagerUI(instance, showCommand, taskCore);
    FreeLibrary(taskCoreModule);
    return result;
}
