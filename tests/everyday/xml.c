// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// xmllite.dll. Without arguments its checks; with a file, that file's nodes one to a line, which run.sh compares with those of another reader.
#define COBJMACROS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { checks++; if (!(x)) { failed++; printf("  %d: %s\n", __LINE__, #x); } } while (0)
static int checks, failed;
static const GUID ID_READER = {0x7279FC81, 0x709D, 0x4095, {0xB6, 0x3D, 0x69, 0xFE, 0x4B, 0x0D, 0x90, 0x30}};
static const GUID ID_WRITER = {0x7279FC88, 0x709D, 0x4095, {0xB6, 0x3D, 0x69, 0xFE, 0x4B, 0x0D, 0x90, 0x30}};
static const GUID ID_FAST = {0x862494C6, 0x1310, 0x4AAD, {0xB3, 0xCD, 0x2D, 0xBE, 0xEB, 0xF6, 0x70, 0xD3}};
static const GUID ID_STREAM = {0x0C733A30, 0x2A1C, 0x11CE, {0xAD, 0xE5, 0x00, 0xAA, 0x00, 0x44, 0x77, 0x3D}};
static const GUID ID_UNKNOWN = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

typedef struct Reader Reader;
typedef struct Writer Writer;
typedef HRESULT (WINAPI *Text)(Reader *, const WCHAR **, UINT *);
typedef struct {
    HRESULT (WINAPI *Query)(Reader *, REFIID, void **); ULONG (WINAPI *AddRef)(Reader *); ULONG (WINAPI *Release)(Reader *);
    HRESULT (WINAPI *SetInput)(Reader *, IUnknown *);
    HRESULT (WINAPI *GetProperty)(Reader *, UINT, LONG_PTR *);
    HRESULT (WINAPI *SetProperty)(Reader *, UINT, LONG_PTR);
    HRESULT (WINAPI *Read)(Reader *, int *);
    HRESULT (WINAPI *GetNodeType)(Reader *, int *);
    HRESULT (WINAPI *First)(Reader *); HRESULT (WINAPI *Next)(Reader *);
    HRESULT (WINAPI *ByName)(Reader *, const WCHAR *, const WCHAR *);
    HRESULT (WINAPI *ToElement)(Reader *);
    Text QName, Space, Local, Prefix, Value;
    HRESULT (WINAPI *Chunk)(Reader *, WCHAR *, UINT, UINT *);
    Text Base;
    BOOL (WINAPI *IsDefault)(Reader *); BOOL (WINAPI *IsEmpty)(Reader *);
    HRESULT (WINAPI *Line)(Reader *, UINT *); HRESULT (WINAPI *Column)(Reader *, UINT *);
    HRESULT (WINAPI *Count)(Reader *, UINT *); HRESULT (WINAPI *Depth)(Reader *, UINT *);
    BOOL (WINAPI *IsEOF)(Reader *);
} ReaderTable;
struct Reader { ReaderTable *v; };
typedef const WCHAR *W;
typedef struct {
    HRESULT (WINAPI *Query)(Writer *, REFIID, void **); ULONG (WINAPI *AddRef)(Writer *); ULONG (WINAPI *Release)(Writer *);
    HRESULT (WINAPI *SetOutput)(Writer *, IUnknown *);
    HRESULT (WINAPI *GetProperty)(Writer *, UINT, LONG_PTR *);
    HRESULT (WINAPI *SetProperty)(Writer *, UINT, LONG_PTR);
    HRESULT (WINAPI *Attributes)(Writer *, Reader *, BOOL);
    HRESULT (WINAPI *Attribute)(Writer *, W, W, W, W);
    HRESULT (WINAPI *CData)(Writer *, W);
    HRESULT (WINAPI *Char)(Writer *, WCHAR);
    HRESULT (WINAPI *Chars)(Writer *, W, UINT);
    HRESULT (WINAPI *Comment)(Writer *, W);
    HRESULT (WINAPI *DocType)(Writer *, W, W, W, W);
    HRESULT (WINAPI *Element)(Writer *, W, W, W, W);
    HRESULT (WINAPI *EndDocument)(Writer *); HRESULT (WINAPI *EndElement)(Writer *);
    HRESULT (WINAPI *Entity)(Writer *, W);
    HRESULT (WINAPI *FullEnd)(Writer *);
    HRESULT (WINAPI *Name)(Writer *, W); HRESULT (WINAPI *Token)(Writer *, W);
    HRESULT (WINAPI *Node)(Writer *, Reader *, BOOL); HRESULT (WINAPI *Shallow)(Writer *, Reader *, BOOL);
    HRESULT (WINAPI *Instruction)(Writer *, W, W);
    HRESULT (WINAPI *Qualified)(Writer *, W, W);
    HRESULT (WINAPI *Raw)(Writer *, W); HRESULT (WINAPI *RawChars)(Writer *, W, UINT);
    HRESULT (WINAPI *StartDocument)(Writer *, int);
    HRESULT (WINAPI *Start)(Writer *, W, W, W);
    HRESULT (WINAPI *String)(Writer *, W);
    HRESULT (WINAPI *Pair)(Writer *, WCHAR, WCHAR);
    HRESULT (WINAPI *Whitespace)(Writer *, W);
    HRESULT (WINAPI *Flush)(Writer *);
} WriterTable;
struct Writer { WriterTable *v; };
typedef struct {
    HRESULT (WINAPI *Query)(void *, REFIID, void **); ULONG (WINAPI *AddRef)(void *); ULONG (WINAPI *Release)(void *);
    HRESULT (WINAPI *SetOutput)(void *, IUnknown *);
    HRESULT (WINAPI *GetProperty)(void *, UINT, LONG_PTR *);
    HRESULT (WINAPI *SetProperty)(void *, UINT, LONG_PTR);
    void *Attributes;
    HRESULT (WINAPI *Attribute)(void *, W, UINT, W, UINT);
    void *a[5];
    HRESULT (WINAPI *Element)(void *, W, UINT, W);
    HRESULT (WINAPI *EndDocument)(void *);
    HRESULT (WINAPI *EndElement)(void *, W, UINT);
    void *b;
    HRESULT (WINAPI *FullEnd)(void *, W, UINT);
    void *c[7];
    HRESULT (WINAPI *StartDocument)(void *, int);
    HRESULT (WINAPI *Start)(void *, W, UINT);
    HRESULT (WINAPI *String)(void *, W);
    void *d[2];
    HRESULT (WINAPI *Flush)(void *);
} FastTable;
typedef struct { FastTable *v; } Fast;

