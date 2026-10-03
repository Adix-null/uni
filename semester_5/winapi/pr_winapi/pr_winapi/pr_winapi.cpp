// HelloWindowsDesktop.cpp
// compile with: /D_UNICODE /DUNICODE /DWIN32 /D_WINDOWS /c

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <tchar.h>
// Common controls for ListView
#include <commctrl.h>
#include <uxtheme.h>
#include <iostream>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "uxtheme.lib")

// Global variables

// The main window class name.
static TCHAR szWindowClass[] = _T("DesktopApp");

// The string that appears in the application's title bar.
static TCHAR szTitle[] = _T("Windows Desktop Guided Tour Application");

// Stored instance handle for use in Win32 API calls such as FindResource
HINSTANCE hInst;
// ListView handle
HWND hListView = NULL;
// Font used for modern UI look
HFONT hGuiFont = NULL;

// Forward declarations of functions included in this code module:

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

void OpenConsole() {
    // 1. Allocate a new console for the calling process
    if (AllocConsole()) {
        // 2. Redirect standard stdout stream to the console
        FILE* fp;
        freopen_s(&fp, "CONOUT$", "w", stdout);

        // 3. Sync C++ streams with C streams
        std::ios::sync_with_stdio();
    }
}

static DWORD WINAPI Worker(LPVOID param) {
    int id = (int)(INT_PTR)param;
    std::cout << "Worker " << id << " running on TID " << GetCurrentThreadId() << std::endl;
    return 0;
}

int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR     lpCmdLine,
    _In_ int       nCmdShow
)
{
    //OpenConsole();
    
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
            NULL);

        return 1;
    }

    // Store instance handle in our global variable
    hInst = hInstance;

    // Initialize common controls (ListView)
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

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
        700, 350,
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
            NULL);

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

//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    HDC hdc;
    TCHAR greeting[] = _T("Hello, Windows desktop!");

    switch (message)
    {
    case WM_PAINT:
    {
        hdc = BeginPaint(hWnd, &ps);

        const int colX[2] = { 10, 240 };
        const int headerY = 10;
        const int rowHeight = 22;

        // Draw headers
        LPCTSTR headers[2] = { _T("Name"), _T("Email") };
        for (int c = 0; c < 2; ++c)
        {
            TextOut(hdc, colX[c], headerY, headers[c], _tcslen(headers[c]));
        }
        LPCTSTR data[][2] = {
            { _T("A"), _T("1" ) },
            { _T("B"), _T("2") },
            { _T("C"), _T("3")},
            { _T("D"), _T("4") }
        };
        const int rows = sizeof(data) / sizeof(data[0]);

        // Draw rows
        for (int r = 0; r < rows; ++r)
        {
            int y = headerY + (r + 1) * rowHeight;
            for (int c = 0; c < 2; ++c)
            {
                TextOut(hdc, colX[c], y, data[r][c], _tcslen(data[r][c]));
            }
        }

        // Optionally draw simple grid lines for clarity
        HPEN hPenOld = (HPEN)SelectObject(hdc, GetStockObject(BLACK_PEN));
        // horizontal lines
        MoveToEx(hdc, 5, headerY - 4, NULL);
        LineTo(hdc, 680, headerY - 4);
        for (int r = 0; r <= rows; ++r)
        {
            int y = headerY + r * rowHeight + 14;
            MoveToEx(hdc, 5, y, NULL);
            LineTo(hdc, 680, y);
        }
        // vertical separators
        MoveToEx(hdc, colX[0] - 5, headerY - 6, NULL);
        LineTo(hdc, colX[0] - 5, headerY + (rows + 1) * rowHeight + 6);
        MoveToEx(hdc, colX[1] - 10, headerY - 6, NULL);
        LineTo(hdc, colX[1] - 10, headerY + (rows + 1) * rowHeight + 6);
        SelectObject(hdc, hPenOld);

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (hGuiFont)
        {
            DeleteObject(hGuiFont);
            hGuiFont = NULL;
        }
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
        break;
    }

    return 0;
}