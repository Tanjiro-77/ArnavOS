/*
 * PROJECT:     ArnavFiles
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Modern Rounded-Card File Explorer with Quick Access & ArnavAI
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>

#define IDC_QA_DESKTOP    101
#define IDC_QA_DOCS       102
#define IDC_QA_DOWNLOADS  103
#define IDC_QA_WALLS      104
#define IDC_QA_CDRIVE     105

#define IDC_ADDR_EDIT     201
#define IDC_GO_BTN        202
#define IDC_UP_BTN        203
#define IDC_NEWDIR_BTN    204
#define IDC_AI_BTN        205
#define IDC_FILE_LIST     206
#define IDC_FILTER_EDIT   207
#define IDC_FIND_BTN      208
#define IDC_AI_FILE_BTN   209
#define IDC_RENAME_EDIT   210
#define IDC_RENAME_BTN    211
#define IDC_DELETE_BTN    212
#define IDC_DROP_BTN      213
#define IDC_BACK_BTN      214
#define IDC_TERM_BTN      215
#define IDC_QUICKLOOK_BTN 216
#define IDC_PREVIEW_EDIT  217
#define IDC_DRIVE_BASE    220

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hAddr = NULL;
static HWND g_hFilter = NULL;
static HWND g_hList = NULL;
static HWND g_hRename = NULL;
static HWND g_hPreview = NULL;
static HFONT g_hFont = NULL;
static WCHAR g_CurDir[MAX_PATH] = L"C:\\";
static WCHAR g_PrevDir[MAX_PATH] = L"C:\\";
static WCHAR g_DriveRoots[8][4];
static int g_DriveCount = 0;

static void NavigateTo(LPCWSTR dir);

static void NavigateToFiltered(LPCWSTR dir, LPCWSTR filter)
{
    WCHAR pattern[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE hFind;

    if (wcscmp(g_CurDir, dir) != 0)
        lstrcpynW(g_PrevDir, g_CurDir, _countof(g_PrevDir));
    lstrcpynW(g_CurDir, dir, _countof(g_CurDir));
    size_t len = wcslen(g_CurDir);
    if (len > 3 && g_CurDir[len - 1] == L'\\')
        g_CurDir[len - 1] = L'\0';

    SetWindowTextW(g_hAddr, g_CurDir);
    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);

    _snwprintf(pattern, _countof(pattern) - 1,
               (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s*" : L"%s\\*", g_CurDir);
    pattern[_countof(pattern) - 1] = L'\0';

    WCHAR lowFilter[128] = {0};
    if (filter && filter[0])
    {
        lstrcpynW(lowFilter, filter, _countof(lowFilter));
        CharLowerW(lowFilter);
    }

    hFind = FindFirstFileW(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (wcscmp(fd.cFileName, L".") == 0) continue;
            if (lowFilter[0])
            {
                WCHAR lowName[MAX_PATH];
                lstrcpynW(lowName, fd.cFileName, _countof(lowName));
                CharLowerW(lowName);
                if (!wcsstr(lowName, lowFilter)) continue;
            }
            WCHAR item[MAX_PATH + 16];
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                _snwprintf(item, _countof(item) - 1, L"[DIR] %s", fd.cFileName);
            else
                _snwprintf(item, _countof(item) - 1, L"%s", fd.cFileName);
            item[_countof(item) - 1] = L'\0';
            SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)item);
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
}

static void OpenSelected(HWND hwnd)
{
    LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    if (idx == LB_ERR) return;
    WCHAR item[MAX_PATH + 16], full[MAX_PATH];
    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)item);

    if (wcsncmp(item, L"[DIR] ", 6) == 0)
    {
        LPCWSTR sub = item + 6;
        if (wcscmp(sub, L"..") == 0)
        {
            WCHAR parent[MAX_PATH];
            lstrcpynW(parent, g_CurDir, _countof(parent));
            WCHAR* slash = wcsrchr(parent, L'\\');
            if (slash && slash > parent + 2)
                *slash = L'\0';
            else if (wcslen(parent) >= 3)
                parent[3] = L'\0';
            NavigateTo(parent);
            return;
        }
        _snwprintf(full, _countof(full) - 1,
                   (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", g_CurDir, sub);
        full[_countof(full) - 1] = L'\0';
        NavigateTo(full);
    }
    else
    {
        _snwprintf(full, _countof(full) - 1,
                   (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", g_CurDir, item);
        full[_countof(full) - 1] = L'\0';
        ShellExecuteW(hwnd, L"open", full, NULL, g_CurDir, SW_SHOWNORMAL);
    }
}

static void AskAiAboutFolder(HWND hwnd)
{
    int count = (int)SendMessageW(g_hList, LB_GETCOUNT, 0, 0);
    WCHAR prompt[512];
    _snwprintf(prompt, _countof(prompt) - 1,
               L"I am viewing folder %s which has %d items. Suggest organization or cleanup tips.", g_CurDir, count);
    prompt[_countof(prompt) - 1] = L'\0';
    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavFiles AI", MB_OK | MB_ICONINFORMATION);
        FreeLibrary(hAi);
    }
}

static void NavigateTo(LPCWSTR dir)
{
    NavigateToFiltered(dir, NULL);
}

static void InspectSelectedFileWithAi(HWND hwnd)
{
    LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    if (idx == LB_ERR)
    {
        AskAiAboutFolder(hwnd);
        return;
    }
    WCHAR item[MAX_PATH + 16], full[MAX_PATH];
    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)item);
    if (wcsncmp(item, L"[DIR] ", 6) == 0)
    {
        AskAiAboutFolder(hwnd);
        return;
    }
    _snwprintf(full, _countof(full) - 1,
               (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", g_CurDir, item);
    full[_countof(full) - 1] = L'\0';

    WCHAR snippet[900] = L"(Binary or unreadable file)";
    HANDLE hFile = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        char raw[800];
        DWORD read = 0;
        if (ReadFile(hFile, raw, sizeof(raw) - 1, &read, NULL) && read > 0)
        {
            raw[read] = '\0';
            MultiByteToWideChar(CP_UTF8, 0, raw, -1, snippet, _countof(snippet));
        }
        CloseHandle(hFile);
    }

    WCHAR prompt[1200];
    _snwprintf(prompt, _countof(prompt) - 1, L"Analyze file '%s'. Contents preview: %s", item, snippet);
    prompt[_countof(prompt) - 1] = L'\0';
    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(prompt) : NULL;
        MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavFiles AI Inspector", MB_OK | MB_ICONINFORMATION);
        FreeLibrary(hAi);
    }
}

static BOOL GetSelectedItemPath(WCHAR* outFull, size_t cchFull, WCHAR* outItem, size_t cchItem, BOOL* pIsDir)
{
    LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    WCHAR item[MAX_PATH + 16];
    LPCWSTR rawName;
    if (idx == LB_ERR)
        return FALSE;
    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)item);
    if (wcsncmp(item, L"[DIR] ", 6) == 0)
    {
        rawName = item + 6;
        if (wcscmp(rawName, L"..") == 0)
            return FALSE;
        if (pIsDir) *pIsDir = TRUE;
    }
    else
    {
        rawName = item;
        if (pIsDir) *pIsDir = FALSE;
    }
    if (outItem) lstrcpynW(outItem, rawName, (int)cchItem);
    _snwprintf(outFull, cchFull - 1,
               (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", g_CurDir, rawName);
    outFull[cchFull - 1] = L'\0';
    return TRUE;
}

static void RenameSelectedItem(HWND hwnd)
{
    WCHAR oldFull[MAX_PATH], newFull[MAX_PATH], newName[MAX_PATH];
    if (!GetSelectedItemPath(oldFull, _countof(oldFull), NULL, 0, NULL))
    {
        MessageBoxW(hwnd, L"Select a file or folder first.", L"ArnavFiles", MB_OK | MB_ICONINFORMATION);
        return;
    }
    GetWindowTextW(g_hRename, newName, _countof(newName));
    if (!newName[0] || wcschr(newName, L'\\') || wcschr(newName, L'/'))
    {
        MessageBoxW(hwnd, L"Enter a valid new filename in the Rename box.", L"ArnavFiles", MB_OK | MB_ICONWARNING);
        return;
    }
    _snwprintf(newFull, _countof(newFull) - 1,
               (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%s%s" : L"%s\\%s", g_CurDir, newName);
    newFull[_countof(newFull) - 1] = L'\0';

    /* Use SHFileOperationW for rename with progress dialog */
    SHFILEOPSTRUCTW fos = {0};
    fos.hwnd = hwnd;
    fos.wFunc = FO_RENAME;
    fos.pFrom = oldFull;
    fos.pTo = newFull;
    fos.fFlags = FOF_NOCONFIRMATION | FOF_SILENT;  // We already confirmed
    int result = SHFileOperationW(&fos);
    if (result == 0)
        NavigateTo(g_CurDir);
    else
        MessageBoxW(hwnd, L"Could not rename the selected item.", L"ArnavFiles", MB_OK | MB_ICONERROR);
}