static HRESULT (WINAPI *create_reader)(REFIID, void **, void *);
static HRESULT (WINAPI *create_writer)(REFIID, void **, void *);
static HRESULT (WINAPI *input_page)(void *, void *, UINT, BOOL, W, IUnknown **);
static HRESULT (WINAPI *input_name)(void *, void *, W, BOOL, W, IUnknown **);
static HRESULT (WINAPI *output_page)(void *, void *, UINT, IUnknown **);
static HRESULT (WINAPI *output_name)(void *, void *, W, IUnknown **);

// A stream of the program's. It gives `step` bytes at a time, and with `pending` says every other time that there are none yet.
typedef struct { const void *v; LONG count; const char *data; size_t size, at, step; int pending, turn; char *out; size_t wrote; } Stream;
static HRESULT WINAPI s_query(Stream *s, REFIID id, void **to) {
    *to = 0;
    if (!IsEqualGUID(id, &ID_UNKNOWN) && !IsEqualGUID(id, &ID_STREAM)) return E_NOINTERFACE;
    *to = s; s->count++; return S_OK;
}
static ULONG WINAPI s_add(Stream *s) { return ++s->count; }
static ULONG WINAPI s_release(Stream *s) { return --s->count; }
static HRESULT WINAPI s_read(Stream *s, void *to, ULONG n, ULONG *got) {
    if (s->pending && (s->turn ^= 1)) { *got = 0; return E_PENDING; }
    size_t left = s->size - s->at;
    if (n > left) n = left;
    if (s->step && n > s->step) n = s->step;
    memcpy(to, s->data + s->at, n);
    s->at += n; *got = n;
    return S_OK;
}
static HRESULT WINAPI s_write(Stream *s, const void *from, ULONG n, ULONG *put) {
    s->out = realloc(s->out, s->wrote + n + 1);
    memcpy(s->out + s->wrote, from, n);
    s->wrote += n; s->out[s->wrote] = 0;
    if (put) *put = n;
    return S_OK;
}
static const void *const s_table[] = {s_query, s_add, s_release, s_read, s_write};
static Stream stream(const char *data, size_t size, size_t step, int pending) { Stream s = {s_table, 1, data, size, 0, step, pending, 0, 0, 0}; return s; }

