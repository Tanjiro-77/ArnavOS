/*
 * PROJECT:     ArnavBackup
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     macOS Time Machine + Windows File History Snapshot Backup
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_SNAP_LIST    101
#define IDC_BTN_BACKUP   102
#define IDC_BTN_RESTORE  103
#define IDC_BTN_OPEN     104
#define IDC_STATUS_TXT   105

static HWND g_hList = NULL;
static HWND g_hStatus = NULL;
static HFONT g_hFont = NULL;
static WCHAR g_BackupRoot[MAX_PATH] = L"";

static void CopyFolderShallow(LPCWSTR srcDir, LPCWSTR dstDir)
{
    WCHAR pattern[MAX_PATH], src[MAX_PATH], dst[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE hf;
    CreateDirectoryW(dstDir, NULL);
    _snwprintf(pattern, _countof(pattern) - 1, L"%s\\*", srcDir);
    pattern[_countof(pattern) - 1] = L'\0';
    hf = FindFirstFileW(pattern, &fd);
    if (hf == INVALID_HANDLE_VALUE) return;
    do
    {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
            continue;
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            _snwprintf(src, _countof(src) - 1, L"%s\\%s", srcDir, fd.cFileName);
            _snwprintf(dst, _countof(dst) - 1, L"%s\\%s", dstDir, fd.cFileName);
            src[_countof(src) - 1] = L'\0';
            dst[_countof(dst) - 1] = L'\0';
            CopyFileW(src, dst, FALSE);
        }
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
}

static void RefreshSnapshots(void)
{
    WCHAR pattern[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE hf;

    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
    _snwprintf(pattern, _countof(pattern) - 1, L"%s\\Snapshot_*", g_BackupRoot);
    pattern[_countof(pattern) - 1] = L'\0';
    hf = FindFirstFileW(pattern, &fd);
    if (hf != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)fd.cFileName);
        } while (FindNextFileW(hf, &fd));
        FindClose(hf);
    }
}

static void CreateTimeMachineSnapshot(void)
{
    SYSTEMTIME st;
    WCHAR snapDir[MAX_PATH], desktop[MAX_PATH], docs[MAX_PATH], dstSub[MAX_PATH];
    WCHAR notesSrc[MAX_PATH], notesDst[MAX_PATH], msg[MAX_PATH + 64];

    CreateDirectoryW(g_BackupRoot, NULL);
    GetLocalTime(&st);
    _snwprintf(snapDir, _countof(snapDir) - 1,
               L"%s\\Snapshot_%04u%02u%02u_%02u%02u%02u",
               g_BackupRoot, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    snapDir[_countof(snapDir) - 1] = L'\0';
    CreateDirectoryW(snapDir, NULL);

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop", desktop, _countof(desktop));
    _snwprintf(dstSub, _countof(dstSub) - 1, L"%s\\Desktop", snapDir);
    dstSub[_countof(dstSub) - 1] = L'\0';
    CopyFolderShallow(desktop, dstSub);

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Documents", docs, _countof(docs));
    _snwprintf(dstSub, _countof(dstSub) - 1, L"%s\\Documents", snapDir);
    dstSub[_countof(dstSub) - 1] = L'\0';
    CopyFolderShallow(docs, dstSub);

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\ArnavNotes.txt", notesSrc, _countof(notesSrc));
    _snwprintf(notesDst, _countof(notesDst) - 1, L"%s\\ArnavNotes.txt", snapDir);
    notesDst[_countof(notesDst) - 1] = L'\0';
    CopyFileW(notesSrc, notesDst, FALSE);

    RefreshSnapshots();
    _snwprintf(msg, _countof(msg) - 1, L"Created snapshot in %s", snapDir);
    msg[_countof(msg) - 1] = L'\0';
    SetWindowTextW(g_hStatus, msg);
}

static void RestoreSelectedSnapshot(HWND hwnd)
{
    LRESULT sel = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR)
    {
        MessageBoxW(hwnd, L"Select a snapshot first.", L"ArnavBackup", MB_OK | MB_ICONINFORMATION);
        return;
    }
    WCHAR name[128], snapDir[MAX_PATH], srcSub[MAX_PATH], dst[MAX_PATH];
    SendMessageW(g_hList, LB_GETTEXT, sel, (LPARAM)name);
    _snwprintf(snapDir, _countof(snapDir) - 1, L"%s\\%s", g_BackupRoot, name);
    snapDir[_countof(snapDir) - 1] = L'\0';

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop", dst, _countof(dst));
    _snwprintf(srcSub, _countof(srcSub) - 1, L"%s\\Desktop", snapDir);
    srcSub[_countof(srcSub) - 1] = L'\0';
    CopyFolderShallow(srcSub, dst);

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Documents", dst, _countof(dst));
    _snwprintf(srcSub, _countof(srcSub) - 1, L"%s\\Documents", snapDir);
    srcSub[_countof(srcSub) - 1] = L'\0';
    CopyFolderShallow(srcSub, dst);

    ExpandEnvironmentStringsW(L"%USERPROFILE%\\ArnavNotes.txt", dst, _countof(dst));
    _snwprintf(srcSub, _countof(srcSub) - 1, L"%s\\ArnavNotes.txt", snapDir);
    srcSub[_countof(srcSub) - 1] = L'\0';
    CopyFileW(srcSub, dst, FALSE);

    SetWindowTextW(g_hStatus, L"Restored Desktop, Documents & Notes from selected snapshot.");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            ExpandEnvironmentStringsW(L"%USERPROFILE%\\ArnavTimeMachine", g_BackupRoot, _countof(g_BackupRoot));
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Back Up Now", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        14, 14, 140, 32, hwnd, (HMENU)IDC_BTN_BACKUP, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"Restore Selected", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        162, 14, 150, 32, hwnd, (HMENU)IDC_BTN_RESTORE, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"Open Backup Folder", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        320, 14, 160, 32, hwnd, (HMENU)IDC_BTN_OPEN, NULL, NULL);
                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
                                          14, 56, 466, 170, hwnd, (HMENU)IDC_SNAP_LIST, NULL, NULL);
                g_hStatus = CreateWindowW(L"STATIC", L"Time Machine snapshots stored in %USERPROFILE%\\ArnavTimeMachine",
                                          WS_CHILD | WS_VISIBLE, 14, 234, 466, 24, hwnd, (HMENU)IDC_STATUS_TXT, NULL, NULL);
                HWND ctrls[] = { b1, b2, b3, g_hList, g_hStatus };
                for (int i = 0; i < 5; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            RefreshSnapshots();
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_BACKUP) CreateTimeMachineSnapshot();
            else if (LOWORD(wParam) == IDC_BTN_RESTORE) RestoreSelectedSnapshot(hwnd);
            else if (LOWORD(wParam) == IDC_BTN_OPEN)
            {
                CreateDirectoryW(g_BackupRoot, NULL);
                ShellExecuteW(hwnd, L"open", g_BackupRoot, NULL, NULL, SW_SHOWNORMAL);
            }
            break;
        case WM_DESTROY:
            if (g_hFont) DeleteObject(g_hFont);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ArnavBackupClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavBackupClass",
                                L"ArnavBackup - Time Machine & Snapshot Restore",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                130, 130, 508, 304, NULL, NULL, hInstance, NULL);
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
