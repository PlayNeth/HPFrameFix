#include "common.h"
#include "fov.h"
#include "game.h"
#include "config.h"
#include "log.h"
#include "helpers.h"

// ---------------------------------------------------------------------------
// Camera FOV. ViewSetup (0x4DBDE0, eax = the view: +0 = 1 for the mirror,
// +4 = its number) asks GetFov (0x4DBCC0: 90 degrees, 75 in one mode) three
// times, once per kind of view (0x4DBDFF the mirror, 0x4DBE24 split screen,
// 0x4DBE41 one player), with the view in ecx. Those calls come here and an
// offset in degrees is added for the race cameras: fovOffset for all, and one
// more by the camera's type (a camera's first field, set up at 0x422E00):
//      1 in the car, 2 bumper, 3 and 5 high, 4 low, 6 roof, 7 heli
// A camera the game puts on by itself (a crash, the finish) is in the
// override slots (0x5E10B8); the player's own stays in 0x5E10B0, and its
// offset is used for those too, so the picture doesn't jump.
//
// The game halves the angle as a whole number (ProjectionSetup, 0x4DBCE0), so
// only every second degree makes a difference. The view the rain and snow are
// drawn with is 120 degrees (0x4DBDA0), which the widescreen code knows by its
// half of 60: a race view is kept off that value.
//
// F8 / F7 / F6 (fovKeyUp / fovKeyDown / fovKeyReset) change the offset of the
// camera in use during a race; the result is saved to the ini by the writer
// thread.
// ---------------------------------------------------------------------------
static int* FovSlot(int type) {
    switch (type) {
        case 1: return &g_cfg.fovOffsetInCar;
        case 2: return &g_cfg.fovOffsetBumper;
        case 3: case 5: return &g_cfg.fovOffsetHigh;
        case 4: return &g_cfg.fovOffsetLow;
        case 6: return &g_cfg.fovOffsetRoof;
        case 7: return &g_cfg.fovOffsetHeli;
    }
    return nullptr;
}
static const char* FovName(int type) {
    switch (type) {
        case 1: return "in-car"; case 2: return "bumper"; case 3: case 5: return "high";
        case 4: return "low"; case 6: return "roof"; case 7: return "heli";
    }
    return "other";
}
static volatile LONG g_fovType = -1;          // the camera whose offset the keys change
static unsigned g_fovSeen = 0;
static volatile LONG g_iniDirty = 0;

static bool Ours(DWORD p, size_t n) { return p && !IsBadReadPtr((void*)p, n); }
static int CamType(DWORD cam) { return Ours(cam, 4) ? Rd<int>(cam) : -1; }

static bool GameHasFocus() {
    HWND w = GetForegroundWindow(); DWORD pid = 0;
    if (w) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}
static void FovHotkeys() {
    if (!g_cfg.fovHotkeys) return;
    static bool prev[3] = {};
    const int keys[3] = { g_cfg.fovKeyUp, g_cfg.fovKeyDown, g_cfg.fovKeyReset };
    bool focus = GameHasFocus();
    int step = g_cfg.fovStep > 0 ? g_cfg.fovStep : 2;
    for (int k = 0; k < 3; k++) {
        bool down = focus && keys[k] > 0 && keys[k] < 256 && (GetAsyncKeyState(keys[k]) & 0x8000);
        if (down && !prev[k]) {
            int type = (int)g_fovType;
            int* slot = FovSlot(type);
            if (!slot) slot = &g_cfg.fovOffset;
            if (k == 0) *slot += step; else if (k == 1) *slot -= step; else *slot = 0;
            if (*slot > 60) *slot = 60;
            if (*slot < -50) *slot = -50;
            g_iniDirty = 1;                       // saved by the writer thread
            if (g_qEvent) SetEvent(g_qEvent);
            LogfAsync("FOV hotkey: %s offset now %+d\n", FovSlot(type) ? FovName(type) : "global", *slot);
        }
        prev[k] = down;
    }
}

extern "C" int __cdecl FovAdjust(int fov, DWORD view) {
    if (!Ours(view, 8) || Rd<int>(view) == 1) return fov;             // the mirror
    int v = Rd<int>(0x6FD3B0) == 1 ? (Rd<int>(view + 4) & 1) : 0;     // (split screen: the view's number, as ViewSetup has it)
    if (v == 0) FovHotkeys();                                         // once a frame, in a race
    DWORD over = Rd<DWORD>(hp::pCamOverride + v * 4);
    int type = CamType(over ? over : Rd<DWORD>(hp::pCamActive + v * 4));
    int offType = type;
    if (!FovSlot(type)) {
        int own = CamType(Rd<DWORD>(hp::pCamActive + v * 4));
        if (FovSlot(own)) offType = own;
    }
    int add = g_cfg.fovOffset;
    if (int* p = FovSlot(offType)) add += *p;
    if (type >= 0 && type < 32 && !(g_fovSeen & (1u << type))) {
        g_fovSeen |= 1u << type;
        if (offType != type)
            LogfAsync("camera type %d (%s): game FOV %d, offset %+d (from the selected %s camera)\n",
                      type, FovName(type), fov, add, FovName(offType));
        else
            LogfAsync("camera type %d (%s): game FOV %d, offset %+d\n", type, FovName(type), fov, add);
    }
    if (v == 0) g_fovType = offType;
    if (!add) return fov;
    int f = fov + add;
    if (f < 20) f = 20;
    if (f > 150) f = 150;
    if (f / 2 == 60) f = add > 0 ? 122 : 118;     // not the rain and snow view's 120
    return f;
}

