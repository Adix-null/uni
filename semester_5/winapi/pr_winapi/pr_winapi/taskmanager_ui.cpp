// Window, controls, and process-list presentation.
#define NOMINMAX
#include <windows.h>
#include <tchar.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <algorithm>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <gdiplus.h>

#include "resource.h"
#include "taskmanager_ui.h"

struct ProcessInfo
{
    TmProcess core;
    std::basic_string<TCHAR> memory;
    std::basic_string<TCHAR> lifetime;
    ULONGLONG sequence = 0;
};

static TCHAR szWindowClass[] = _T("DesktopApp");
static TCHAR szTitle[] = _T("Task Manager - Processes");
HINSTANCE hInst;
HWND hListView = NULL;
HWND hStatus = NULL;
HWND hEndProcessButton = NULL;
HWND hSnapshotButton = NULL;
TaskCoreApi g_core;

static constexpr UINT_PTR kRefreshTimerId = 1;
static constexpr UINT kRefreshIntervalMs = 1000;
static constexpr int kBottomBarHeight = 42;
static constexpr int kButtonHeight = 26;
static constexpr int kEndButtonWidth = 112;
static constexpr int kSnapshotButtonWidth = 132;
static constexpr int kButtonGap = 8;
static constexpr int kWindowMargin = 8;
static constexpr int kLastColumnIndex = 5;
static constexpr int kMinimumLastColumnWidth = 130;
static constexpr int kNoSortColumn = -1;
static constexpr int kSortIconSize = 12;
static constexpr int kSortArrowMargin = 8;
static constexpr UINT_PTR kHeaderSubclassId = 1;
static constexpr int kEndProcessButtonId = 1001;
static constexpr int kSnapshotButtonId = 1002;

Gdiplus::Bitmap* g_sortUpIcon = nullptr;
Gdiplus::Bitmap* g_sortDownIcon = nullptr;
Gdiplus::Bitmap* g_sortNoneIcon = nullptr;
HIMAGELIST g_processIcons = NULL;
std::unordered_map<std::basic_string<TCHAR>, int> g_iconIndexByPath;