static void DeleteSelectedItem(HWND hwnd)
{
    WCHAR full[MAX_PATH], item[MAX_PATH], msg[MAX_PATH + 64];
    BOOL isDir = FALSE;
    if (!GetSelectedItemPath(full, _countof(full), item, _countof(item), &isDir))
        return;
    _snwprintf(msg, _countof(msg) - 1, L"Delete '%s' permanently?", item);
    msg[_countof(msg) - 1] = L'\0';
    if (MessageBoxW(hwnd, msg, L"ArnavFiles Delete", MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        /* Use SHFileOperationW for delete with progress dialog */
        SHFILEOPSTRUCTW fos = {0};
        fos.hwnd = hwnd;
        fos.wFunc = FO_DELETE;
        fos.pFrom = full;
        fos.fFlags = FOF_NOCONFIRMATION | FOF_SILENT;  // We already confirmed
        int result = SHFileOperationW(&fos);
        if (result == 0)
            NavigateTo(g_CurDir);
        else
            MessageBoxW(hwnd, L"Delete failed (folder may not be empty or file is in use).", L"ArnavFiles", MB_OK | MB_ICONERROR);
    }
}

static void __attribute__((unused)) CopySelectedItem(HWND hwnd)
{
    WCHAR src[MAX_PATH], item[MAX_PATH];
    BOOL isDir = FALSE;
    if (!GetSelectedItemPath(src, _countof(src), item, _countof(item), &isDir))
        return;

    /* Prompt for destination directory */
    BROWSEINFOW bi = {0};
    bi.hwndOwner = hwnd;
    bi.lpszTitle = L"Select destination folder for copy";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl)
        return;

    WCHAR destDir[MAX_PATH];
    if (!SHGetPathFromIDListW(pidl, destDir))
    {
        CoTaskMemFree(pidl);
        return;
    }
    CoTaskMemFree(pidl);

    /* Use SHFileOperationW for copy with progress dialog */
    SHFILEOPSTRUCTW fos = {0};
    fos.hwnd = hwnd;
    fos.wFunc = FO_COPY;
    fos.pFrom = src;
    fos.pTo = destDir;
    fos.fFlags = FOF_NOCONFIRMATION | FOF_SILENT;  // We already confirmed
    int result = SHFileOperationW(&fos);
    if (result == 0)
        NavigateTo(g_CurDir);
    else
        MessageBoxW(hwnd, L"Copy failed.", L"ArnavFiles", MB_OK | MB_ICONERROR);
}

