// HelloWindowsDesktop.cpp
// compile with: /D_UNICODE /DUNICODE /DWIN32 /D_WINDOWS /c

#include <windows.h>
#include <tchar.h>
#include <commctrl.h>
#include <strsafe.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "psapi.lib")

struct ProcessInfo
{
    DWORD processId;
    DWORD parentProcessId;
    DWORD threadCount;
    std::basic_string<TCHAR> name;
    std::basic_string<TCHAR> memory;
    std::basic_string<TCHAR> lifetime;
    SIZE_T memoryBytes = 0;
    ULONGLONG lifetimeSeconds = 0;
    bool hasMemory = false;
    bool hasLifetime = false;
    ULONGLONG sequence = 0;
};

static TCHAR szWindowClass[] = _T("DesktopApp");
static TCHAR szTitle[] = _T("Task Manager - Processes");
HINSTANCE hInst;
HWND hListView = NULL;
HWND hStatus = NULL;

static constexpr UINT_PTR kRefreshTimerId = 1;
static constexpr UINT kRefreshIntervalMs = 1000;
static constexpr int kStatusHeight = 24;
static constexpr int kLastColumnIndex = 5;
static constexpr int kMinimumLastColumnWidth = 130;
static constexpr int kNoSortColumn = -1;
static constexpr int kSortArrowWidth = 9;
static constexpr int kSortArrowHeight = 5;
static constexpr int kSortArrowMargin = 10;
static constexpr UINT_PTR kHeaderSubclassId = 1;

std::unordered_map<DWORD, ProcessInfo> g_processes;
ULONGLONG g_nextSequence = 0;
int g_sortColumn = kNoSortColumn;
bool g_sortAscending = true;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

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

std::basic_string<TCHAR> FormatMemory(SIZE_T bytes)
{
    std::basic_ostringstream<TCHAR> text;
    text << std::fixed << std::setprecision(1)
        << static_cast<double>(bytes) / (1024.0 * 1024.0) << _T(" MB");
    return text.str();
}

bool CalculateLifetimeSeconds(
    const FILETIME& creationTime,
    const FILETIME& currentTime,
    ULONGLONG& totalSeconds)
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

std::basic_string<TCHAR> FormatLifetime(ULONGLONG totalSeconds)
{
    const ULONGLONG days = totalSeconds / 86400;
    const ULONGLONG hours = (totalSeconds / 3600) % 24;
    const ULONGLONG minutes = (totalSeconds / 60) % 60;
    const ULONGLONG seconds = totalSeconds % 60;

    std::basic_ostringstream<TCHAR> text;
    if (days > 0)
    {
        text << days << _T("d ");
    }
    text << std::setfill(static_cast<TCHAR>('0'))
        << std::setw(2) << hours << _T(":")
        << std::setw(2) << minutes << _T(":")
        << std::setw(2) << seconds;
    return text.str();
}

void ReadProcessMetrics(ProcessInfo& process, const FILETIME& currentTime)
{
    HANDLE processHandle = OpenProcess(
        PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
        FALSE,
        process.processId);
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
        process.memory = FormatMemory(memoryCounters.WorkingSetSize);
        process.memoryBytes = memoryCounters.WorkingSetSize;
        process.hasMemory = true;
    }

    FILETIME creationTime{};
    FILETIME exitTime{};
    FILETIME kernelTime{};
    FILETIME userTime{};
    if (GetProcessTimes(
            processHandle,
            &creationTime,
            &exitTime,
            &kernelTime,
            &userTime))
    {
        ULONGLONG seconds = 0;
        if (CalculateLifetimeSeconds(creationTime, currentTime, seconds))
        {
            process.lifetime = FormatLifetime(seconds);
            process.lifetimeSeconds = seconds;
            process.hasLifetime = true;
        }
    }
    CloseHandle(processHandle);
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

bool IsSortValueAvailable(const ProcessInfo& process, int column)
{
    switch (column)
    {
    case 2:
        return process.hasMemory;
    case 5:
        return process.hasLifetime;
    default:
        return true;
    }
}

int CompareAscending(const ProcessInfo& left, const ProcessInfo& right, int column)
{
    switch (column)
    {
    case 0:
    {
        const int result = _tcsicmp(left.name.c_str(), right.name.c_str());
        return CompareValues(result, 0);
    }
    case 1:
        return CompareValues(left.processId, right.processId);
    case 2:
        return CompareValues(left.memoryBytes, right.memoryBytes);
    case 3:
        return CompareValues(left.threadCount, right.threadCount);
    case 4:
        return CompareValues(left.parentProcessId, right.parentProcessId);
    case 5:
        return CompareValues(left.lifetimeSeconds, right.lifetimeSeconds);
    default:
        return 0;
    }
}

