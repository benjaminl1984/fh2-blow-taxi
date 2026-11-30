/* Blow Taxi 3.0: the high's screen effect. An own see-through, click-through window over the game's picture, like the
   phone's (src/phone_window.c), filled with the colours of bt_trip_draw: a breathing kaleidoscope for psychedelics,
   a tunnel for dissociatives, warm or cold edges for the others. It draws over the game; it does not change the
   game's own shaders (the platform has no way into them), so it works in borderless and windowed mode, like the phone.
   Drawn small (480 x 270) and stretched: the colours are soft anyway, and it costs little. */
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "core/blow.h"
#include "trip_window.h"

#define TW 480
#define TH 270

static SRWLOCK lock = SRWLOCK_INIT;
static float want_level;
static int want_class = -1;
static HWND window;
static TripLogFn tlog;

static BOOL CALLBACK find_cb(HWND w, LPARAM user) {
    HWND *best = (HWND *)user;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    if (pid != GetCurrentProcessId() || w == window || !IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(w, GWL_EXSTYLE);
    if (ex & (WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT)) return TRUE;
    RECT r, b;
    if (!GetClientRect(w, &r)) return TRUE;
    if (*best && GetClientRect(*best, &b) && (b.right * b.bottom) >= (r.right * r.bottom)) return TRUE;
    if (r.right * r.bottom > 640 * 360) *best = w;
    return TRUE;
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) { return DefWindowProcW(w, m, a, b); }

static DWORD WINAPI thread(void *unused) {
    (void)unused;
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = inst;
    wc.lpszClassName = L"BlowTaxiTrip";
    RegisterClassExW(&wc);
    window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, wc.lpszClassName, L"Blow Taxi trip",
                             WS_POPUP, 0, 0, 1, 1, NULL, NULL, inst, NULL);
    if (!window) {
        if (tlog) tlog("trip window NOT made (error %lu)", GetLastError());
        return 0;
    }
    HDC small_dc = CreateCompatibleDC(NULL), big_dc = CreateCompatibleDC(NULL);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = TW, bi.bmiHeader.biHeight = -TH;
    bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32, bi.bmiHeader.biCompression = BI_RGB;
    void *sp = NULL;
    HBITMAP small_bmp = CreateDIBSection(small_dc, &bi, DIB_RGB_COLORS, &sp, NULL, 0);
    SelectObject(small_dc, small_bmp);
    HBITMAP big_bmp = NULL;
    HGDIOBJ big_old = NULL;
    int bw = 0, bh = 0, shown = 0;
    HWND game = NULL;
    ULONGLONG next_find = 0;
    for (;;) {
        MSG msg;
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(66);
        AcquireSRWLockShared(&lock);
        float level = want_level;
        int cls = want_class;
        ReleaseSRWLockShared(&lock);
        ULONGLONG now = GetTickCount64();
        if ((!game || !IsWindow(game)) && now >= next_find) {
            game = NULL;
            EnumWindows(find_cb, (LPARAM)&game);
            next_find = now + 2000;
        }
        RECT client;
        POINT origin = {0, 0};
        int front = game && GetForegroundWindow() == game && !IsIconic(game) && GetClientRect(game, &client) && ClientToScreen(game, &origin) && client.bottom > 100;
        if (!front || level <= 0.001f || cls < 0) {
            if (shown) ShowWindow(window, SW_HIDE), shown = 0;
            continue;
        }
        int w = client.right, h = client.bottom;
        if (w != bw || h != bh || !big_bmp) {
            if (big_bmp) SelectObject(big_dc, big_old), DeleteObject(big_bmp);
            BITMAPINFO b2 = bi;
            b2.bmiHeader.biWidth = w, b2.bmiHeader.biHeight = -h;
            void *bp = NULL;
            big_bmp = CreateDIBSection(big_dc, &b2, DIB_RGB_COLORS, &bp, NULL, 0);
            if (!big_bmp) continue;
            big_old = SelectObject(big_dc, big_bmp);
            bw = w, bh = h;
        }
        bt_trip_draw(level, cls, (uint32_t *)sp, TW, TH, (double)now / 1000.0);
        GdiFlush();
        SetStretchBltMode(big_dc, COLORONCOLOR); /* keeps the alpha bytes */
        StretchBlt(big_dc, 0, 0, w, h, small_dc, 0, 0, TW, TH, SRCCOPY);
        GdiFlush();
        POINT src = {0, 0};
        SIZE size = {w, h};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(window, NULL, &origin, &size, big_dc, &src, 0, &blend, ULW_ALPHA);
        if (!shown) ShowWindow(window, SW_SHOWNOACTIVATE), shown = 1;
    }
}

void trip_window_start(TripLogFn log) {
    tlog = log;
    HANDLE t = CreateThread(NULL, 0, thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}

void trip_window_set(float level, int cls) {
    AcquireSRWLockExclusive(&lock);
    want_level = level, want_class = cls;
    ReleaseSRWLockExclusive(&lock);
}