static void __attribute__((unused)) MoveSelectedItem(HWND hwnd)
{
    WCHAR src[MAX_PATH], item[MAX_PATH];
    BOOL isDir = FALSE;
    if (!GetSelectedItemPath(src, _countof(src), item, _countof(item), &isDir))
        return;

    /* Prompt for destination directory */
    BROWSEINFOW bi = {0};
    bi.hwndOwner = hwnd;
    bi.lpszTitle = L"Select destination folder for move";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    if (!pidl)
        return;

    WCHAR destDir[MAX_PATH];
    if (!SHGetPathFromIDListW(pidl, destDir))
    {
        CoTaskMemFree(pidl);
        return;
    }
    CoTaskMemFree(pidl);

    /* Use SHFileOperationW for move with progress dialog */
    SHFILEOPSTRUCTW fos = {0};
    fos.hwnd = hwnd;
    fos.wFunc = FO_MOVE;
    fos.pFrom = src;
    fos.pTo = destDir;
    fos.fFlags = FOF_NOCONFIRMATION | FOF_SILENT;  // We already confirmed
    int result = SHFileOperationW(&fos);
    if (result == 0)
        NavigateTo(g_CurDir);
    else
        MessageBoxW(hwnd, L"Move failed.", L"ArnavFiles", MB_OK | MB_ICONERROR);
}

