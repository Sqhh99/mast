// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// tests/locale/pages.c: the code pages of Japanese, Chinese and Korean, 932, 936, 949 and 950. The counts and sums of all their
// characters are those of the Unicode Consortium's bestfit files for these pages. The exit code is how many checks failed.

#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed, checks;
#define CHECK(x) (checks++, (x) ? (void)0 : (void)(printf("FAIL line %d, page %u: %s\n", __LINE__, page, #x), failed++))

static const struct {
    UINT page, pairs, sum, units, back;
    BYTE lead[5];
    WCHAR none;
    const char *bytes;
    const WCHAR *text;
} pages[] = {
    {932, 9604, 0x96FFB950, 9274, 0x5FA61F4A, {0x81, 0x9F, 0xE0, 0xFC, 0}, 0x30FB, "\x93\xFA\x96{\x8C\xEA\xB1 \\", L"\x65E5\x672C\x8A9E\xFF71 \\"},
    {936, 23940, 0x09393888, 23942, 0x227415CB, {0x81, 0xFE, 0}, '?', "\xD6\xD0\xCE\xC4 \x80\x81@", L"\x4E2D\x6587 \x20AC\x4E02"},
    {949, 17236, 0xF447C48F, 17238, 0x1C942F49, {0x81, 0xFE, 0}, '?', "\xC7\xD1\xB1\xDB \x81" "A", L"\xD55C\xAE00 \xAC02"},
    {950, 19720, 0x470817E1, 19712, 0xE5426C1D, {0x81, 0xFE, 0}, '?', "\xA4\xA4\xA4\xE5 \xB3\\", L"\x4E2D\x6587 \x8A31"},
};

// All pairs of bytes, and all units, one at a time.
static void whole(UINT page, UINT pairs, UINT sum, UINT units, UINT back) {
    UINT n = 0, all = 0;
    for (UINT a = 0x80; a < 0x100; a++) for (UINT b = 0x40; b < 0x100 && IsDBCSLeadByteEx(page, a); b++) {
        char c[2] = {(char)a, (char)b};
        WCHAR w[4];
        if (MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, c, 2, w, 4) == 1) n++, all = all * 31 + ((a << 8 | b) << 16 | w[0]);
    }
    CHECK(n == pairs), CHECK(all == sum);
    n = all = 0;
    for (UINT u = 0x80; u < 0x10000; u++) {
        WCHAR w = (WCHAR)u;
        BYTE c[4];
        BOOL lost = FALSE;
        int size = WideCharToMultiByte(page, WC_NO_BEST_FIT_CHARS, &w, 1, (char *)c, 4, NULL, &lost);
        if (!lost) n++, all = all * 31 + (u << 16 | (size == 2 ? c[0] << 8 | c[1] : c[0]));
    }
    CHECK(n == units), CHECK(all == back);
}
static void broken(UINT page, WCHAR none) {
    WCHAR w[8];
    char c[8];
    BOOL lost = FALSE;
    // A lead byte at the end, before the text's zero, and before a quote, which stays.
    CHECK(MultiByteToWideChar(page, 0, "a\x81", 2, w, 8) == 2 && w[0] == 'a' && w[1] == none);
    CHECK(MultiByteToWideChar(page, 0, "a\x81", -1, w, 8) == 3 && w[1] == none && w[2] == 0);
    CHECK(MultiByteToWideChar(page, 0, "\x81\"", 2, w, 8) == 2 && w[0] == none && w[1] == '"');
    SetLastError(0), CHECK(MultiByteToWideChar(page, MB_ERR_INVALID_CHARS, "a\x81", 2, w, 8) == 0 && GetLastError() == ERROR_NO_UNICODE_TRANSLATION);
    // What the page lacks, with the default character, with one of the program's, and with one of two bytes.
    CHECK(WideCharToMultiByte(page, 0, L"a\x0E01" L"b", -1, c, 8, NULL, &lost) == 4 && lost && !strcmp(c, "a?b"));
    CHECK(WideCharToMultiByte(page, 0, L"a\x0E01" L"b", -1, c, 8, "!", &lost) == 4 && lost && !strcmp(c, "a!b"));
    CHECK(WideCharToMultiByte(page, 0, L"a\x0E01" L"b", -1, c, 8, "\xA4\xA4", &lost) == (page == 932 ? 4 : 5) && !strcmp(c, page == 932 ? "a\xA4" "b" : "a\xA4\xA4" "b"));
    // Characters aren't cut in two where there is no room.
    SetLastError(0), CHECK(WideCharToMultiByte(page, 0, L"\x4E00", 1, c, 1, NULL, NULL) == 0 && GetLastError() == ERROR_INSUFFICIENT_BUFFER);
}
// A C++ runtime that is in the program itself makes a locale such as "Japanese_Japan.932" with these, and throws if one fails.
static BOOL CALLBACK locale(WCHAR *name, DWORD flags, LPARAM data) {
    UINT page = 0;
    CPINFO c;
    if (!name[0] || GetLocaleInfoEx(name, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER, (WCHAR *)&page, 2) != 2 || page < 3) return TRUE;
    ++*(int *)data;
    if (!IsValidCodePage(page) || !GetCPInfo(page, &c)) printf("  %ls has code page %u, which isn't there\n", name, page), failed++;
    return TRUE;
}
static int names;
static BOOL CALLBACK listed(WCHAR *name) { UINT n = wcstoul(name, NULL, 10); names += n == 932 || n == 936 || n == 949 || n == 950; return TRUE; }