// What a reader gives, as text.
static char *all; static size_t used, held;
static void add(const char *t, size_t n) {
    if (used + n + 1 > held) { held = 2 * (used + n) + 256; all = realloc(all, held); }
    memcpy(all + used, t, n); used += n; all[used] = 0;
}
static void adds(const char *t) { add(t, strlen(t)); }
static void addw(const WCHAR *w, UINT n) {
    for (UINT i = 0; i < n; i++) {
        WCHAR c = w[i]; char t[12];
        if (c >= 32 && c < 127 && c != '\\') { t[0] = c; add(t, 1); } else { sprintf(t, "\\%04x", c); adds(t); }
    }
}
static void get(Reader *r, Text f) {
    const WCHAR *w = 0; UINT n = 0;
    HRESULT e = f(r, &w, &n);
    if (e || !w) { adds("?"); return; }
    if (w[n]) adds("!");
    addw(w, n);
}
static HRESULT node(Reader *r, int kind) {
    char t[64]; UINT depth = 0, count = 0;
    r->v->Depth(r, &depth); r->v->Count(r, &count);
    sprintf(t, "%u:%d ", depth, kind); adds(t);
    get(r, r->v->Space); adds("|"); get(r, r->v->QName); adds("|"); get(r, r->v->Value);
    if (r->v->IsEmpty(r)) adds("/");
    UINT seen = 0;
    for (HRESULT e = r->v->First(r); e == S_OK; e = r->v->Next(r)) {
        adds(" ["); get(r, r->v->Space); adds("|"); get(r, r->v->Prefix); adds("|"); get(r, r->v->Local); adds("="); get(r, r->v->Value);
        adds(r->v->IsDefault(r) ? "*]" : "]");
        seen++;
    }
    r->v->ToElement(r);
    if (seen != count) adds(" COUNT");
    adds("\n");
    return S_OK;
}
static HRESULT walk(Reader *r) {
    int kind; HRESULT e; char t[64];
    used = 0; add("", 0);
    for (;;) {
        do e = r->v->Read(r, &kind); while (e == E_PENDING);
        if (e != S_OK) break;
        node(r, kind);
    }
    if (e != S_FALSE) { UINT l = 0, c = 0; r->v->Line(r, &l); r->v->Column(r, &c); sprintf(t, "%08lx at %u,%u\n", e, l, c); adds(t); }
    else if (!r->v->IsEOF(r)) adds("not at the end\n");
    return e;
}
static void same(int line, const char *what, const char *wanted, const char *got) {
    checks++;
    if (strcmp(wanted, got)) { failed++; printf("  %d%s: wanted\n%s\n   got\n%s\n", line, what, wanted, got); }
}
static int parse_dtd;
/// The nodes of a document, whole, byte by byte, and with breaks.
static void nodes(int line, const char *text, size_t size, const char *wanted) {
    static const char *const how[] = {" whole", " by bytes", " with breaks"};
    for (int i = 0; i < 3; i++) {
        Reader *r = 0; Stream s = stream(text, size, i == 0 ? 0 : i == 1 ? 1 : 3, i == 2);
        create_reader(&ID_READER, (void **)&r, 0);
        if (parse_dtd) r->v->SetProperty(r, 4, 1);
        r->v->SetInput(r, (IUnknown *)&s);
        walk(r);
        same(line, how[i], wanted, all);
        if (r->v->Release(r)) { failed++; printf("  %d: the reader stays\n", line); }
        if (s.count != 1) { failed++; printf("  %d: the stream has %ld references\n", line, s.count); }
    }
}
#define NODES(text, wanted) nodes(__LINE__, text, sizeof text - 1, wanted)
#define X "http://www.w3.org/2000/xmlns/"

