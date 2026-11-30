#include "common.h"
#include "timing.h"
#include "game.h"
#include "config.h"
#include "log.h"
#include "helpers.h"

// ---------------------------------------------------------------------------
// Time
// ---------------------------------------------------------------------------
LARGE_INTEGER g_qpf;

void WaitUntilOn(HANDLE timer, LONGLONG deadline) {
    for (;;) {
        LONGLONG now = Qpc(), rem = deadline - now;
        if (rem <= 0) return;
        double ms = QpcMs(rem);
        if (ms > 2.0 && timer) {
            LARGE_INTEGER due;
            due.QuadPart = -(LONGLONG)((ms - 1.5) * 10000.0);
            if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
                WaitForSingleObject(timer, INFINITE); continue;
            }
        }
        if (ms > 1.0) Sleep(0); else YieldProcessor();
    }
}

HANDLE CreateHiResTimer() {
    HANDLE t = CreateWaitableTimerExA(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                      TIMER_ALL_ACCESS);
    if (!t) t = CreateWaitableTimerA(nullptr, FALSE, nullptr);
    return t;
}

// ---------------------------------------------------------------------------
// Precise 128 Hz scheduler (replaces the game's timeSetEvent one-shot chain)
// ---------------------------------------------------------------------------
typedef MMRESULT (WINAPI *timeSetEvent_t)(UINT, UINT, LPTIMECALLBACK, DWORD_PTR, UINT);
typedef MMRESULT (WINAPI *timeKillEvent_t)(UINT);
static timeSetEvent_t  g_origSetEvent = nullptr;
static timeKillEvent_t g_origKillEvent = nullptr;
static const UINT kFakeId = 0x48504646;   // "HPFF"
static HANDLE g_tickWake = nullptr, g_tickThread = nullptr;
static std::atomic<bool> g_tickArmed{false};
static std::atomic<UINT> g_tickFirstDelay{0};
std::atomic<unsigned long> g_tickFires{0}, g_tickResyncs{0};
static bool g_ticksActive = false;

LONGLONG TickPeriodQpc() {
    DWORD fx = Rd<DWORD>(hp::pTimerPeriod);   // ms << 16
    if (fx < 0x10000 || fx > 1000u * 0x10000u) fx = (1000u << 16) / 128;
    return (LONGLONG)((double)fx / 65536.0 * (double)g_qpf.QuadPart / 1000.0 + 0.5);
}

static DWORD WINAPI TickThread(LPVOID) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    HANDLE timer = CreateHiResTimer();
    LONGLONG next = 0;
    auto cb = (void (WINAPI*)(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR))hp::fnTimerCallback;
    for (;;) {
        if (!g_tickArmed.load()) { WaitForSingleObject(g_tickWake, INFINITE); next = 0; continue; }
        LONGLONG period = TickPeriodQpc();
        LONGLONG now = Qpc();
        if (!next) next = now + (LONGLONG)g_tickFirstDelay.load() * g_qpf.QuadPart / 1000;
        if (now - next > period * 8) { next = now; g_tickResyncs++; }   // stalled: don't burst
        WaitUntilOn(timer, next);
        if (!g_tickArmed.exchange(false)) continue;   // killed while waiting
        g_tickFires++;
        cb(kFakeId, 0, 0, 0, 0);                      // re-arms itself via timeSetEvent
        next += period;
    }
}

static MMRESULT WINAPI Hook_timeSetEvent(UINT delay, UINT res, LPTIMECALLBACK cb, DWORD_PTR user, UINT flags) {
    if ((DWORD)cb == hp::fnTimerCallback && g_ticksActive) {
        g_tickFirstDelay = delay;
        g_tickArmed = true;
        SetEvent(g_tickWake);
        return kFakeId;
    }
    return g_origSetEvent(delay, res, cb, user, flags);
}
static MMRESULT WINAPI Hook_timeKillEvent(UINT id) {
    if (id == kFakeId) { g_tickArmed = false; return TIMERR_NOERROR; }
    return g_origKillEvent(id);
}

