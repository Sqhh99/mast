// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// A program behind another one shows a notice, as Steam does its notifications: a window above all others with no button in the taskbar, which
// was WS_EX_NOACTIVATE and isn't any more, shown with SW_SHOW, and with the focus given to a window in it. It is seen, and the one in front
// stays there. The person's click on it brings the program to the front, and so does SetForegroundWindow. See tests/gui/run.sh, whose script
// goes to another program and clicks.
#include <windows.h>
#include <stdio.h>

static int wrong, comings, goings;
#define CHECK(x) do { if (!(x)) { printf("notice.c:%d: %s\n", __LINE__, #x); wrong++; } } while (0)
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_ACTIVATEAPP) { if (a) comings++; else goings++; }
    return DefWindowProcW(w, m, a, b);
}
static void pump(DWORD ms) { DWORD t = GetTickCount(); MSG m; while (GetTickCount() - t < ms) { while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(5); } }
static BOOL reaches(int *what, int count) { DWORD t = GetTickCount(); while (*what < count && GetTickCount() - t < 15000) pump(20); return *what == count; }
static void say(const char *what) { printf("%s\n", what); fflush(stdout); }
static HWND notice(const WCHAR *title) {
    HWND w = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"notice", title, WS_POPUP, 300, 300, 280, 70, NULL, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(w, GWL_EXSTYLE, WS_EX_TOOLWINDOW | WS_EX_TOPMOST);
    SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    return w;
}
int main(void) {
    WNDCLASSW c = { 0, proc, 0, 0, GetModuleHandleW(NULL), NULL, NULL, (HBRUSH)(COLOR_WINDOW + 1), NULL, L"notice" };
    RegisterClassW(&c);
    HWND main = CreateWindowExW(0, L"notice", L"Notice main", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 400, 300, NULL, NULL, c.hInstance, NULL);
    CHECK(GetForegroundWindow() == main && comings == 1);
    say("main");
    CHECK(reaches(&goings, 1));

    HWND n = notice(L"Notice one"), in = CreateWindowExW(0, L"notice", L"", WS_CHILD | WS_VISIBLE, 0, 0, 280, 70, n, NULL, c.hInstance, NULL);
    ShowWindow(n, SW_SHOW);
    SetFocus(in);
    pump(400);
    CHECK(IsWindowVisible(n) && comings == 1);
    CHECK(GetFocus() == in && GetActiveWindow() != n && GetForegroundWindow() != n);
    DestroyWindow(n);
    pump(200);
    CHECK(comings == 1);
    n = notice(L"Notice two");
    SetWindowPos(n, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    pump(400);
    CHECK(IsWindowVisible(n) && comings == 1 && GetForegroundWindow() != n);
    say("click");
    CHECK(reaches(&comings, 2) && GetForegroundWindow() == n);
    say("clicked");
    CHECK(reaches(&goings, 2));
    DestroyWindow(n);

    n = notice(L"Notice three");
    ShowWindow(n, SW_SHOW);
    CHECK(SetForegroundWindow(n) && GetForegroundWindow() == n && comings == 3);
    DestroyWindow(n);
    // In front, one is active as it is shown.
    pump(200);
    SetForegroundWindow(main);
    n = notice(L"Notice four");
    ShowWindow(n, SW_SHOW);
    CHECK(GetForegroundWindow() == n && GetActiveWindow() == n);
    DestroyWindow(n);
    return wrong;
}