static void reading(void) {
    NODES("<a/>", "0:1 |a|/\n");
    NODES("<a></a>", "0:1 |a|\n1:15 |a|\n");
    NODES("<?xml version=\"1.0\" encoding='utf-8' standalone=\"yes\"?>\r\n<!-- c --><a>t</a>\n<?p  q ?>",
        "0:17 |xml| [||version=1.0] [||encoding=utf-8] [||standalone=yes]\n0:13 ||\\000a\n0:8 || c \n0:1 |a|\n1:3 ||t\n1:15 |a|\n0:13 ||\\000a\n0:7 |p|q \n");
    NODES("<a xmlns='u' xmlns:p='v' p:x='1' y='2'><p:b/><c xmlns=''/></a>",
        "0:1 u|a| [" X "||xmlns=u] [" X "|xmlns|p=v] [v|p|x=1] [||y=2]\n1:1 v|p:b|/\n1:1 |c|/ [" X "||xmlns=]\n1:15 u|a|\n");
    NODES("<a b=' x\ty\nz&#10;&lt;&quot;'>1 &amp;&#x41;&#66;&gt;<![CDATA[<&]]> \n </a>",
        "0:1 |a| [||b= x y z\\000a<\"]\n1:3 ||1 &AB>\n1:4 ||<&\n1:13 || \\000a \n1:15 |a|\n");
    // Letters of two, three and four bytes, and a pair of them as a name.
    NODES("<\xC3\xA9>\xE2\x82\xAC\xF0\x9F\x98\x80</\xC3\xA9>", "0:1 |\\00e9|\n1:3 ||\\20ac\\d83d\\de00\n1:15 |\\00e9|\n");
    NODES("\xEF\xBB\xBF<a/>", "0:1 |a|/\n");
    NODES("\xFF\xFE<\0a\0/\0>\0", "0:1 |a|/\n");
    NODES("\xFE\xFF\0<\0a\0/\0>", "0:1 |a|/\n");
    NODES("<\0a\0/\0>\0", "0:1 |a|/\n");
    NODES("<?xml version='1.0' encoding='windows-1252'?><a>\x80\xE9</a>", "0:17 |xml| [||version=1.0] [||encoding=windows-1252]\n0:1 |a|\n1:3 ||\\20ac\\00e9\n1:15 |a|\n");
    // Two bytes to a character, the second of which may be a bracket, wherever the stream cuts them.
    NODES("<?xml version='1.0' encoding='shift_jis'?><a>\x93\xFA\x96{\x8C\xEA\xB1\x81\x5B</a>", "0:17 |xml| [||version=1.0] [||encoding=shift_jis]\n0:1 |a|\n1:3 ||\\65e5\\672c\\8a9e\\ff71\\30fc\n1:15 |a|\n");
    NODES("<a xml:space='preserve' xml:lang='en'> </a>",
        "0:1 |a| [http://www.w3.org/XML/1998/namespace|xml|space=preserve] [http://www.w3.org/XML/1998/namespace|xml|lang=en]\n1:13 || \n1:15 |a|\n");
    // What is wrong, and where.
    NODES("", "c00cee01 at 1,1\n");
    NODES("<a>", "0:1 |a|\nc00cee01 at 1,4\n");
    NODES("<a></b>", "0:1 |a|\nc00cee3b at 1,6\n");
    NODES("<a/><b/>", "0:1 |a|/\nc00cee3a at 1,5\n");
    NODES("<a/>x", "0:1 |a|/\nc00cee2d at 1,5\n");
    NODES("<a>\n &x;</a>", "0:1 |a|\nc00cee47 at 2,2\n");
    NODES("<a b='1' b='2'/>", "c00cee3c at 1,10\n");
    NODES("<a xmlns:p='u' xmlns:q='u' p:b='1' q:b='2'/>", "c00cee3c at 1,36\n");
    NODES("<p:a/>", "c00cee65 at 1,2\n");
    NODES("<a:b:c/>", "c00cee62 at 1,2\n");
    NODES("<a b=1/>", "c00cee24 at 1,6\n");
    NODES("<a b/>", "c00cee25 at 1,5\n");
    NODES("<a b='<'/>", "c00cee26 at 1,7\n");
    NODES("<a>]]></a>", "0:1 |a|\nc00cee4d at 1,4\n");
    NODES("<a>\x01</a>", "0:1 |a|\nc00cee2b at 1,4\n");
    NODES("<a>&#1;</a>", "0:1 |a|\nc00ce01f at 1,4\n");
    NODES("<a><!-- a -- b --></a>", "0:1 |a|\nc00cee2f at 1,11\n");
    NODES(" <?xml version='1.0'?><a/>", "0:13 || \nc00cee3d at 1,2\n");
    NODES("<?xml version='1.0' encoding='none'?><a/>", "c00cee02 at 1,1\n");
    NODES("<!DOCTYPE a><a/>", "c00cee4f at 1,1\n");
    NODES("<a xmlns:xml='u'/>", "c00cee67 at 1,4\n");
    NODES("<a xmlns:p=''/>", "c00cee66 at 1,4\n");
    parse_dtd = 1;
    NODES("<!DOCTYPE a><a/>", "0:10 |a|\n0:1 |a|/\n");
    NODES("<!DOCTYPE a PUBLIC \"p\" 's' [<!ENTITY e \"<b>&#38;amp;</b>\"><!ENTITY f 'x&e;y'><!ATTLIST a c CDATA 'd&#49;' e (x|y) #IMPLIED>]><a>1&f;2</a>",
        "0:10 |a|<!ENTITY e \"<b>&#38;amp;</b>\"><!ENTITY f 'x&e;y'><!ATTLIST a c CDATA 'd&#49;' e (x|y) #IMPLIED> [||PUBLIC=p] [||SYSTEM=s]\n"
        "0:1 |a| [||c=d1*]\n1:3 ||1x\n1:1 |b|\n2:3 ||&\n2:15 |b|\n1:3 ||y2\n1:15 |a|\n");
    NODES("<!DOCTYPE a [<!ENTITY e '&f;'><!ENTITY f '&e;'>]><a>&e;</a>", "0:10 |a|<!ENTITY e '&f;'><!ENTITY f '&e;'>\n0:1 |a|\nc00cee45 at 1,53\n");
    NODES("<!DOCTYPE a [<!ENTITY e 'v'>]><a b='&e;&e;'/>", "0:10 |a|<!ENTITY e 'v'>\n0:1 |a|/ [||b=vv]\n");
    // Entities of entities: 10 to the 6th of them.
    NODES("<!DOCTYPE a [<!ENTITY b 'lol'><!ENTITY c '&b;&b;&b;&b;&b;&b;&b;&b;&b;&b;'><!ENTITY d '&c;&c;&c;&c;&c;&c;&c;&c;&c;&c;'>"
        "<!ENTITY e '&d;&d;&d;&d;&d;&d;&d;&d;&d;&d;'><!ENTITY f '&e;&e;&e;&e;&e;&e;&e;&e;&e;&e;'><!ENTITY g '&f;&f;&f;&f;&f;&f;&f;&f;&f;&f;'>"
        "<!ENTITY h '&g;&g;&g;&g;&g;&g;&g;&g;&g;&g;'>]><a b='&h;'/>",
        "0:10 |a|<!ENTITY b 'lol'><!ENTITY c '&b;&b;&b;&b;&b;&b;&b;&b;&b;&b;'><!ENTITY d '&c;&c;&c;&c;&c;&c;&c;&c;&c;&c;'>"
        "<!ENTITY e '&d;&d;&d;&d;&d;&d;&d;&d;&d;&d;'><!ENTITY f '&e;&e;&e;&e;&e;&e;&e;&e;&e;&e;'><!ENTITY g '&f;&f;&f;&f;&f;&f;&f;&f;&f;&f;'>"
        "<!ENTITY h '&g;&g;&g;&g;&g;&g;&g;&g;&g;&g;'>\nc00cee82 at 1,303\n");
    NODES("<!DOCTYPE a [<!ATTLIST a b TEXT 'c'>]><a/>", "c00cee31 at 1,28\n");
    NODES("<!DOCTYPE a [<!ENTITY b'c'>]><a/>", "c00cee21 at 1,24\n");
    parse_dtd = 0;
    NODES("<?xml version='1. 0'?><a/>", "c00cee40 at 1,16\n");

    // The properties, and the calls beside Read.
    Reader *r = 0; LONG_PTR v = 7; const WCHAR *w; UINT n; WCHAR part[4]; int kind = 9;
    CHECK(create_reader(&ID_STREAM, (void **)&r, 0) == E_NOINTERFACE && !r);
    CHECK(create_reader(&ID_READER, (void **)&r, 0) == S_OK && r);
    CHECK(r->v->GetProperty(r, 5, &v) == S_OK && v == 4);
    CHECK(r->v->GetProperty(r, 6, &v) == S_OK && v == 256);
    CHECK(r->v->GetProperty(r, 4, &v) == S_OK && v == 0);
    CHECK(r->v->GetProperty(r, 99, &v) == E_NOTIMPL);
    CHECK(r->v->SetProperty(r, 99, 0) == E_NOTIMPL && r->v->SetProperty(r, 1, 1) == E_NOTIMPL);
    CHECK(FAILED(r->v->Read(r, &kind)) && kind == 0);
    CHECK(!r->v->IsEOF(r));
    CHECK(r->v->SetProperty(r, 6, 2) == S_OK);
    Stream deep = stream("<a><b><c/></b></a>", 18, 0, 0);
    r->v->SetInput(r, (IUnknown *)&deep);
    CHECK(r->v->GetProperty(r, 5, &v) == S_OK && v == 0);
    CHECK(walk(r) == (HRESULT)0xC00CEE81);
    CHECK(r->v->GetProperty(r, 5, &v) == S_OK && v == 2);
    CHECK(r->v->Read(r, 0) == (HRESULT)0xC00CEE81);
    r->v->SetInput(r, 0);
    CHECK(deep.count == 1);
    IUnknown *in = 0;
    Stream s = stream("<a b='1' p:c='2' xmlns:p='u'>abcd\xF0\x9F\x98\x80" "e</a>", 42, 0, 0);
    CHECK(input_name(&s, 0, L"UTF-8", FALSE, L"http://base/x", &in) == S_OK && in);
    CHECK(input_name(&s, 0, L"no such", FALSE, 0, &(IUnknown *){0}) == (HRESULT)0xC00CEE02);
    CHECK(r->v->SetInput(r, in) == S_OK);
    in->lpVtbl->Release(in);
    CHECK(r->v->Read(r, &kind) == S_OK && kind == 1);
    CHECK(r->v->Base(r, &w, &n) == S_OK && n == 13 && !lstrcmpW(w, L"http://base/x"));
    CHECK(r->v->ByName(r, L"c", L"u") == S_OK && r->v->Value(r, &w, 0) == S_OK && w[0] == '2');
    CHECK(r->v->GetNodeType(r, &kind) == S_OK && kind == 2 && r->v->Depth(r, &n) == S_OK && n == 1);
    CHECK(r->v->ByName(r, L"c", 0) == S_FALSE && r->v->Local(r, &w, 0) == S_OK && w[0] == 'c');
    CHECK(r->v->ToElement(r) == S_OK && r->v->GetNodeType(r, &kind) == S_OK && kind == 1);
    CHECK(r->v->Read(r, &kind) == S_OK && kind == 3);
    CHECK(r->v->First(r) == S_FALSE);
    CHECK(r->v->Line(r, &n) == S_OK && n == 1 && r->v->Column(r, &n) == S_OK && n == 30);
    CHECK(r->v->Chunk(r, part, 3, &n) == S_OK && n == 3 && part[2] == 'c');
    // The pair stays whole, and GetValue gives what is left.
    CHECK(r->v->Chunk(r, part, 2, &n) == S_OK && n == 1 && part[0] == 'd');
    CHECK(r->v->Value(r, &w, &n) == S_OK && n == 3 && w[0] == 0xD83D && w[2] == 'e');
    CHECK(r->v->Chunk(r, part, 4, &n) == S_OK && n == 3);
    CHECK(r->v->Chunk(r, part, 4, &n) == S_FALSE && n == 0);
    CHECK(r->v->Read(r, &kind) == S_OK && kind == 15 && r->v->Read(r, &kind) == S_FALSE && kind == 0 && r->v->IsEOF(r));
    r->v->Release(r);
    CHECK(s.count == 1);
}

