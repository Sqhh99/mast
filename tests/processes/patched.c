// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// Code that a program reads over code that it ran already, from a pipe, a file and a socket, as Persona 5 Royal does when it starts: what came runs
// then, and nothing of it is lost.
#include <winsock2.h>
#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <string.h>
static int wrong;
#define CHECK(x) do { if (!(x)) { wrong++; printf("patched.c:%d: %s (error %lu)\n", __LINE__, #x, GetLastError()); } } while (0)
typedef NTSTATUS(NTAPI *READ)(HANDLE, HANDLE, void *, void *, IO_STATUS_BLOCK *, void *, ULONG, LARGE_INTEGER *, ULONG *);
enum { PAGE = 4096, MANY = 5 * PAGE };
static unsigned char *code, many[MANY];

// mov eax, v; ret
static const unsigned char *gives(int v) { static unsigned char c[6]; c[0] = 0xB8; memcpy(c + 1, &v, 4); c[5] = 0xC3; return c; }
static int run(int at) { return ((int (*)(void))(code + at))(); }
static void ready(int v) { memcpy(code, gives(v), 6); CHECK(run(0) == v); }

int main(void) {
    READ read = (READ)(void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtReadFile");
    HANDLE from, to, f;
    DWORD n = 0;
    IO_STATUS_BLOCK io;
    code = VirtualAlloc(NULL, MANY, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    CHECK(code && read);
    if (!code || !read) return 1;
    for (int i = 0; i < MANY; i++) many[i] = (unsigned char)(i * 2654435761u >> 13);

    // A pipe.
    CHECK(CreatePipe(&from, &to, NULL, MANY));
    ready(1);
    CHECK(WriteFile(to, gives(2), 6, &n, NULL) && PeekNamedPipe(from, code, 6, &n, NULL, NULL) && n == 6 && run(0) == 2);
    CHECK(ReadFile(from, code + 64, 6, &n, NULL) && n == 6 && run(64) == 2);
    CHECK(WriteFile(to, gives(3), 6, &n, NULL) && read(from, NULL, NULL, NULL, &io, code, 6, NULL, NULL) == 0 && io.Information == 6 && run(0) == 3);
    // Only what came is written.
    code[6] = 0x77;
    CHECK(WriteFile(to, gives(4), 6, &n, NULL) && ReadFile(from, code, PAGE, &n, NULL) && n == 6 && run(0) == 4 && code[6] == 0x77);
    // One with a name, by an OVERLAPPED.
    char name[64];
    snprintf(name, sizeof name, "\\\\.\\pipe\\mast.patched.%lu", GetCurrentProcessId());
    HANDLE server = CreateNamedPipeA(name, PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED, PIPE_TYPE_BYTE, 1, 4096, 4096, 0, NULL), client = CreateFileA(name, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    OVERLAPPED o = { .hEvent = CreateEventA(NULL, TRUE, FALSE, NULL) };
    CHECK(server != INVALID_HANDLE_VALUE && client != INVALID_HANDLE_VALUE);
    CHECK(!ReadFile(server, code, 6, NULL, &o) && GetLastError() == ERROR_IO_PENDING && run(0) == 4);
    CHECK(WriteFile(client, gives(5), 6, &n, NULL) && GetOverlappedResult(server, &o, &n, TRUE) && n == 6 && run(0) == 5);
    CloseHandle(server);
    CloseHandle(client);

    // A file: a little of it, and several pages of which one ran.
    f = CreateFileA("patched.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    CHECK(f != INVALID_HANDLE_VALUE && WriteFile(f, gives(6), 6, &n, NULL) && WriteFile(f, many, MANY, &n, NULL));
    CHECK(SetFilePointer(f, 0, NULL, FILE_BEGIN) == 0 && ReadFile(f, code, 6, &n, NULL) && n == 6 && run(0) == 6);
    memcpy(code + 2 * PAGE, gives(7), 6);
    CHECK(run(2 * PAGE) == 7);
    CHECK(ReadFile(f, code, MANY, &n, NULL) && n == MANY && !memcmp(code, many, MANY));
    CloseHandle(f);

    // A socket, into two buffers of which the second ran.
    WSADATA start;
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    int length = sizeof a;
    CHECK(WSAStartup(0x202, &start) == 0);
    SOCKET door = socket(AF_INET, SOCK_STREAM, 0), one = socket(AF_INET, SOCK_STREAM, 0), other;
    CHECK(!bind(door, (struct sockaddr *)&a, length) && !listen(door, 1) && !getsockname(door, (struct sockaddr *)&a, &length) && !connect(one, (struct sockaddr *)&a, length));
    other = accept(door, NULL, NULL);
    ready(8);
    CHECK(send(one, (const char *)gives(9), 6, 0) == 6 && recv(other, (char *)code, 6, MSG_PEEK) == 6 && run(0) == 9);
    CHECK(recv(other, (char *)code + 64, 6, 0) == 6 && run(64) == 9);
    static unsigned char plain[3 * PAGE];
    ready(10);
    CHECK(send(one, (const char *)many, MANY, 0) == MANY);
    for (DWORD got = 0, k; got < MANY; got += k) {
        WSABUF into[2] = { { got < sizeof plain ? sizeof plain - got : 0, (char *)plain + (got < sizeof plain ? got : 0) }, { got < sizeof plain ? MANY - sizeof plain : MANY - got, (char *)code + (got < sizeof plain ? 0 : got - sizeof plain) } };
        DWORD flags = 0;
        k = 0;
        if (WSARecv(other, into, 2, &k, &flags, NULL, NULL) || !k) { CHECK(!"all of it comes"); break; }
    }
    CHECK(!memcmp(plain, many, sizeof plain) && !memcmp(code, many + sizeof plain, MANY - sizeof plain));
    closesocket(one);
    closesocket(other);
    closesocket(door);
    printf("patched: %d wrong\n", wrong);
    return wrong != 0;
}
