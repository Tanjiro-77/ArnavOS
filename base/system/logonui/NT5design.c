/*
 * COPYRIGHT:   See COPYING in the top level directory
 * PROJECT:     ReactOS Logon User Interface Host
 * FILE:        base/system/logonui/NT5design.c
 * PROGRAMMERS: Ged Murphy (gedmurphy@reactos.org)
 * MODIFIED:    Arnav Khari - Centered modern card layout with banner
 */

#include "logonui.h"
#include <strsafe.h>


/* GLOBALS ******************************************************************/

#define NT5_TOP_BORDER_HEIGHT       80
#define NT5_BOTTOM_BORDER_HEIGHT    96

/* Card dimensions for modern centered layout */
#define CARD_WIDTH                  420
#define CARD_HEIGHT                 320
#define CARD_CORNER_RADIUS          12


/* FUNCTIONS ****************************************************************/

static VOID
NT5_DrawLogoffCaptionText(LPWSTR lpText,
                          HDC hdcMem)
{
    HFONT hFont;
    LOGFONTW LogFont;
    RECT TextRect;
    INT PrevBkMode;

    /* Setup the font we'll use */
    ZeroMemory(&LogFont, sizeof(LOGFONTW));
    LogFont.lfCharSet = DEFAULT_CHARSET;
    LogFont.lfHeight = 22;
    LogFont.lfWeight = 109; // From WinXP disassembly
    StringCchCopyW(LogFont.lfFaceName, _countof(LogFont.lfFaceName), L"Segoe UI");

    /* Create it */
    hFont = CreateFontIndirectW(&LogFont);
    if (hFont)
    {
        /* Set the font and font colour */
        SelectObject(hdcMem, hFont);
        SetTextColor(hdcMem, RGB(255, 255, 255));

        /* Create the text rect - centered in card */
        INT cardLeft = (g_pInfo->cx - CARD_WIDTH) / 2;
        INT cardTop = (g_pInfo->cy - CARD_HEIGHT) / 2;
        TextRect.top = cardTop + 200;
        TextRect.bottom = cardTop + 200 + (GetDeviceCaps(hdcMem, LOGPIXELSY));
        TextRect.left = cardLeft + 20;
        TextRect.right = cardLeft + CARD_WIDTH - 20;

        /* Set the background mode to transparent */
        PrevBkMode = SetBkMode(hdcMem, TRANSPARENT);

        /* Draw the text to the mem DC */
        DrawTextW(hdcMem,
                  lpText,
                  -1,
                  &TextRect,
                  DT_NOPREFIX | DT_WORDBREAK | DT_CENTER);

        /* Set the previous background mode */
        SetBkMode(hdcMem, PrevBkMode);

        /* Delete the font */
        DeleteObject(hFont);
    }
}

static VOID
NT5_DrawBannerInCard(HDC hdcMem)
{
    HBITMAP hBitmap;
    BITMAP bitmap;
    HDC hTempDC;

    /* Load the banner */
    hBitmap = (HBITMAP)LoadImageW(g_pInfo->hInstance,
                                  MAKEINTRESOURCEW(IDB_BANNER),
                                  IMAGE_BITMAP,
                                  0,
                                  0,
                                  LR_DEFAULTCOLOR);
    if (hBitmap)
    {
        /* Get the bitmap dimensions */
        GetObjectW(hBitmap, sizeof(BITMAP), &bitmap);

        /* Create a temp DC for the bitmap */
        hTempDC = CreateCompatibleDC(hdcMem);
        if (hTempDC)
        {
            /* Select the bitmap onto the temp DC */
            SelectObject(hTempDC, hBitmap);

            /* Center banner in card */
            INT cardLeft = (g_pInfo->cx - CARD_WIDTH) / 2;
            INT cardTop = (g_pInfo->cy - CARD_HEIGHT) / 2;
            INT bannerLeft = cardLeft + (CARD_WIDTH - bitmap.bmWidth) / 2;
            INT bannerTop = cardTop + 30;

            /* Paint it onto the card */
            BitBlt(hdcMem,
                   bannerLeft,
                   bannerTop,
                   bitmap.bmWidth,
                   bitmap.bmHeight,
                   hTempDC,
                   0,
                   0,
                   SRCCOPY);

            /* Delete the DC */
            DeleteDC(hTempDC);
        }

        /* Delete the bitmap */
        DeleteObject(hBitmap);
    }
}