static Writer *writer(Stream *s) { Writer *w = 0; *s = stream("", 0, 0, 0); create_writer(&ID_WRITER, (void **)&w, 0); w->v->SetProperty(w, 2, 0); w->v->SetOutput(w, (IUnknown *)s); return w; }
static void wrote(int line, Writer *w, Stream *s, const char *wanted) {
    HRESULT e = w->v->Flush(w);
    if (e) { failed++; printf("  %d: Flush gives %08lx\n", line, e); }
    same(line, "", wanted, s->out ? s->out : "");
    if (w->v->Release(w)) { failed++; printf("  %d: the writer stays\n", line); }
    if (s->count != 1) { failed++; printf("  %d: the stream has %ld references\n", line, s->count); }
}
#define WROTE(wanted) wrote(__LINE__, w, &s, wanted)

static void writing(void) {
    Stream s; Writer *w = writer(&s); LONG_PTR v;
    CHECK(w->v->GetProperty(w, 4, &v) == S_OK && v == 2 && w->v->GetProperty(w, 9, &v) == E_NOTIMPL);
    CHECK(w->v->StartDocument(w, 1) == S_OK && w->v->StartDocument(w, 0) == (HRESULT)0xC00CEF0B);
    CHECK(w->v->String(w, L"x") == (HRESULT)0xC00CEF0B);
    CHECK(w->v->DocType(w, L"a", L"p", L"s", L"") == S_OK && w->v->Comment(w, L"a--b-") == S_OK);
    CHECK(w->v->Start(w, 0, L"a", 0) == S_OK && w->v->Attribute(w, 0, L"b", 0, L"<\"&\n>") == S_OK);
    CHECK(w->v->Attribute(w, 0, L"b", 0, L"") == (HRESULT)0xC00CEF04);
    CHECK(w->v->Attribute(w, L"p", L"b", 0, L"") == (HRESULT)0xC00CEF03);
    CHECK(w->v->Attribute(w, 0, L"1", 0, L"") == (HRESULT)0xC00CEE2C && w->v->Attribute(w, 0, 0, 0, L"") == E_INVALIDARG);
    CHECK(w->v->String(w, L"1<2>&\"") == S_OK && w->v->String(w, 0) == S_OK);
    CHECK(w->v->Attribute(w, 0, L"c", 0, L"") == (HRESULT)0xC00CEF0B);
    CHECK(w->v->CData(w, L"x]]>y") == S_OK && w->v->CData(w, 0) == S_OK);
    CHECK(w->v->Char(w, 0xE9) == S_OK && w->v->Char(w, 0xD800) == (HRESULT)0xC00CEF0C);
    CHECK(w->v->Pair(w, 0xDE00, 0xD83D) == S_OK && w->v->Pair(w, 0xD83D, 0xDE00) == (HRESULT)0xC00CEF0C);
    CHECK(w->v->Chars(w, L"\xD83D\xDE00z", 2) == S_OK && w->v->Chars(w, L"\xD83D", 1) == (HRESULT)0xC00CEF0C);
    CHECK(w->v->Entity(w, L"e") == S_OK && w->v->Instruction(w, L"q", L"a?>b") == S_OK);
    CHECK(w->v->Whitespace(w, L" \n") == S_OK && w->v->Whitespace(w, L"x") == (HRESULT)0xC00CEF01);
    CHECK(w->v->Name(w, L"n:m") == S_OK && FAILED(w->v->Name(w, L":m")) && w->v->Token(w, L"1") == S_OK);
    CHECK(w->v->Raw(w, L"<r/>") == S_OK && w->v->RawChars(w, L"&&&", 2) == S_OK);
    CHECK(w->v->Element(w, 0, L"e", 0, 0) == S_OK && w->v->Element(w, 0, L"e", 0, L"") == S_OK && w->v->Element(w, 0, L"e", 0, L"v") == S_OK);
    CHECK(w->v->Start(w, 0, L"f", 0) == S_OK && w->v->FullEnd(w) == S_OK && w->v->Start(w, 0, L"g", 0) == S_OK);
    CHECK(w->v->EndDocument(w) == S_OK && w->v->Comment(w, 0) == (HRESULT)0xC00CEF0B);
    WROTE("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><!DOCTYPE a PUBLIC \"p\" \"s\" []><!--a- -b- -->"
        "<a b=\"&lt;&quot;&amp;&#xA;&gt;\">1&lt;2&gt;&amp;\"<![CDATA[x]]]]><![CDATA[>y]]><![CDATA[]]>&#xE9;&#x1F600;\xF0\x9F\x98\x80&e;<?q a? >b?> \n"
        "n:m1<r/>&&<e /><e></e><e>v</e><f></f><g /></a>");

    // Namespaces: declared at the end of the tag, unless the program does it.
    w = writer(&s);
    CHECK(w->v->Start(w, 0, L"a", L"u") == S_OK && w->v->Attribute(w, L"p", L"x", L"v", L"1") == S_OK);
    CHECK(w->v->Attribute(w, 0, L"y", L"v", L"2") == S_OK && w->v->Attribute(w, 0, L"z", L"w", L"3") == S_OK);
    CHECK(w->v->Attribute(w, 0, L"x", L"v", L"1") == (HRESULT)0xC00CEF04);
    CHECK(w->v->Start(w, L"p", L"b", L"v") == S_OK && w->v->Qualified(w, L"q", L"v") == S_OK && w->v->Qualified(w, L"q", L"none") == (HRESULT)0xC00CEF09);
    CHECK(w->v->EndElement(w) == S_OK && w->v->Element(w, 0, L"c", L"u", 0) == S_OK && w->v->Element(w, 0, L"d", 0, 0) == S_OK);
    CHECK(w->v->Start(w, L"s", L"e", L"t") == S_OK && w->v->Attribute(w, L"xmlns", L"s", 0, L"t") == S_OK);
    CHECK(w->v->Attribute(w, L"xmlns", L"s", 0, L"t") == (HRESULT)0xC00CEF02 && w->v->Attribute(w, L"xmlns", 0, 0, L"n") == S_OK);
    CHECK(w->v->Start(w, 0, L"f", L"n") == S_OK && w->v->Start(w, L"xmlns", L"f", L"n") == (HRESULT)0xC00CEF05);
    CHECK(w->v->Attribute(w, L"xml", L"space", 0, L"x") == (HRESULT)0xC00CEF0A && w->v->Attribute(w, L"xml", L"lang", 0, L"en") == S_OK);
    CHECK(w->v->Start(w, L"p", L"g", 0) == (HRESULT)0xC00CEF03);
    CHECK(w->v->EndDocument(w) == S_OK);
    WROTE("<a p:x=\"1\" p:y=\"2\" p1:z=\"3\" xmlns=\"u\" xmlns:p=\"v\" xmlns:p1=\"w\"><p:b>p:q</p:b><c /><d xmlns=\"\" />"
        "<s:e xmlns:s=\"t\" xmlns=\"n\"><f xml:lang=\"en\" /></s:e></a>");

    w = writer(&s);
    CHECK(w->v->SetProperty(w, 1, 1) == S_OK && w->v->SetProperty(w, 5, 1) == S_OK);
    w->v->StartDocument(w, 0); w->v->Start(w, 0, L"a", 0); w->v->Element(w, 0, L"b", 0, L"1"); w->v->Start(w, 0, L"c", 0); w->v->Element(w, 0, L"d", 0, 0);
    w->v->EndElement(w); w->v->Start(w, 0, L"e", 0); w->v->String(w, L"t"); w->v->Element(w, 0, L"f", 0, 0);
    CHECK(w->v->EndDocument(w) == S_OK);
    WROTE("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<a>\r\n  <b>1</b>\r\n  <c>\r\n    <d/>\r\n  </c>\r\n  <e>t<f/></e>\r\n</a>");

    // Other encodings: a mark, and numbers for what they lack.
    IUnknown *out = 0;
    w = writer(&s);
    CHECK(output_name(&s, 0, L"utf-16", &out) == S_OK);
    w->v->SetProperty(w, 2, 1); w->v->SetProperty(w, 3, 1); w->v->SetOutput(w, out); out->lpVtbl->Release(out);
    CHECK(w->v->StartDocument(w, 0) == S_OK && w->v->Element(w, 0, L"\xE9", 0, 0) == S_OK && w->v->Flush(w) == S_OK);
    CHECK(s.wrote == 12 && !memcmp(s.out, L"\xFEFF<\xE9 />", 12));
    w->v->Release(w);
    w = writer(&s);
    CHECK(output_page(&s, 0, 1252, &out) == S_OK && output_page(&s, 0, 4, &(IUnknown *){0}) == (HRESULT)0xC00CEE02);
    w->v->SetProperty(w, 2, 1); w->v->SetOutput(w, out); out->lpVtbl->Release(out);
    CHECK(w->v->StartDocument(w, 2) == S_OK && w->v->Element(w, 0, L"a", 0, L"\x20AC\x3A9\xD83D\xDE00") == S_OK);
    WROTE("<?xml version=\"1.0\" encoding=\"windows-1252\" standalone=\"no\"?><a>\x80&#x3A9;&#x1F600;</a>");
    w = writer(&s);
    CHECK(output_name(&s, 0, L"shift_jis", &out) == S_OK);
    w->v->SetProperty(w, 2, 1); w->v->SetOutput(w, out); out->lpVtbl->Release(out);
    CHECK(w->v->StartDocument(w, 0) == S_OK && w->v->Element(w, 0, L"a", 0, L"\x65E5\x8868\xFF71\xAC00") == S_OK);
    WROTE("<?xml version=\"1.0\" encoding=\"shift_jis\"?><a>\x93\xFA\x95\\\xB1&#xAC00;</a>");
    w = writer(&s); w->v->SetProperty(w, 2, 1); w->v->Element(w, 0, L"a", 0, 0); WROTE("\xEF\xBB\xBF<a />");

    // From a reader to a writer.
    static const char text[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><!--c--><a xmlns=\"u\" xmlns:p=\"v\"><p:b x=\"1\" p:y=\"&lt;\" /><c>t&amp;<![CDATA[d]]> <?q r?></c><e></e></a>";
    Reader *r = 0; Stream from = stream(text, sizeof text - 1, 5, 0); int kind;
    create_reader(&ID_READER, (void **)&r, 0); r->v->SetInput(r, (IUnknown *)&from);
    w = writer(&s);
    CHECK(w->v->Node(w, r, FALSE) == S_FALSE);
    WROTE(text);
    from.at = 0; r->v->SetInput(r, (IUnknown *)&from);
    for (int i = 0; i < 4; i++) r->v->Read(r, &kind);
    w = writer(&s);
    CHECK(w->v->Start(w, 0, L"n", 0) == S_OK && w->v->Attributes(w, r, FALSE) == S_OK && w->v->Shallow(w, r, FALSE) == S_OK && w->v->EndElement(w) == S_OK);
    CHECK(w->v->Node(w, r, FALSE) == S_OK && r->v->GetNodeType(r, &kind) == S_OK && kind == 1);
    CHECK(w->v->Node(w, r, FALSE) == S_OK && w->v->EndDocument(w) == S_OK);
    WROTE("<n x=\"1\" p:y=\"&lt;\" xmlns:p=\"v\"><p:b x=\"1\" p:y=\"&lt;\" /><p:b x=\"1\" p:y=\"&lt;\" /><c xmlns=\"u\">t&amp;<![CDATA[d]]> <?q r?></c></n>");
    r->v->Release(r);

    Fast *f = 0; s = stream("", 0, 0, 0);
    CHECK(create_writer(&ID_FAST, (void **)&f, 0) == S_OK);
    f->v->SetProperty(f, 2, 0); f->v->SetOutput(f, (IUnknown *)&s);
    CHECK(f->v->StartDocument(f, 0) == S_OK && f->v->Start(f, L"p:ab", 3) == S_OK && f->v->Attribute(f, L"xx", 1, L"<yy", 2) == S_OK);
    CHECK(f->v->String(f, L"&") == S_OK && f->v->Element(f, L"cd", 1, L"1") == S_OK && f->v->Start(f, L"e", 1) == S_OK && f->v->EndElement(f, L"e", 1) == S_OK);
    CHECK(f->v->FullEnd(f, L"p:ab", 3) == S_OK && f->v->EndDocument(f) == S_OK && f->v->Flush(f) == S_OK);
    same(__LINE__, "", "<?xml version=\"1.0\" encoding=\"UTF-8\"?><p:a x=\"&lt;y\">&amp;<c>1</c><e /></p:a>", s.out);
    CHECK(f->v->Release(f) == 0 && s.count == 1);
}
int main(int argc, char **argv) {
    HMODULE m = LoadLibraryA("xmllite.dll");
    create_reader = (void *)GetProcAddress(m, "CreateXmlReader"); create_writer = (void *)GetProcAddress(m, "CreateXmlWriter");
    input_page = (void *)GetProcAddress(m, "CreateXmlReaderInputWithEncodingCodePage"); input_name = (void *)GetProcAddress(m, "CreateXmlReaderInputWithEncodingName");
    output_page = (void *)GetProcAddress(m, "CreateXmlWriterOutputWithEncodingCodePage"); output_name = (void *)GetProcAddress(m, "CreateXmlWriterOutputWithEncodingName");
    if (!create_reader || !create_writer || !input_page || !input_name || !output_page || !output_name) { puts("no xmllite.dll"); return 1; }
    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            FILE *f = fopen(argv[i], "rb"); if (!f) { printf("no %s\n", argv[i]); return 1; }
            fseek(f, 0, 2); long n = ftell(f); rewind(f); char *b = malloc(n + 1); n = fread(b, 1, n, f); fclose(f);
            Reader *r = 0; Stream s = stream(b, n, 0, 0);
            create_reader(&ID_READER, (void **)&r, 0); r->v->SetProperty(r, 4, 1); r->v->SetInput(r, (IUnknown *)&s);
            walk(r); printf("# %s\n", argv[i]); fwrite(all, 1, used, stdout);
            r->v->Release(r); free(b);
        }
        return 0;
    }
    reading();
    writing();
    printf("xml: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