// The file's line for a key replaced (or added at the end). Left alone if the
// file doesn't fit the buffer.
static void ReplaceIniLine(const char* path, const char* key, int value) {
    FILE* f = fopen(path, "r");
    if (!f) return;
    static char buf[65536];
    size_t n = 0; char line[512]; bool done = false, full = false; size_t kl = strlen(key);
    while (fgets(line, sizeof(line), f)) {
        char out[512];
        const char* p = line; while (*p == ' ' || *p == '\t') p++;
        if (!done && !_strnicmp(p, key, kl) && (p[kl] == '=' || p[kl] == ' ' || p[kl] == '\t')) {
            snprintf(out, sizeof(out), "%s=%d\n", key, value); done = true;
        } else snprintf(out, sizeof(out), "%s", line);
        size_t l = strlen(out);
        if (n + l < sizeof(buf)) { memcpy(buf + n, out, l); n += l; } else full = true;
    }
    fclose(f);
    if (!done) {
        char out[128]; snprintf(out, sizeof(out), "%s=%d\n", key, value);
        size_t l = strlen(out);
        if (n + l < sizeof(buf)) { memcpy(buf + n, out, l); n += l; } else full = true;
    }
    if (full) { Logf("ini: too big to update %s (left unchanged)\n", key); return; }
    f = fopen(path, "w");
    if (f) { fwrite(buf, 1, n, f); fclose(f); }
}
void FovSave() {
    if (!g_iniDirty) return;
    Sleep(500);                                   // let a burst of key presses settle
    g_iniDirty = 0;
    char path[MAX_PATH];
    snprintf(path, sizeof(path), "%sHPFrameFix.ini", g_asiDir);
    ReplaceIniLine(path, "fovOffset", g_cfg.fovOffset);
    ReplaceIniLine(path, "fovOffsetInCar", g_cfg.fovOffsetInCar);
    ReplaceIniLine(path, "fovOffsetBumper", g_cfg.fovOffsetBumper);
    ReplaceIniLine(path, "fovOffsetHigh", g_cfg.fovOffsetHigh);
    ReplaceIniLine(path, "fovOffsetLow", g_cfg.fovOffsetLow);
    ReplaceIniLine(path, "fovOffsetRoof", g_cfg.fovOffsetRoof);
    ReplaceIniLine(path, "fovOffsetHeli", g_cfg.fovOffsetHeli);
}

extern "C" { DWORD g_fnGetFov = 0x4DBCC0; void FovStub(); }
asm(".text\n"
    // the calls of GetFov in ViewSetup (the view in ecx)
    ".globl _FovStub\n"
    "_FovStub:\n"
    "    call *_g_fnGetFov\n"
    "    pushfl\n"
    "    pushl %ecx\n"
    "    pushl %edx\n"
    "    pushl %ecx\n"
    "    pushl %eax\n"
    "    call _FovAdjust\n"
    "    addl $8, %esp\n"
    "    popl %edx\n"
    "    popl %ecx\n"
    "    popfl\n"
    "    ret\n");

void InstallFov() {
    if (!g_knownExe) return;
    static const DWORD kAt[3] = { 0x4DBDFF, 0x4DBE24, 0x4DBE41 };
    bool ok = true;
    for (DWORD at : kAt) ok = ok && Rd<BYTE>(at) == 0xE8 && at + 5 + Rd<DWORD>(at + 1) == 0x4DBCC0;
    if (ok) for (DWORD at : kAt) ok = ok && PatchRel32(at, 0xE8, (void*)&FovStub);
    Logf("camera FOV: %s (all %+d, in-car %+d, bumper %+d, high %+d, low %+d, roof %+d, heli %+d, hotkeys %s)\n",
         ok ? "hooked" : "NOT hooked (the game's code isn't as expected)", g_cfg.fovOffset, g_cfg.fovOffsetInCar,
         g_cfg.fovOffsetBumper, g_cfg.fovOffsetHigh, g_cfg.fovOffsetLow, g_cfg.fovOffsetRoof, g_cfg.fovOffsetHeli,
         g_cfg.fovHotkeys ? "on" : "off");
}