static VOID
DrawModernCardBackground(HDC hdcMem)
{
    /* Draw rounded rectangle card background */
    INT cardLeft = (g_pInfo->cx - CARD_WIDTH) / 2;
    INT cardTop = (g_pInfo->cy - CARD_HEIGHT) / 2;

    /* Create a dark semi-transparent background for the card */
    HBRUSH hCardBrush = CreateSolidBrush(RGB(30, 30, 40));
    RECT cardRect = {cardLeft, cardTop, cardLeft + CARD_WIDTH, cardTop + CARD_HEIGHT};
    FillRect(hdcMem, &cardRect, hCardBrush);
    DeleteObject(hCardBrush);

    /* Draw subtle border */
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(80, 80, 100));
    HPEN hOldPen = SelectObject(hdcMem, hBorderPen);
    HBRUSH hOldBrush = SelectObject(hdcMem, GetStockObject(NULL_BRUSH));

    RoundRect(hdcMem, cardLeft, cardTop, cardLeft + CARD_WIDTH, cardTop + CARD_HEIGHT,
              CARD_CORNER_RADIUS, CARD_CORNER_RADIUS);

    SelectObject(hdcMem, hOldPen);
    SelectObject(hdcMem, hOldBrush);
    DeleteObject(hBorderPen);
}

static VOID
DrawProductName(HDC hdcMem)
{
    HFONT hFont;
    LOGFONTW LogFont;
    RECT TextRect;
    INT PrevBkMode;

    /* Setup the font for product name */
    ZeroMemory(&LogFont, sizeof(LOGFONTW));
    LogFont.lfCharSet = DEFAULT_CHARSET;
    LogFont.lfHeight = 28;
    LogFont.lfWeight = 400;
    StringCchCopyW(LogFont.lfFaceName, _countof(LogFont.lfFaceName), L"Segoe UI");

    hFont = CreateFontIndirectW(&LogFont);
    if (hFont)
    {
        WCHAR szBanner[128] = L"ArnavOS 1.0.0-release";
        HKEY hKeyLock = NULL;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", 0, KEY_READ, &hKeyLock) == ERROR_SUCCESS)
        {
            DWORD cb = sizeof(szBanner);
            RegQueryValueExW(hKeyLock, L"BannerText", NULL, NULL, (LPBYTE)szBanner, &cb);
            szBanner[_countof(szBanner) - 1] = L'\0';
            RegCloseKey(hKeyLock);
        }

        SelectObject(hdcMem, hFont);
        SetTextColor(hdcMem, RGB(220, 220, 230));

        INT cardLeft = (g_pInfo->cx - CARD_WIDTH) / 2;
        INT cardTop = (g_pInfo->cy - CARD_HEIGHT) / 2;
        TextRect.top = cardTop + 160;
        TextRect.bottom = cardTop + 160 + 40;
        TextRect.left = cardLeft + 20;
        TextRect.right = cardLeft + CARD_WIDTH - 20;

        PrevBkMode = SetBkMode(hdcMem, TRANSPARENT);

        DrawTextW(hdcMem,
                  szBanner,
                  -1,
                  &TextRect,
                  DT_NOPREFIX | DT_WORDBREAK | DT_CENTER);

        SetBkMode(hdcMem, PrevBkMode);
        DeleteObject(hFont);
    }
}

static VOID
NT5_DrawLockScreenClock(HDC hdcMem)
{
    SYSTEMTIME st;
    WCHAR szTime[32], szDate[64];
    HFONT hTimeFont, hDateFont;
    LOGFONTW lf;
    RECT rc;
    INT PrevBkMode;
    DWORD dwClock24 = 1;
    COLORREF crAccent = RGB(56, 189, 248);
    HKEY hKeyLock = NULL;

    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", 0, KEY_READ, &hKeyLock) == ERROR_SUCCESS)
    {
        DWORD cb = sizeof(DWORD);
        RegQueryValueExW(hKeyLock, L"Clock24h", NULL, NULL, (LPBYTE)&dwClock24, &cb);
        cb = sizeof(COLORREF);
        RegQueryValueExW(hKeyLock, L"AccentColor", NULL, NULL, (LPBYTE)&crAccent, &cb);
        RegCloseKey(hKeyLock);
    }

    GetLocalTime(&st);
    if (dwClock24)
    {
        wsprintfW(szTime, L"%02u:%02u", st.wHour, st.wMinute);
    }
    else
    {
        WORD hr = st.wHour % 12;
        if (hr == 0) hr = 12;
        wsprintfW(szTime, L"%u:%02u %s", hr, st.wMinute, (st.wHour >= 12) ? L"PM" : L"AM");
    }
    wsprintfW(szDate, L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);

    ZeroMemory(&lf, sizeof(lf));
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfHeight = 56;
    lf.lfWeight = 300;
    StringCchCopyW(lf.lfFaceName, _countof(lf.lfFaceName), L"Segoe UI");

    PrevBkMode = SetBkMode(hdcMem, TRANSPARENT);
    hTimeFont = CreateFontIndirectW(&lf);
    if (hTimeFont)
    {
        SelectObject(hdcMem, hTimeFont);
        SetTextColor(hdcMem, RGB(248, 250, 252));
        rc.left = 0;
        rc.right = g_pInfo->cx;
        rc.top = 36;
        rc.bottom = 104;
        DrawTextW(hdcMem, szTime, -1, &rc, DT_CENTER | DT_SINGLELINE);
        DeleteObject(hTimeFont);
    }

    lf.lfHeight = 18;
    lf.lfWeight = 400;
    hDateFont = CreateFontIndirectW(&lf);
    if (hDateFont)
    {
        SelectObject(hdcMem, hDateFont);
        SetTextColor(hdcMem, crAccent);
        rc.left = 0;
        rc.right = g_pInfo->cx;
        rc.top = 100;
        rc.bottom = 130;
        DrawTextW(hdcMem, szDate, -1, &rc, DT_CENTER | DT_SINGLELINE);
        DeleteObject(hDateFont);
    }
    SetBkMode(hdcMem, PrevBkMode);
}

