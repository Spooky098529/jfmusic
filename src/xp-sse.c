/* XP SSE build only (make xp-sse): replaces the CRT's __security_init_cookie, which uses an SSE2
 * instruction without checking for it. The CRT's other SSE2 code is only used
 * when the CPU has SSE2, so with this the exe runs on plain SSE (Pentium III,
 * Athlon XP). */
#include <windows.h>
#include <stdint.h>

extern uintptr_t __security_cookie, __security_cookie_complement;

void __cdecl __security_init_cookie(void)
{
    FILETIME t;
    LARGE_INTEGER q;
    GetSystemTimeAsFileTime(&t);
    QueryPerformanceCounter(&q);
    uintptr_t c = t.dwLowDateTime ^ t.dwHighDateTime ^ q.LowPart ^ (uintptr_t)q.HighPart ^
                  GetCurrentProcessId() ^ GetCurrentThreadId() ^ (uintptr_t)&t;
    if (!c || c == 0xBB40E64E) c = 0xBB40E64F;      /* that value means "not initialized" */
    __security_cookie = c;
    __security_cookie_complement = ~c;
}