// N/A values stay last for both directions; ties and "no sort" use first-seen order.
int CompareProcesses(const ProcessInfo& left, const ProcessInfo& right)
{
    if (g_sortColumn != kNoSortColumn)
    {
        const bool leftAvailable = IsSortValueAvailable(left, g_sortColumn);
        const bool rightAvailable = IsSortValueAvailable(right, g_sortColumn);
        if (leftAvailable != rightAvailable)
        {
            return leftAvailable ? -1 : 1;
        }

        if (leftAvailable)
        {
            const int result = CompareAscending(left, right, g_sortColumn);
            if (result != 0)
            {
                return g_sortAscending ? result : -result;
            }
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
    RECT item{};
    if (g_sortColumn == kNoSortColumn || !Header_GetItemRect(header, g_sortColumn, &item))
    {
        return;
    }

    HDC hdc = GetDC(header);
    if (!hdc)
    {
        return;
    }

    IntersectClipRect(hdc, item.left, item.top, item.right, item.bottom);
    const int right = item.right - kSortArrowMargin;
    const int left = right - kSortArrowWidth;
    const int center = (left + right) / 2;
    const int middle = (item.top + item.bottom) / 2;
    const int top = middle - kSortArrowHeight / 2;
    const int bottom = top + kSortArrowHeight;
    const POINT up[] = { { center, top }, { left, bottom }, { right, bottom } };
    const POINT down[] = { { left, top }, { right, top }, { center, bottom } };

    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(DKGRAY_BRUSH));
    HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));
    Polygon(hdc, g_sortAscending ? up : down, 3);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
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
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
    {
        SetStatusError(_T("Could not take process snapshot"), GetLastError());
        return;
    }

    PROCESSENTRY32 processEntry{};
    processEntry.dwSize = sizeof(processEntry);
    if (!Process32First(snapshot, &processEntry))
    {
        const DWORD error = GetLastError();
        CloseHandle(snapshot);
        SetStatusError(_T("Could not read process snapshot"), error);
        return;
    }

    std::vector<ProcessInfo> processes;
    do
    {
        processes.push_back({
            processEntry.th32ProcessID,
            processEntry.th32ParentProcessID,
            processEntry.cntThreads,
            processEntry.szExeFile,
            _T("N/A"),
            _T("N/A")
        });
    } while (Process32Next(snapshot, &processEntry));

    const DWORD error = GetLastError();
    CloseHandle(snapshot);
    if (error != ERROR_NO_MORE_FILES)
    {
        SetStatusError(_T("Could not finish reading process snapshot"), error);
        return;
    }

    FILETIME currentTime{};
    GetSystemTimeAsFileTime(&currentTime);
    for (ProcessInfo& process : processes)
    {
        ReadProcessMetrics(process, currentTime);
        const auto previous = g_processes.find(process.processId);
        process.sequence = previous != g_processes.end()
            ? previous->second.sequence
            : g_nextSequence++;
    }

    g_processes.clear();
    for (const ProcessInfo& process : processes)
    {
        g_processes.emplace(process.processId, process);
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
        int row;
        const auto existing = existingRows.find(process.processId);
        if (existing != existingRows.end())
        {
            row = existing->second;
            existingRows.erase(existing);
        }
        else
        {
            LVITEM item{};
            item.mask = LVIF_TEXT | LVIF_PARAM;
            item.iItem = ListView_GetItemCount(hListView);
            item.pszText = const_cast<TCHAR*>(process.name.c_str());
            item.lParam = static_cast<LPARAM>(process.processId);
            row = ListView_InsertItem(hListView, &item);
            if (row == -1)
            {
                SetWindowText(hStatus, _T("Could not display all processes."));
                return;
            }
        }

        SetListViewCellIfChanged(row, 0, process.name);
        SetListViewCellIfChanged(row, 1, FormatNumber(process.processId));
        SetListViewCellIfChanged(row, 2, process.memory);
        SetListViewCellIfChanged(row, 3, FormatNumber(process.threadCount));
        SetListViewCellIfChanged(row, 4, FormatNumber(process.parentProcessId));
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
        0, 0, 0, kStatusHeight,
        hWnd,
        NULL,
        hInst,
        NULL);
    if (!hStatus)
    {
        return false;
    }

    ListView_SetExtendedListViewStyle(
        hListView,
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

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
    return true;
}

int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR     lpCmdLine,
    _In_ int       nCmdShow
)
{
    WNDCLASSEX wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(wcex.hInstance, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex))
    {
        MessageBox(NULL,
            _T("Call to RegisterClassEx failed!"),
            _T("Windows Desktop App"),
            MB_OK | MB_ICONERROR);

        return 1;
    }

    // Store instance handle in our global variable
    hInst = hInstance;

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    if (!InitCommonControlsEx(&icex))
    {
        MessageBox(NULL,
            _T("Could not initialize the ListView control."),
            _T("Task Manager"),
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
        const int listHeight = height > kStatusHeight ? height - kStatusHeight : 0;
        if (hListView)
        {
            MoveWindow(hListView, 0, 0, width, listHeight, TRUE);
            ResizeLastColumn();
        }
        if (hStatus)
        {
            MoveWindow(hStatus, 8, listHeight, width - 8, kStatusHeight, TRUE);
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
        break;
    }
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