VOID
NT5_RefreshLogoffScreenText(LPWSTR lpText,
                            HDC hdcMem)
{
    /* FIXME: clear previous text */

    /* Draw the new text */
    NT5_DrawLogoffCaptionText(lpText, hdcMem);
}

VOID
NT5_CreateLogoffScreen(LPWSTR lpText,
                       HDC hdcMem)
{
    LPCWSTR lpDisplayText = lpText;

    if (!lpText || wcsstr(lpText, L"Shutting down") || wcsstr(lpText, L"shutdown"))
        lpDisplayText = L"Shutting down ArnavOS...";
    else if (wcsstr(lpText, L"Restarting") || wcsstr(lpText, L"restart"))
        lpDisplayText = L"Restarting ArnavOS...";
    else if (wcsstr(lpText, L"Sleep") || wcsstr(lpText, L"Stand by"))
        lpDisplayText = L"Sleeping...";

    /* Draw the banner in card */
    NT5_DrawBannerInCard(hdcMem);

    /* Draw the first text string */
    NT5_DrawLogoffCaptionText((LPWSTR)lpDisplayText, hdcMem);
}

HDC
NT5_DrawBaseBackground(HDC hdcDesktop)
{
    HBITMAP hBitmap = NULL;
    HDC hdcMem = NULL;

    /* Create an off screen DC to match the desktop DC */
    hdcMem = CreateCompatibleDC(hdcDesktop);
    if (hdcMem)
    {
        /* Create a bitmap to draw the logoff screen onto */
        hBitmap = CreateCompatibleBitmap(hdcDesktop, g_pInfo->cx, g_pInfo->cy);
        if (hBitmap)
        {
            /* Select it onto our off screen DC*/
            SelectObject(hdcMem, hBitmap);

            /* Fill entire background with dark color or Spotlight wallpaper */
            HBRUSH hBgBrush = CreateSolidBrush(RGB(11, 15, 25));
            PatBlt(hdcMem, 0, 0, g_pInfo->cx, g_pInfo->cy, PATCOPY);
            DeleteObject(hBgBrush);

            {
                WCHAR szRawWall[MAX_PATH] = L"%SystemRoot%\\Web\\Wallpaper\\ArnavOS_Wallpaper_01.bmp";
                WCHAR szWall[MAX_PATH];
                HKEY hKeyLock = NULL;
                if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", 0, KEY_READ, &hKeyLock) == ERROR_SUCCESS)
                {
                    DWORD cb = sizeof(szRawWall);
                    RegQueryValueExW(hKeyLock, L"Wallpaper", NULL, NULL, (LPBYTE)szRawWall, &cb);
                    szRawWall[_countof(szRawWall) - 1] = L'\0';
                    RegCloseKey(hKeyLock);
                }
                ExpandEnvironmentStringsW(szRawWall, szWall, _countof(szWall));
                HBITMAP hWall = (HBITMAP)LoadImageW(NULL, szWall, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
                if (hWall)
                {
                    BITMAP bmWall;
                    HDC hWallDC = CreateCompatibleDC(hdcDesktop);
                    if (hWallDC)
                    {
                        GetObjectW(hWall, sizeof(BITMAP), &bmWall);
                        SelectObject(hWallDC, hWall);
                        SetStretchBltMode(hdcMem, HALFTONE);
                        StretchBlt(hdcMem, 0, 0, g_pInfo->cx, g_pInfo->cy,
                                   hWallDC, 0, 0, bmWall.bmWidth, bmWall.bmHeight, SRCCOPY);
                        DeleteDC(hWallDC);
                    }
                    DeleteObject(hWall);
                }
            }

            /* Draw Lock Screen clock & date */
            NT5_DrawLockScreenClock(hdcMem);

            /* Draw the modern centered card */
            DrawModernCardBackground(hdcMem);

            /* Draw product name */
            DrawProductName(hdcMem);

            /* Draw the banner image in card */
            NT5_DrawBannerInCard(hdcMem);

            /* Delete the bitmap */
            DeleteObject(hBitmap);
        }
    }

    return hdcMem;
}

/* EOF */