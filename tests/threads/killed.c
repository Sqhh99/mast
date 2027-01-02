// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// A DLL that has a record of each thread in its thread-local storage, all in a list, as Steam's tier0_s64.dll does. It takes a record off the
// list as it hears that the thread ends. Of a thread that TerminateThread ends it doesn't hear, so that record has to stay as it is.
#include <windows.h>
#include <stdio.h>

typedef struct Record { struct Record *next, *before; DWORD mark; char more[400]; } Record;
enum { MARK = 0x12345678 };
#ifdef KILLED_DLL
extern ULONG _tls_index;
extern char _tls_start[];
__attribute__((section(".tls$M"), used)) volatile Record each;
static Record head = { &head, &head, MARK, { 0 } };
static CRITICAL_SECTION lock;
static LONG ended;
static Record *own(void) {
    char **blocks = *(char ***)((char *)NtCurrentTeb() + (sizeof(void *) == 8 ? 0x58 : 0x2C));
    return (Record *)(blocks[_tls_index] + ((char *)&each - _tls_start));
}
__declspec(dllexport) void join(void) {
    Record *r = own();
    EnterCriticalSection(&lock);
    r->mark = MARK; r->next = head.next; r->before = &head;
    head.next->before = r; head.next = r;
    LeaveCriticalSection(&lock);
}
// How many records the list has, or -1 if one of them isn't any more what it was.
__declspec(dllexport) int count(void) {
    int n = 0;
    for (Record *r = head.next; r != &head; r = r->next, n++) if (IsBadReadPtr(r, sizeof *r) || r->mark != MARK || r->next->before != r) return -1;
    return n;
}
__declspec(dllexport) int heard(void) { return (int)ended; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, void *p) {
    (void)h; (void)p;
    if (why == DLL_PROCESS_ATTACH) InitializeCriticalSection(&lock);
    if (why == DLL_THREAD_DETACH && own()->mark == MARK) {
        Record *r = own();
        EnterCriticalSection(&lock);
        r->before->next = r->next; r->next->before = r->before;
        ended++;
        LeaveCriticalSection(&lock);
    }
    return TRUE;
}
#else
static void (*join)(void);
static HANDLE ready;
static DWORD WINAPI returns(void *p) { (void)p; join(); SetEvent(ready); return 0; }
static DWORD WINAPI stays(void *p) { (void)p; join(); SetEvent(ready); Sleep(INFINITE); return 0; }
int main(void) {
    HMODULE m = LoadLibraryA("killed.dll");
    int (*count)(void) = (int (*)(void))(void *)GetProcAddress(m, "count"), (*heard)(void) = (int (*)(void))(void *)GetProcAddress(m, "heard");
    int wrong = 0;
    join = (void (*)(void))(void *)GetProcAddress(m, "join");
    if (!join || !count || !heard) { printf("  no killed.dll: %lu\n", GetLastError()); return 1; }
    ready = CreateEventA(NULL, FALSE, FALSE, NULL);
    for (int i = 0; i < 8; i++) {
        int kill = i & 1;
        HANDLE t = CreateThread(NULL, 0, kill ? stays : returns, NULL, 0, NULL);
        WaitForSingleObject(ready, INFINITE);
        if (kill) TerminateThread(t, 5);
        WaitForSingleObject(t, INFINITE);
        // The thread gives its memory back after it is signalled.
        Sleep(20);
        // Others take all that is free.
        for (int k = 0; k < 4000; k++) { SIZE_T n = 16 + k % 2000; void *b = HeapAlloc(GetProcessHeap(), 0, n); if (b) memset(b, 0x7D, n); }
        if (heard() != i / 2 + 1 || count() != (i + 1) / 2) { printf("  thread %d, %s: %d were heard of, %d are left\n", i, kill ? "killed" : "returned", heard(), count()); wrong++; break; }
        CloseHandle(t);
    }
    puts(wrong ? "  FAILED" : "  passed");
    return wrong;
}
#endif
