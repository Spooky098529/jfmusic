/* Settings, kept in %APPDATA%\jfmusic\jfmusic.dat. The file is encrypted with
 * DPAPI, so only the Windows account that wrote it can read the login token.
 * Decrypted it is "Key=value" lines in UTF-8. UI thread only. */
#include "jf.h"
#include <wincrypt.h>

static struct { const char *sec, *key; char val[512]; } g_set[] = {   /* sec: in the old ini */
    { "Server", "Url", "" }, { "Server", "Token", "" }, { "Server", "UserId", "" },
    { "Server", "UserName", "" }, { "Server", "DeviceId", "" },
    { "Window", "X", "" }, { "Window", "Y", "" }, { "Window", "W", "" }, { "Window", "H", "" },
    { "Window", "Max", "" }, { "Window", "MinimizeToTray", "" }, { "Player", "Volume", "" },
};
#define NSET (sizeof g_set / sizeof *g_set)

static WCHAR g_dat[MAX_PATH + 32];

static char *slot(const char *key)
{
    for (size_t i = 0; i < NSET; i++) if (!strcmp(g_set[i].key, key)) return g_set[i].val;
    return NULL;
}

const char *set_get(const char *key)
{
    const char *v = slot(key);
    return v ? v : "";
}

int set_geti(const char *key, int def)
{
    const char *v = set_get(key);
    return *v ? atoi(v) : def;
}

void set_put(const char *key, const char *val)
{
    char *v = slot(key);
    if (!v) return;
    SecureZeroMemory(v, sizeof g_set[0].val);
    snprintf(v, sizeof g_set[0].val, "%s", val);
    v[strcspn(v, "\r\n")] = 0;
}

void set_puti(const char *key, int val)
{
    char b[32];
    snprintf(b, sizeof b, "%d", val);
    set_put(key, b);
}

int set_save(void)
{
    static char text[NSET * 560];
    size_t n = 0;
    if (!g_dat[0]) return 0;
    for (size_t i = 0; i < NSET; i++)
        n += (size_t)snprintf(text + n, sizeof text - n, "%s=%s\n", g_set[i].key, g_set[i].val);
    DATA_BLOB in = { (DWORD)n, (BYTE *)text }, out = { 0, NULL };
    BOOL ok = CryptProtectData(&in, L"jfmusic", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out);
    SecureZeroMemory(text, sizeof text);
    if (!ok) return 0;

    /* Write a new file and swap it in, so a crash can't leave half a file. */
    WCHAR tmp[MAX_PATH + 40];
    _snwprintf(tmp, MAX_PATH + 40, L"%ls.new", g_dat);
    tmp[MAX_PATH + 39] = 0;
    HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        DWORD w = 0;
        ok = WriteFile(h, out.pbData, out.cbData, &w, NULL) && w == out.cbData && FlushFileBuffers(h);
        CloseHandle(h);
        ok = ok && MoveFileExW(tmp, g_dat, MOVEFILE_REPLACE_EXISTING);
        if (!ok) DeleteFileW(tmp);
    }
    LocalFree(out.pbData);
    return ok;
}

static int load_dat(void)
{
    static BYTE buf[NSET * 560 + 4096];
    HANDLE h = CreateFileW(g_dat, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD n = 0;
    BOOL ok = ReadFile(h, buf, sizeof buf, &n, NULL);
    CloseHandle(h);
    DATA_BLOB in = { n, buf }, out = { 0, NULL };
    if (!ok || !CryptUnprotectData(&in, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &out))
        return 0;       /* damaged, or another account's: start fresh */
    char *p = (char *)out.pbData, *end = p + out.cbData;
    while (p < end) {
        char *nl = memchr(p, '\n', (size_t)(end - p));
        if (!nl) break;
        *nl = 0;
        char *eq = strchr(p, '=');
        if (eq) { *eq = 0; set_put(p, eq + 1); }
        p = nl + 1;
    }
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return 1;
}

/* Earlier versions kept everything in a plain-text jfmusic.ini. Take it over
   and delete it. Returns 0 if one was imported but is still on disk. */
static int import_ini(const WCHAR *ini)
{
    if (GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) return 1;
    for (size_t i = 0; i < NSET; i++) {
        WCHAR sec[32], key[32], w[512];
        MultiByteToWideChar(CP_UTF8, 0, g_set[i].sec, -1, sec, 32);
        MultiByteToWideChar(CP_UTF8, 0, g_set[i].key, -1, key, 32);
        GetPrivateProfileStringW(sec, key, L"", w, 512, ini);
        char *u = w2u(w);
        if (u && *u) set_put(g_set[i].key, u);
        if (u) { SecureZeroMemory(u, strlen(u)); free(u); }
        SecureZeroMemory(w, sizeof w);
    }
    return set_save() && DeleteFileW(ini);
}

int set_load(void)
{
    WCHAR app[MAX_PATH], ini[MAX_PATH + 32];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", app, MAX_PATH);
    if (!n || n >= MAX_PATH) return 1;      /* nowhere to save: settings last until exit */
    _snwprintf(g_dat, MAX_PATH + 32, L"%ls\\jfmusic", app);
    CreateDirectoryW(g_dat, NULL);
    wcscpy(ini, g_dat);
    wcscat(g_dat, L"\\jfmusic.dat");
    wcscat(ini, L"\\jfmusic.ini");
    if (load_dat()) return 1;

    /* The ini next to the exe was the one used if both exist, so it goes last. */
    int ok = import_ini(ini);
    n = GetModuleFileNameW(NULL, ini, MAX_PATH);
    WCHAR *slash = n && n < MAX_PATH ? wcsrchr(ini, L'\\') : NULL;
    if (!slash) return ok;
    wcscpy(slash + 1, L"jfmusic.ini");
    return import_ini(ini) && ok;
}