Gdiplus::Bitmap* LoadPngResource(int resourceId)
{
    HRSRC resource = FindResource(hInst, MAKEINTRESOURCE(resourceId), RT_RCDATA);
    if (!resource)
    {
        return nullptr;
    }
    HGLOBAL loaded = LoadResource(hInst, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    if (!data)
    {
        return nullptr;
    }

    IStream* stream = SHCreateMemStream(
        static_cast<const BYTE*>(data), SizeofResource(hInst, resource));
    if (!stream)
    {
        return nullptr;
    }
    Gdiplus::Bitmap* bitmap = Gdiplus::Bitmap::FromStream(stream);
    stream->Release();
    if (bitmap && bitmap->GetLastStatus() != Gdiplus::Ok)
    {
        delete bitmap;
        return nullptr;
    }
    return bitmap;
}

int GetProcessIconIndex(DWORD processId)
{
    if (!g_processIcons)
    {
        return I_IMAGENONE;
    }

    TCHAR path[MAX_PATH * 2]{};
    if (!g_core.getProcessImagePath(processId, path, ARRAYSIZE(path)))
    {
        return I_IMAGENONE;
    }

    const auto cached = g_iconIndexByPath.find(path);
    if (cached != g_iconIndexByPath.end())
    {
        return cached->second;
    }

    int index = I_IMAGENONE;
    SHFILEINFO info{};
    if (SHGetFileInfo(path, 0, &info, sizeof(info), SHGFI_ICON | SHGFI_SMALLICON) && info.hIcon)
    {
        const int added = ImageList_AddIcon(g_processIcons, info.hIcon);
        if (added != -1)
        {
            index = added;
        }
        DestroyIcon(info.hIcon);
    }
    g_iconIndexByPath.emplace(path, index);
    return index;
}

std::unordered_map<DWORD, ProcessInfo> g_processes;
ULONGLONG g_nextSequence = 0;
int g_sortColumn = kNoSortColumn;
bool g_sortAscending = true;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void UpdateActionButtons();
void EndSelectedProcess(HWND owner);
void SaveProcessSnapshot(HWND owner);

void SetStatusText(const TCHAR* text)
{
    if (!hStatus)
    {
        return;
    }

    TCHAR current[128]{};
    GetWindowText(hStatus, current, ARRAYSIZE(current));
    if (_tcscmp(current, text) != 0)
    {
        SetWindowText(hStatus, text);
    }
}

void SetStatusError(const TCHAR* operation, DWORD error)
{
    std::basic_ostringstream<TCHAR> message;
    message << operation << _T(" (Windows error ") << error << _T(").");
    const std::basic_string<TCHAR> text = message.str();
    SetStatusText(text.c_str());
}

std::basic_string<TCHAR> FormatNumber(DWORD value)
{
    std::basic_ostringstream<TCHAR> text;
    text << value;
    return text.str();
}

std::basic_string<TCHAR> FormatMemory(ULONGLONG bytes)
{
    TCHAR text[64]{};
    g_core.formatMemory(bytes, text, ARRAYSIZE(text));
    return text;
}

std::basic_string<TCHAR> FormatLifetime(ULONGLONG totalSeconds)
{
    TCHAR text[64]{};
    g_core.formatLifetime(totalSeconds, text, ARRAYSIZE(text));
    return text;
}

void SetListViewCellIfChanged(int row, int column, const std::basic_string<TCHAR>& value)
{
    TCHAR current[512]{};
    ListView_GetItemText(hListView, row, column, current, ARRAYSIZE(current));
    if (_tcscmp(current, value.c_str()) != 0)
    {
        std::basic_string<TCHAR> mutableValue = value;
        ListView_SetItemText(hListView, row, column, mutableValue.data());
    }
}

void ResizeLastColumn()
{
    if (!hListView)
    {
        return;
    }

    RECT clientRect{};
    if (!GetClientRect(hListView, &clientRect))
    {
        return;
    }

    int fixedWidth = 0;
    for (int column = 0; column < kLastColumnIndex; ++column)
    {
        fixedWidth += ListView_GetColumnWidth(hListView, column);
    }

    const int availableWidth = clientRect.right - clientRect.left - fixedWidth;
    const int width = std::max(kMinimumLastColumnWidth, availableWidth);
    if (width != ListView_GetColumnWidth(hListView, kLastColumnIndex))
    {
        ListView_SetColumnWidth(hListView, kLastColumnIndex, width);
    }
}

template <typename T>
int CompareValues(T left, T right)
{
    return left < right ? -1 : (left > right ? 1 : 0);
}

int CompareProcesses(const ProcessInfo& left, const ProcessInfo& right)
{
    if (g_sortColumn != kNoSortColumn)
    {
        const int result = g_core.compareProcesses(
            &left.core, &right.core, g_sortColumn, g_sortAscending);
        if (result != 0)
        {
            return result;
        }
    }
    return CompareValues(left.sequence, right.sequence);
}

int CompareProcessIds(DWORD leftId, DWORD rightId)
{
    const auto left = g_processes.find(leftId);
    const auto right = g_processes.find(rightId);
    if (left == g_processes.end() || right == g_processes.end())
    {
        return 0;
    }
    return CompareProcesses(left->second, right->second);
}

int CALLBACK CompareListViewRows(LPARAM left, LPARAM right, LPARAM)
{
    return CompareProcessIds(static_cast<DWORD>(left), static_cast<DWORD>(right));
}

DWORD GetRowProcessId(int row)
{
    LVITEM item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    return ListView_GetItem(hListView, &item) ? static_cast<DWORD>(item.lParam) : 0;
}

void UpdateActionButtons()
{
    const int selectedRow = ListView_GetNextItem(hListView, -1, LVNI_SELECTED);
    if (hEndProcessButton)
    {
        EnableWindow(hEndProcessButton, selectedRow >= 0);
    }
}

void EndSelectedProcess(HWND owner)
{
    const int row = ListView_GetNextItem(hListView, -1, LVNI_SELECTED);
    if (row < 0)
    {
        return;
    }

    const DWORD processId = GetRowProcessId(row);
    const auto process = g_processes.find(processId);
    if (process == g_processes.end())
    {
        SetStatusText(_T("The selected process is no longer available."));
        return;
    }

    std::basic_ostringstream<TCHAR> prompt;
    prompt << _T("End ") << process->second.core.name
        << _T(" (PID ") << processId
        << _T(")? Unsaved data may be lost.");
    if (MessageBox(owner, prompt.str().c_str(), _T("End process"),
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
    {
        return;
    }

    DWORD error = ERROR_SUCCESS;
    if (!g_core.terminateProcess(processId, &error))
    {
        SetStatusError(_T("Could not end process"), error);
        return;
    }
    SetStatusText(_T("Termination request sent."));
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
        if (!WriteFile(file, current, chunkSize, &written, nullptr) || written == 0)
        {
            if (GetLastError() == ERROR_SUCCESS)
            {
                SetLastError(ERROR_WRITE_FAULT);
            }
            return false;
        }
        current += written;
        byteCount -= written;
    }
    return true;
}

void SaveProcessSnapshot(HWND owner)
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
        if (dialogError != 0)
        {
            SetStatusError(_T("Could not open snapshot file dialog"), dialogError);
        }
        return;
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
        SetStatusError(_T("Could not open snapshot log"), GetLastError());
        return;
    }

    LARGE_INTEGER fileSize{};
    if (!GetFileSizeEx(file, &fileSize))
    {
        const DWORD error = GetLastError();
        CloseHandle(file);
        SetStatusError(_T("Could not inspect snapshot log"), error);
        return;
    }
    if (fileSize.QuadPart == 0)
    {
        const BYTE unicodeBom[] = { 0xFF, 0xFE };
        if (!WriteLogBytes(file, unicodeBom, sizeof(unicodeBom)))
        {
            const DWORD error = GetLastError();
            CloseHandle(file);
            SetStatusError(_T("Could not write snapshot log"), error);
            return;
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
    const int count = ListView_GetItemCount(hListView);
    for (int row = 0; row < count; ++row)
    {
        const DWORD processId = GetRowProcessId(row);
        const auto process = g_processes.find(processId);
        if (process == g_processes.end())
        {
            continue;
        }

        const ProcessInfo& info = process->second;
        contents << CsvField(info.core.name) << _T(",")
            << processId << _T(",")
            << CsvField(info.memory.c_str()) << _T(",")
            << info.core.threadCount << _T(",")
            << info.core.parentProcessId << _T(",")
            << CsvField(info.lifetime.c_str()) << _T("\r\n");
    }

    const std::basic_string<TCHAR> text = contents.str();
    if (!WriteLogBytes(file, text.data(), text.size() * sizeof(TCHAR)))
    {
        const DWORD error = GetLastError();
        CloseHandle(file);
        SetStatusError(_T("Could not write snapshot log"), error);
        return;
    }

    CloseHandle(file);
    SetStatusText(_T("Snapshot appended to the selected log file."));
}

bool IsListSorted()
{
    const int count = ListView_GetItemCount(hListView);
    for (int row = 0; row + 1 < count; ++row)
    {
        if (CompareProcessIds(GetRowProcessId(row), GetRowProcessId(row + 1)) > 0)
        {
            return false;
        }
    }
    return true;
}

void SortProcessRows(bool force)
{
    if (force || !IsListSorted())
    {
        ListView_SortItems(hListView, CompareListViewRows, 0);
    }
}

void DrawSortArrow(HWND header)
{
    HDC hdc = GetDC(header);
    if (!hdc)
    {
        return;
    }

    Gdiplus::Graphics graphics(hdc);
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    const int count = Header_GetItemCount(header);
    for (int column = 0; column < count; ++column)
    {
        RECT item{};
        if (!Header_GetItemRect(header, column, &item))
        {
            continue;
        }

        Gdiplus::Bitmap* icon = g_sortNoneIcon;
        if (column == g_sortColumn)
        {
            icon = g_sortAscending ? g_sortUpIcon : g_sortDownIcon;
        }
        if (!icon || item.right - item.left < kSortIconSize + 2 * kSortArrowMargin)
        {
            continue;
        }

        graphics.SetClip(Gdiplus::Rect(
            item.left, item.top, item.right - item.left, item.bottom - item.top));
        graphics.DrawImage(
            icon,
            static_cast<INT>(item.right - kSortArrowMargin - kSortIconSize),
            static_cast<INT>((item.top + item.bottom - kSortIconSize) / 2),
            kSortIconSize,
            kSortIconSize);
    }
    ReleaseDC(header, hdc);
}

LRESULT CALLBACK HeaderSubclassProc(
    HWND header,
    UINT message,
    WPARAM wParam,
    LPARAM lParam,
    UINT_PTR,
    DWORD_PTR)
{
    const LRESULT result = DefSubclassProc(header, message, wParam, lParam);
    if (message == WM_PAINT)
    {
        DrawSortArrow(header);
    }
    return result;
}

void OnColumnClick(int column)
{
    if (g_sortColumn != column)
    {
        g_sortColumn = column;
        g_sortAscending = true;
    }
    else if (g_sortAscending)
    {
        g_sortAscending = false;
    }
    else
    {
        g_sortColumn = kNoSortColumn;
        g_sortAscending = true;
    }

    SortProcessRows(true);
    InvalidateRect(ListView_GetHeader(hListView), NULL, FALSE);
}

void RefreshProcessList()
{
    std::vector<TmProcess> found(256);
    DWORD error = ERROR_SUCCESS;
    UINT count = g_core.enumerateProcesses(found.data(), static_cast<UINT>(found.size()), &error);
    if (count > found.size())
    {
        found.resize(count + 32);
        count = g_core.enumerateProcesses(found.data(), static_cast<UINT>(found.size()), &error);
    }
    if (error != ERROR_SUCCESS)
    {
        SetStatusError(_T("Could not read process snapshot"), error);
        return;
    }
    found.resize(std::min<size_t>(count, found.size()));

    std::vector<ProcessInfo> processes;
    processes.reserve(found.size());
    for (const TmProcess& entry : found)
    {
        ProcessInfo process;
        process.core = entry;
        process.memory = entry.hasMemory ? FormatMemory(entry.memoryBytes) : _T("N/A");
        process.lifetime = entry.hasLifetime ? FormatLifetime(entry.lifetimeSeconds) : _T("N/A");
        const auto previous = g_processes.find(entry.processId);
        process.sequence = previous != g_processes.end()
            ? previous->second.sequence
            : g_nextSequence++;
        processes.push_back(std::move(process));
    }

    g_processes.clear();
    for (const ProcessInfo& process : processes)
    {
        g_processes.emplace(process.core.processId, process);
    }

    std::unordered_map<DWORD, int> existingRows;
    const int existingCount = ListView_GetItemCount(hListView);
    for (int row = 0; row < existingCount; ++row)
    {
        LVITEM item{};
        item.mask = LVIF_PARAM;
        item.iItem = row;
        if (ListView_GetItem(hListView, &item))
        {
            existingRows.emplace(static_cast<DWORD>(item.lParam), row);
        }
    }

    for (const ProcessInfo& process : processes)
    {
        const TmProcess& core = process.core;
        int row;
        const auto existing = existingRows.find(core.processId);
        if (existing != existingRows.end())
        {
            row = existing->second;
            existingRows.erase(existing);
        }
        else
        {
            LVITEM item{};
            item.mask = LVIF_TEXT | LVIF_PARAM | LVIF_IMAGE;
            item.iItem = ListView_GetItemCount(hListView);
            item.pszText = const_cast<TCHAR*>(core.name);
            item.lParam = static_cast<LPARAM>(core.processId);
            item.iImage = GetProcessIconIndex(core.processId);
            row = ListView_InsertItem(hListView, &item);
            if (row == -1)
            {
                SetWindowText(hStatus, _T("Could not display all processes."));
                return;
            }
        }

        SetListViewCellIfChanged(row, 0, core.name);
        SetListViewCellIfChanged(row, 1, FormatNumber(core.processId));
        SetListViewCellIfChanged(row, 2, process.memory);
        SetListViewCellIfChanged(row, 3, FormatNumber(core.threadCount));
        SetListViewCellIfChanged(row, 4, FormatNumber(core.parentProcessId));
        SetListViewCellIfChanged(row, 5, process.lifetime);
    }

    std::vector<int> staleRows;
    staleRows.reserve(existingRows.size());
    for (const auto& item : existingRows)
    {
        staleRows.push_back(item.second);
    }
    std::sort(staleRows.rbegin(), staleRows.rend());
    for (int row : staleRows)
    {
        ListView_DeleteItem(hListView, row);
    }

    SortProcessRows(false);

    std::basic_ostringstream<TCHAR> status;
    status << processes.size() << _T(" processes");
    const std::basic_string<TCHAR> text = status.str();
    SetStatusText(text.c_str());
    UpdateActionButtons();
}

bool CreateProcessControls(HWND hWnd)
{
    hListView = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEW,
        _T(""),
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL,
        0, 0, 0, 0,
        hWnd,
        NULL,
        hInst,
        NULL);
    if (!hListView)
    {
        return false;
    }

    hStatus = CreateWindowEx(
        0,
        _T("STATIC"),
        _T(""),
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 0, kBottomBarHeight,
        hWnd,
        NULL,
        hInst,
        NULL);
    if (!hStatus)
    {
        return false;
    }

    hEndProcessButton = CreateWindowEx(
        0,
        _T("BUTTON"),
        _T("End process"),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, kEndButtonWidth, kButtonHeight,
        hWnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEndProcessButtonId)),
        hInst,
        NULL);
    hSnapshotButton = CreateWindowEx(
        0,
        _T("BUTTON"),
        _T("Save snapshot..."),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        0, 0, kSnapshotButtonWidth, kButtonHeight,
        hWnd,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSnapshotButtonId)),
        hInst,
        NULL);
    if (!hEndProcessButton || !hSnapshotButton)
    {
        return false;
    }

    ListView_SetExtendedListViewStyle(
        hListView,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

    g_processIcons = ImageList_Create(
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
        ILC_COLOR32 | ILC_MASK, 64, 64);
    if (g_processIcons)
    {
        ListView_SetImageList(hListView, g_processIcons, LVSIL_SMALL);
    }

    TCHAR processColumn[] = _T("Process");
    TCHAR processIdColumn[] = _T("PID");
    TCHAR memoryColumn[] = _T("Memory Usage");
    TCHAR threadsColumn[] = _T("Threads");
    TCHAR parentProcessColumn[] = _T("Parent PID");
    TCHAR lifetimeColumn[] = _T("Lifetime");
    TCHAR* columnNames[] = {
        processColumn,
        processIdColumn,
        memoryColumn,
        threadsColumn,
        parentProcessColumn,
        lifetimeColumn
    };
    const int columnWidths[] = { 260, 70, 105, 75, 100, kMinimumLastColumnWidth };
    const int columnCount = static_cast<int>(ARRAYSIZE(columnNames));
    for (int i = 0; i < columnCount; ++i)
    {
        LVCOLUMN column{};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = columnNames[i];
        column.cx = columnWidths[i];
        if (ListView_InsertColumn(hListView, i, &column) == -1)
        {
            return false;
        }
    }

    ResizeLastColumn();
    HWND header = ListView_GetHeader(hListView);
    if (!header || !SetWindowSubclass(header, HeaderSubclassProc, kHeaderSubclassId, 0))
    {
        return false;
    }

    RefreshProcessList();
    if (!SetTimer(hWnd, kRefreshTimerId, kRefreshIntervalMs, NULL))
    {
        SetStatusError(_T("Could not start refresh timer"), GetLastError());
    }
    UpdateActionButtons();
    return true;
}

