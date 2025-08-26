// main.cpp
#include <windows.h>
#include <commdlg.h>
#include <string>
#include <fstream>
#include <sstream>

// 全局变量
HINSTANCE hInst;
HWND hWndEdit;
HWND hWndMain;
std::wstring currentFile;

// 函数声明
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateMenu(HWND);
void CreateEditControl(HWND);
BOOL OpenFile(HWND);
BOOL SaveFile(HWND);
BOOL SaveAsFile(HWND);
void SetWindowTitle(HWND, const std::wstring&);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    PSTR szCmdLine, int iCmdShow)
{
    static TCHAR szAppName[] = TEXT("Notebook Editor");
    HWND hwnd;
    MSG msg;
    WNDCLASSEX wndclass;

    wndclass.cbSize = sizeof(WNDCLASSEX);
    wndclass.style = CS_HREDRAW | CS_VREDRAW;
    wndclass.lpfnWndProc = WndProc;
    wndclass.cbClsExtra = 0;
    wndclass.cbWndExtra = 0;
    wndclass.hInstance = hInstance;
    wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
    wndclass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wndclass.lpszMenuName = NULL;
    wndclass.lpszClassName = szAppName;
    wndclass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wndclass))
    {
        MessageBox(NULL, TEXT("Program requires Windows NT!"),
            szAppName, MB_ICONERROR);
        return 0;
    }

    hInst = hInstance;

    hwnd = CreateWindow(szAppName,
        TEXT("Notebook Editor - Untitled"),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        NULL,
        NULL,
        hInstance,
        NULL);

    hWndMain = hwnd;

    CreateMenu(hwnd);
    CreateEditControl(hwnd);

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        return 0;

    case WM_SIZE:
        if (hWndEdit)
            MoveWindow(hWndEdit, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        break;

    case WM_SETFOCUS:
        SetFocus(hWndEdit);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case 1: // New
            SetWindowText(hWndEdit, TEXT(""));
            currentFile.clear();
            SetWindowTitle(hwnd, L"Untitled");
            break;
        case 2: // Open
            OpenFile(hwnd);
            break;
        case 3: // Save
            if (currentFile.empty())
                SaveAsFile(hwnd);
            else
                SaveFile(hwnd);
            break;
        case 4: // Save As
            SaveAsFile(hwnd);
            break;
        case 5: // Exit
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            break;
        case 6: // Cut
            SendMessage(hWndEdit, WM_CUT, 0, 0);
            break;
        case 7: // Copy
            SendMessage(hWndEdit, WM_COPY, 0, 0);
            break;
        case 8: // Paste
            SendMessage(hWndEdit, WM_PASTE, 0, 0);
            break;
        }
        break;

    case WM_CLOSE:
        if (MessageBox(hwnd, TEXT("Are you sure you want to exit?"),
            TEXT("Notebook Editor"), MB_YESNO | MB_ICONQUESTION) == IDYES)
            DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

void CreateMenu(HWND hwnd)
{
    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hEditMenu = CreatePopupMenu();

    AppendMenu(hFileMenu, MF_STRING, 1, TEXT("&New\tCtrl+N"));
    AppendMenu(hFileMenu, MF_STRING, 2, TEXT("&Open\tCtrl+O"));
    AppendMenu(hFileMenu, MF_STRING, 3, TEXT("&Save\tCtrl+S"));
    AppendMenu(hFileMenu, MF_STRING, 4, TEXT("Save &As"));
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, 5, TEXT("E&xit"));

    AppendMenu(hEditMenu, MF_STRING, 6, TEXT("Cu&t\tCtrl+X"));
    AppendMenu(hEditMenu, MF_STRING, 7, TEXT("&Copy\tCtrl+C"));
    AppendMenu(hEditMenu, MF_STRING, 8, TEXT("&Paste\tCtrl+V"));

    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, TEXT("&File"));
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, TEXT("&Edit"));

    SetMenu(hwnd, hMenu);
}

void CreateEditControl(HWND hwndParent)
{
    hWndEdit = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        TEXT("EDIT"),
        TEXT(""),
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
        ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
        0, 0, 100, 100,
        hwndParent,
        NULL,
        hInst,
        NULL);

    HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
        TEXT("Consolas"));
    SendMessage(hWndEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
}

BOOL OpenFile(HWND hwnd)
{
    OPENFILENAME ofn;
    wchar_t szFileName[MAX_PATH] = L"";

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = szFileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = L"txt";

    if (GetOpenFileName(&ofn))
    {
        std::wifstream file(szFileName);
        if (file.is_open())
        {
            std::wstringstream buffer;
            buffer << file.rdbuf();
            SetWindowText(hWndEdit, buffer.str().c_str());
            file.close();

            currentFile = szFileName;
            SetWindowTitle(hwnd, currentFile);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL SaveFile(HWND hwnd)
{
    if (currentFile.empty())
        return SaveAsFile(hwnd);

    int len = GetWindowTextLength(hWndEdit) + 1;
    wchar_t* text = new wchar_t[len];
    GetWindowText(hWndEdit, text, len);

    std::wofstream file(currentFile);
    if (file.is_open())
    {
        file << text;
        file.close();
        delete[] text;
        return TRUE;
    }
    delete[] text;
    return FALSE;
}

BOOL SaveAsFile(HWND hwnd)
{
    OPENFILENAME ofn;
    wchar_t szFileName[MAX_PATH] = L"";

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lpstrFile = szFileName;
    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;

    if (GetSaveFileName(&ofn))
    {
        currentFile = szFileName;
        SetWindowTitle(hwnd, currentFile);
        return SaveFile(hwnd);
    }
    return FALSE;
}

void SetWindowTitle(HWND hwnd, const std::wstring& filename)
{
    std::wstring title = L"Notebook Editor - " + filename;
    SetWindowText(hwnd, title.c_str());
}