void InstallTickScheduler() {
    if (!g_knownExe || !g_cfg.preciseTicks) { Logf("precise ticks: off\n"); return; }
    g_tickWake = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (!g_tickWake) { Logf("precise ticks: FAILED (no event) - game timer used\n"); return; }
    // Thread first: once the imports are hooked, the game's next timeSetEvent
    // depends on it.
    g_tickThread = StartModThread(TickThread);
    if (!g_tickThread) { Logf("precise ticks: FAILED (no thread) - game timer used\n"); return; }
    bool s = false, k = false;
    ForEachImport("winmm.dll", [&](void** slot, const char* name) {
        void* old = nullptr;
        if (!strcmp(name, "timeSetEvent") && PatchPointer(slot, (void*)&Hook_timeSetEvent, &old)) {
            g_origSetEvent = (timeSetEvent_t)old; s = true;
        } else if (!strcmp(name, "timeKillEvent") && PatchPointer(slot, (void*)&Hook_timeKillEvent, &old)) {
            g_origKillEvent = (timeKillEvent_t)old; k = true;
        }
    });
    g_ticksActive = s && k;
    Logf("precise ticks: %s\n", g_ticksActive ? "on" : "FAILED (imports not found) - game timer used");
}

// ---------------------------------------------------------------------------
// The race's start: no quitting before the game's clock has ticked
// ---------------------------------------------------------------------------
// The race's 64 Hz counter [0x5EFDF8] is zeroed, and its tick handler
// (0x42DC60, every second 128 Hz tick) registered, near the end of the
// loading (0x4A35A3 -> 0x42DCB0). The race loop (0x4C4E40) then quits the
// game, with exit(0) and no message, if the counter is still 0 when it
// starts (0x4C4E6C: test ecx,ecx / jg / call 0x4F2A7D): it takes that to mean
// the timer doesn't run. But the counter only needs two ticks, about 16 ms,
// to pass 0, and what's left of the loading after the reset can take less
// than that (on a fast machine, more so with the loading bar drawn less
// often): then the game quits as the race starts, now and then.
// Here, instead, the loop waits for the counter (up to 2 seconds, polling
// as the game does), and quits as before only if it never moves.
static void RaceStartState(const char* what, double ms) {
    Logf("race start: %s after %.1f ms (counter %d, 128 Hz handler calls %d, handler %s, timer %s, "
         "dispatches %lu, mod's ticks %lu, armed %d)\n", what, ms, Rd<int>(0x5EFDF8), Rd<int>(0x5EFDF4),
         Rd<int>(0x5537A4) ? "registered" : "NOT registered", Rd<int>(0x79C19C) ? "running" : "OFF",
         Rd<unsigned long>(0x79C1A4), g_tickFires.load(), (int)g_tickArmed.load());
}
extern "C" {
DWORD g_fnCallbackPoll = 0x4E7630, g_fnQuitNow = 0x4F2A7D;
void PollGame();
void RaceStartStub();
int __cdecl RaceStartWait();
}
asm(".text\n"
    // void PollGame(): the game's CallbackPoll(0)
    ".globl _PollGame\n"
    "_PollGame:\n"
    "    pushal\n"
    "    xorl %eax, %eax\n"
    "    call *_g_fnCallbackPoll\n"
    "    popal\n"
    "    ret\n"
    // replaces "call 0x4F2A7D" at 0x4C4E70 (taken when the counter is 0)
    ".globl _RaceStartStub\n"
    "_RaceStartStub:\n"
    "    pushal\n"
    "    call _RaceStartWait\n"
    "    testl %eax, %eax\n"
    "    popal\n"
    "    jz 1f\n"
    "    ret\n"                        // on to 0x4C4E75, the race
    "1:  jmp *_g_fnQuitNow\n");        // the game's quit, as before
extern "C" int __cdecl RaceStartWait() {
    LONGLONG t0 = Qpc();
    while (Rd<int>(0x5EFDF8) <= 0) {
        double ms = QpcMs(Qpc() - t0);
        if (ms > 2000.0) { RaceStartState("the game's clock never ticked - the game quits", ms); return 0; }
        PollGame();
        Sleep(1);
    }
    RaceStartState("waited for the game's clock", QpcMs(Qpc() - t0));
    return 1;
}
void InstallRaceStartWait() {
    if (!g_knownExe) return;
    static const BYTE is[] = { 0x85, 0xC9, 0x7F, 0x05, 0xE8, 0x08, 0xDC, 0x02, 0x00 };   // 0x4C4E6C
    bool ok = !memcmp((void*)0x4C4E6C, is, sizeof(is)) && PatchRel32(0x4C4E70, 0xE8, (void*)&RaceStartStub);
    Logf("race start: %s\n", ok ? "waits for the game's clock instead of quitting" : "patch FAILED");
}