int RunTaskManagerUI(HINSTANCE hInstance, int nCmdShow, const TaskCoreApi& taskCore)
{
    hInst = hInstance;
    g_core = taskCore;

    Gdiplus::GdiplusStartupInput gdiplusInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr) == Gdiplus::Ok)
    {
        g_sortUpIcon = LoadPngResource(IDR_SORT_UP_PNG);
        g_sortDownIcon = LoadPngResource(IDR_SORT_DOWN_PNG);
        g_sortNoneIcon = LoadPngResource(IDR_SORT_NONE_PNG);
    }

    INITCOMMONCONTROLSEX icex{};
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    if (!InitCommonControlsEx(&icex))
    {
        MessageBox(NULL,
            _T("Could not initialize the ListView control."),
            _T("Task Manager"),
            MB_OK | MB_ICONERROR);
        delete g_sortUpIcon;
        delete g_sortDownIcon;
        delete g_sortNoneIcon;
        if (gdiplusToken)
        {
            Gdiplus::GdiplusShutdown(gdiplusToken);
        }
        return 1;
    }

    WNDCLASSEX wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = static_cast<HICON>(LoadImage(
        hInstance, MAKEINTRESOURCE(IDI_APP_ICON), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));

    if (!RegisterClassEx(&wcex))
    {
        MessageBox(NULL,
            _T("Call to RegisterClassEx failed!"),
            _T("Windows Desktop App"),
            MB_OK | MB_ICONERROR);

        return 1;
    }

    // The parameters to CreateWindowEx explained:
    // WS_EX_OVERLAPPEDWINDOW : An optional extended window style.
    // szWindowClass: the name of the application
    // szTitle: the text that appears in the title bar
    // WS_OVERLAPPEDWINDOW: the type of window to create
    // CW_USEDEFAULT, CW_USEDEFAULT: initial position (x, y)
    // 500, 100: initial size (width, height)
    // NULL: the parent of this window
    // NULL: this application does not have a menu bar
    // hInstance: the first parameter from WinMain
    // NULL: not used in this application
    HWND hWnd = CreateWindowEx(
        WS_EX_OVERLAPPEDWINDOW,
        szWindowClass,
        szTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        900, 450,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!hWnd)
    {
        MessageBox(NULL,
            _T("Call to CreateWindowEx failed!"),
            _T("Windows Desktop Guided Tour"),
            MB_OK | MB_ICONERROR);

        delete g_sortUpIcon;
        delete g_sortDownIcon;
        delete g_sortNoneIcon;
        if (gdiplusToken)
        {
            Gdiplus::GdiplusShutdown(gdiplusToken);
        }
        return 1;
    }

    // The parameters to ShowWindow explained:
    // hWnd: the value returned from CreateWindowEx
    // nCmdShow: the fourth parameter from WinMain
    ShowWindow(hWnd,
        nCmdShow);
    UpdateWindow(hWnd);

    // Main message loop:
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    delete g_sortUpIcon;
    delete g_sortDownIcon;
    delete g_sortNoneIcon;
    if (gdiplusToken)
    {
        Gdiplus::GdiplusShutdown(gdiplusToken);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        return CreateProcessControls(hWnd) ? 0 : -1;
    case WM_SIZE:
    {
        const int width = LOWORD(lParam);
        const int height = HIWORD(lParam);
        const int listHeight = height > kBottomBarHeight ? height - kBottomBarHeight : 0;
        if (hListView)
        {
            MoveWindow(hListView, 0, 0, width, listHeight, TRUE);
            ResizeLastColumn();
        }
        const int buttonY = listHeight + (kBottomBarHeight - kButtonHeight) / 2;
        const int snapshotX = width - kWindowMargin - kSnapshotButtonWidth;
        const int endButtonX = snapshotX - kButtonGap - kEndButtonWidth;
        if (hStatus)
        {
            MoveWindow(hStatus, kWindowMargin, listHeight,
                std::max(0, endButtonX - kWindowMargin - kButtonGap),
                kBottomBarHeight, TRUE);
        }
        if (hEndProcessButton)
        {
            MoveWindow(hEndProcessButton, endButtonX, buttonY,
                kEndButtonWidth, kButtonHeight, TRUE);
        }
        if (hSnapshotButton)
        {
            MoveWindow(hSnapshotButton, snapshotX, buttonY,
                kSnapshotButtonWidth, kButtonHeight, TRUE);
        }
        return 0;
    }
    case WM_NOTIFY:
    {
        const NMHDR* notification = reinterpret_cast<const NMHDR*>(lParam);
        if (notification->hwndFrom == hListView && notification->code == LVN_COLUMNCLICK)
        {
            OnColumnClick(reinterpret_cast<const NMLISTVIEW*>(lParam)->iSubItem);
            return 0;
        }
        if (notification->hwndFrom == hListView && notification->code == LVN_ITEMCHANGED)
        {
            UpdateActionButtons();
            return 0;
        }
        break;
    }
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED)
        {
            switch (LOWORD(wParam))
            {
            case kEndProcessButtonId:
                EndSelectedProcess(hWnd);
                return 0;
            case kSnapshotButtonId:
                SaveProcessSnapshot(hWnd);
                return 0;
            default:
                break;
            }
        }
        break;
    case WM_TIMER:
        if (wParam == kRefreshTimerId)
        {
            RefreshProcessList();
            return 0;
        }
        break;
    case WM_DESTROY:
        KillTimer(hWnd, kRefreshTimerId);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProc(hWnd, message, wParam, lParam);
}