static void SendSelectedToDropzone(HWND hwnd)
{
    WCHAR src[MAX_PATH], item[MAX_PATH], dropDir[MAX_PATH], dst[MAX_PATH];
    BOOL isDir = FALSE;
    if (!GetSelectedItemPath(src, _countof(src), item, _countof(item), &isDir) || isDir)
    {
        MessageBoxW(hwnd, L"Select a file to send to ArnavDropzone.", L"ArnavFiles", MB_OK | MB_ICONINFORMATION);
        return;
    }
    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop\\ArnavDropzone", dropDir, _countof(dropDir));
    CreateDirectoryW(dropDir, NULL);
    _snwprintf(dst, _countof(dst) - 1, L"%s\\%s", dropDir, item);
    dst[_countof(dst) - 1] = L'\0';
    if (CopyFileW(src, dst, FALSE))
    {
        ShellExecuteW(hwnd, L"open", L"arnavdropzone.exe", NULL, NULL, SW_SHOWNORMAL);
    }
    else
    {
        MessageBoxW(hwnd, L"Failed to copy file into ArnavDropzone.", L"ArnavFiles", MB_OK | MB_ICONERROR);
    }
}

static void UpdateQuickLookPreview(void)
{
    WCHAR full[MAX_PATH], item[MAX_PATH], out[2048];
    BOOL isDir = FALSE;
    WIN32_FILE_ATTRIBUTE_DATA fad;
    SYSTEMTIME st;

    if (!g_hPreview) return;
    if (!GetSelectedItemPath(full, _countof(full), item, _countof(item), &isDir))
    {
        SetWindowTextW(g_hPreview, L"QuickLook Preview\r\n\r\nSelect a file to inspect size, timestamp, and text preview.");
        return;
    }

    if (isDir)
    {
        _snwprintf(out, _countof(out) - 1, L"[Folder QuickLook]\r\nName: %s\r\nPath: %s\r\n\r\nDouble-click to open folder.", item, full);
        out[_countof(out) - 1] = L'\0';
        SetWindowTextW(g_hPreview, out);
        return;
    }

    ZeroMemory(&fad, sizeof(fad));
    ZeroMemory(&st, sizeof(st));
    ULONGLONG fsize = 0;
    if (GetFileAttributesExW(full, GetFileExInfoStandard, &fad))
    {
        fsize = (((ULONGLONG)fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
        FILETIME ftLoc;
        FileTimeToLocalFileTime(&fad.ftLastWriteTime, &ftLoc);
        FileTimeToSystemTime(&ftLoc, &st);
    }

    WCHAR snippet[900] = L"(Binary file or empty)";
    HANDLE hf = CreateFileW(full, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf != INVALID_HANDLE_VALUE)
    {
        char raw[700];
        DWORD rd = 0;
        if (ReadFile(hf, raw, sizeof(raw) - 1, &rd, NULL) && rd > 0)
        {
            raw[rd] = '\0';
            MultiByteToWideChar(CP_UTF8, 0, raw, -1, snippet, _countof(snippet));
        }
        CloseHandle(hf);
    }

    _snwprintf(out, _countof(out) - 1,
               L"[QuickLook] %s\r\nSize: %llu bytes\r\nModified: %04u-%02u-%02u %02u:%02u\r\n------------------------\r\n%s",
               item, fsize, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, snippet);
    out[_countof(out) - 1] = L'\0';
    SetWindowTextW(g_hPreview, out);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            LPCWSTR qaNames[5] = { L"Desktop", L"Documents", L"User Home", L"Wallpapers", L"This PC (C:)" };
            for (int i = 0; i < 5; ++i)
            {
                HWND b = CreateWindowW(L"BUTTON", qaNames[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       12, 14 + i * 40, 140, 32, hwnd, (HMENU)(INT_PTR)(IDC_QA_DESKTOP + i), NULL, NULL);
                SendMessageW(b, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }

            g_hAddr = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", g_CurDir,
                                      WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                      166, 14, 240, 26, hwnd, (HMENU)IDC_ADDR_EDIT, NULL, NULL);
            HWND bBack = CreateWindowW(L"BUTTON", L"<", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       412, 14, 28, 26, hwnd, (HMENU)IDC_BACK_BTN, NULL, NULL);
            HWND bGo = CreateWindowW(L"BUTTON", L"Go", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                     444, 14, 38, 26, hwnd, (HMENU)IDC_GO_BTN, NULL, NULL);
            HWND bUp = CreateWindowW(L"BUTTON", L"Up", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     486, 14, 38, 26, hwnd, (HMENU)IDC_UP_BTN, NULL, NULL);
            HWND bNew = CreateWindowW(L"BUTTON", L"+Dir", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      528, 14, 48, 26, hwnd, (HMENU)IDC_NEWDIR_BTN, NULL, NULL);
            HWND bTerm = CreateWindowW(L"BUTTON", L"Term", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       580, 14, 52, 26, hwnd, (HMENU)IDC_TERM_BTN, NULL, NULL);
            HWND bAi = CreateWindowW(L"BUTTON", L"ArnavAI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     636, 14, 76, 26, hwnd, (HMENU)IDC_AI_BTN, NULL, NULL);

            g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                      WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                      166, 82, 546, 326, hwnd, (HMENU)IDC_FILE_LIST, NULL, NULL);
            g_hPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"QuickLook Preview",
                                         WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                         720, 48, 224, 392, hwnd, (HMENU)IDC_PREVIEW_EDIT, NULL, NULL);
            HWND bQL = CreateWindowW(L"BUTTON", L"QuickLook Preview", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     720, 14, 224, 26, hwnd, (HMENU)IDC_QUICKLOOK_BTN, NULL, NULL);

            g_hFilter = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                        166, 48, 326, 26, hwnd, (HMENU)IDC_FILTER_EDIT, NULL, NULL);
            HWND bFind = CreateWindowW(L"BUTTON", L"Filter", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       498, 48, 80, 26, hwnd, (HMENU)IDC_FIND_BTN, NULL, NULL);
            HWND bAiFile = CreateWindowW(L"BUTTON", L"AI Inspect File", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         584, 48, 128, 26, hwnd, (HMENU)IDC_AI_FILE_BTN, NULL, NULL);

            g_hRename = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                        166, 414, 240, 26, hwnd, (HMENU)IDC_RENAME_EDIT, NULL, NULL);
            HWND bRen = CreateWindowW(L"BUTTON", L"Rename", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      412, 414, 78, 26, hwnd, (HMENU)IDC_RENAME_BTN, NULL, NULL);
            HWND bDel = CreateWindowW(L"BUTTON", L"Delete", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      496, 414, 78, 26, hwnd, (HMENU)IDC_DELETE_BTN, NULL, NULL);
            HWND bDrop = CreateWindowW(L"BUTTON", L"Send to Dropzone", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       580, 414, 132, 26, hwnd, (HMENU)IDC_DROP_BTN, NULL, NULL);

            HWND ctrls[] = { g_hAddr, bBack, bGo, bUp, bNew, bTerm, bAi, g_hFilter, bFind, bAiFile, g_hList, g_hPreview, bQL, g_hRename, bRen, bDel, bDrop };
            for (int i = 0; i < 17; ++i)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);

            DWORD drvMask = GetLogicalDrives();
            g_DriveCount = 0;
            for (int d = 0; d < 26 && g_DriveCount < 6; ++d)
            {
                if (drvMask & (1U << d))
                {
                    WCHAR lbl[32];
                    _snwprintf(g_DriveRoots[g_DriveCount], 3, L"%c:\\", L'A' + d);
                    g_DriveRoots[g_DriveCount][3] = L'\0';
                    _snwprintf(lbl, _countof(lbl) - 1, L"Drive (%c:)", L'A' + d);
                    lbl[_countof(lbl) - 1] = L'\0';
                    HWND bDrv = CreateWindowW(L"BUTTON", lbl, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                              12, 224 + g_DriveCount * 34, 140, 28,
                                              hwnd, (HMENU)(INT_PTR)(IDC_DRIVE_BASE + g_DriveCount), NULL, NULL);
                    SendMessageW(bDrv, WM_SETFONT, (WPARAM)g_hFont, TRUE);
                    g_DriveCount++;
                }
            }

            NavigateTo(L"C:\\");
            break;
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT side = { 0, 0, 158, 492 };
            HBRUSH hSide = CreateSolidBrush(RGB(238, 242, 247));
            FillRect(hdc, &side, hSide);
            DeleteObject(hSide);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_COMMAND:
        {
            WCHAR target[MAX_PATH];
            WORD id = LOWORD(wParam);
            if (id == IDC_QA_DESKTOP)
            {
                ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop", target, _countof(target));
                NavigateTo(target);
            }
            else if (id == IDC_QA_DOCS)
            {
                ExpandEnvironmentStringsW(L"%USERPROFILE%\\Documents", target, _countof(target));
                NavigateTo(target);
            }
            else if (id == IDC_QA_DOWNLOADS)
            {
                ExpandEnvironmentStringsW(L"%USERPROFILE%", target, _countof(target));
                NavigateTo(target);
            }
            else if (id == IDC_QA_WALLS)
            {
                ExpandEnvironmentStringsW(L"%SystemRoot%\\Web\\Wallpaper", target, _countof(target));
                NavigateTo(target);
            }
            else if (id == IDC_QA_CDRIVE)
            {
                NavigateTo(L"C:\\");
            }
            else if (id == IDC_BACK_BTN)
            {
                NavigateTo(g_PrevDir);
            }
            else if (id == IDC_TERM_BTN)
            {
                WCHAR args[MAX_PATH + 32];
                _snwprintf(args, _countof(args) - 1, L"/k cd /d \"%s\"", g_CurDir);
                args[_countof(args) - 1] = L'\0';
                ShellExecuteW(hwnd, L"open", L"cmd.exe", args, g_CurDir, SW_SHOWNORMAL);
            }
            else if (id == IDC_QUICKLOOK_BTN)
            {
                UpdateQuickLookPreview();
            }
            else if (id == IDC_GO_BTN)
            {
                GetWindowTextW(g_hAddr, target, _countof(target));
                NavigateTo(target);
            }
            else if (id == IDC_UP_BTN)
            {
                lstrcpynW(target, g_CurDir, _countof(target));
                WCHAR* slash = wcsrchr(target, L'\\');
                if (slash && slash > target + 2) *slash = L'\0';
                else if (wcslen(target) >= 3) target[3] = L'\0';
                NavigateTo(target);
            }
            else if (id == IDC_NEWDIR_BTN)
            {
                _snwprintf(target, _countof(target) - 1,
                           (g_CurDir[wcslen(g_CurDir) - 1] == L'\\') ? L"%sNew Folder" : L"%s\\New Folder", g_CurDir);
                target[_countof(target) - 1] = L'\0';
                CreateDirectoryW(target, NULL);
                NavigateTo(g_CurDir);
            }
            else if (id == IDC_AI_BTN)
            {
                AskAiAboutFolder(hwnd);
            }
            else if (id == IDC_FIND_BTN)
            {
                WCHAR f[128];
                GetWindowTextW(g_hFilter, f, _countof(f));
                NavigateToFiltered(g_CurDir, f);
            }
            else if (id == IDC_AI_FILE_BTN)
            {
                InspectSelectedFileWithAi(hwnd);
            }
            else if (id == IDC_RENAME_BTN)
            {
                RenameSelectedItem(hwnd);
            }
            else if (id == IDC_DELETE_BTN)
            {
                DeleteSelectedItem(hwnd);
            }
            else if (id == IDC_DROP_BTN)
            {
                SendSelectedToDropzone(hwnd);
            }
            else if (id >= IDC_DRIVE_BASE && id < IDC_DRIVE_BASE + g_DriveCount)
            {
                NavigateTo(g_DriveRoots[id - IDC_DRIVE_BASE]);
            }
            else if (id == IDC_FILE_LIST && HIWORD(wParam) == LBN_DBLCLK)
            {
                OpenSelected(hwnd);
            }
            else if (id == IDC_FILE_LIST && HIWORD(wParam) == LBN_SELCHANGE)
            {
                WCHAR full[MAX_PATH], item[MAX_PATH];
                if (GetSelectedItemPath(full, _countof(full), item, _countof(item), NULL))
                    SetWindowTextW(g_hRename, item);
                UpdateQuickLookPreview();
            }
            break;
        }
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
    wc.lpszClassName = L"ArnavFilesClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavFilesClass", L"ArnavFiles - Explorer & Finder QuickLook",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                60, 60, 964, 492, NULL, NULL, hInstance, NULL);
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