int main(void) {
    UINT page = 0;
    int locales = 0;
    for (unsigned i = 0; i < sizeof pages / sizeof *pages; i++) {
        CPINFO c;
        CPINFOEXW x;
        WCHAR w[64];
        char back[64];
        const char *t = pages[i].bytes;
        int size = (int)strlen(t), units = lstrlenW(pages[i].text);
        page = pages[i].page;
        CHECK(IsValidCodePage(page));
        CHECK(GetCPInfo(page, &c) && c.MaxCharSize == 2 && c.DefaultChar[0] == '?' && !c.DefaultChar[1] && !strcmp((char *)c.LeadByte, (const char *)pages[i].lead));
        CHECK(GetCPInfoExW(page, 0, &x) && x.CodePage == page && x.UnicodeDefaultChar == pages[i].none && x.MaxCharSize == 2 && !strcmp((char *)x.LeadByte, (const char *)pages[i].lead));
        CHECK(!IsDBCSLeadByteEx(page, 'a') && IsDBCSLeadByteEx(page, 0x81) && !IsDBCSLeadByteEx(page, 0x80) && !IsDBCSLeadByteEx(page, 0xFF));
        CHECK(!!IsDBCSLeadByteEx(page, 0xB1) == (page != 932));
        CHECK(MultiByteToWideChar(page, 0, t, -1, NULL, 0) == units + 1);
        CHECK(MultiByteToWideChar(page, MB_PRECOMPOSED | MB_ERR_INVALID_CHARS, t, -1, w, 64) == units + 1 && !lstrcmpW(w, pages[i].text));
        CHECK(WideCharToMultiByte(page, 0, w, -1, back, 64, NULL, NULL) == size + 1 && !strcmp(back, t));
        // A long text goes no other way than a short one.
        {
            static char many[4096], again[4096];
            static WCHAR wide[4096];
            int k = 0, n;
            while (k + size < 4000) memcpy(many + k, t, size), k += size;
            many[k] = 0;
            n = MultiByteToWideChar(page, 0, many, -1, wide, 4096);
            CHECK(n == k / size * units + 1 && !memcmp(wide + n - 1 - units, pages[i].text, units * sizeof(WCHAR)));
            CHECK(WideCharToMultiByte(page, 0, wide, -1, again, 4096, NULL, NULL) == k + 1 && !strcmp(again, many));
        }
        CHECK(CharNextExA((WORD)page, t, 0) == t + 2 && CharNextExA((WORD)page, "a", 0)[0] == 0 && CharPrevExA((WORD)page, t, t + 4, 0) == t + 2);
        broken(page, pages[i].none);
        whole(page, pages[i].pairs, pages[i].sum, pages[i].units, pages[i].back);
    }
    page = 0;
    CHECK(IsDBCSLeadByte(0x81) == (GetACP() == 932)), CHECK(!IsDBCSLeadByteEx(1252, 0x81));
    CHECK(EnumSystemCodePagesW(listed, CP_INSTALLED) && names == 4);
    CHECK(EnumSystemLocalesEx(locale, LOCALE_ALL, (LPARAM)&locales, NULL) && locales > 50);
    printf("code pages: %d checks, %d failed\n", checks, failed);
    return failed;
}
