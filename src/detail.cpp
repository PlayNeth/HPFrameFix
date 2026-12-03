#include "common.h"
#include "detail.h"
#include "config.h"
#include "log.h"
#include "helpers.h"

// ---------------------------------------------------------------------------
// Car detail. 0x4B9DF0 (car drawing) takes the car's distance and the table
// [0x55FDF4 + carDetail*16] (carDetail = [0x6FBC1C], 0 = high): 4 floats,
// beyond [0] model LOD 1, beyond [1] LOD 2, beyond [2] LOD 3, beyond [3] not
// drawn. 0x4BB5D0 reads the same table (x0.75 in split screen).
// 0x4BBAD0: every car at detail level L (car+0x8B4, 0..3) costs 4-L points;
// while the total is over the budget [0x4B7A50 + carDetail*4] (10, 8, 6) the
// farthest car at 1 goes to 2, else the farthest at 0 goes to 1.
// ---------------------------------------------------------------------------
extern "C" void TexSizeStub();
void InstallCarDetail() {
    if (!g_knownExe) return;
    float* lod = (float*)0x55FDF4;
    bool changed = false;
    for (int lvl = 0; lvl < 3; lvl++) {
        float* t = lod + lvl * 4;
        if (g_cfg.carDrawDistance > 0) { t[3] = (float)g_cfg.carDrawDistance; changed = true; }
        if (g_cfg.carLodScale > 0.0f && g_cfg.carLodScale != 1.0f) {
            for (int i = 0; i < 3; i++) t[i] = t[i] * g_cfg.carLodScale;
            changed = true;
        }
        for (int i = 0; i < 3; i++) if (t[i] > t[3]) t[i] = t[3];
    }
    if (changed)
        Logf("cars: LOD switches (high detail) at %.0f / %.0f / %.0f m, drawn up to %.0f m\n",
             lod[0], lod[1], lod[2], lod[3]);
    else Logf("cars: the game's LOD distances\n");
    if (g_cfg.fullDetailCars) {
        static const int kBudget[3] = { 64, 64, 64 };   // 16 cars x 4 points: never over
        bool ok = PatchBytes(0x4B7A50, kBudget, sizeof(kBudget));
        Logf("cars: %s\n", ok ? "no detail budget (every car keeps its detail)" : "budget patch FAILED");
    }
}

// ---------------------------------------------------------------------------
// Cars kept out of Hot Pursuit. A car's record has a flag for it (+0x380 bit
// 0x20; the Ferraris and the Mercedes have it), read by 0x4396E0 alone
// ("and eax,0x20" at 0x4396EE). Its callers: the car lists of the menus leave
// such a car out for a pursuit (0x43A4FF, and 0x43AA68 and 0x43AA8B in
// 0x43A6E0), and in a race such a car gets no sparks from a tyre the spike
// strip took (0x42B4CD). The test is made to answer "no" for every car.
// ---------------------------------------------------------------------------
void InstallPursuitCars() {
    if (!g_knownExe || !g_cfg.pursuitAnyCar) return;
    static const BYTE was[3] = { 0x83, 0xE0, 0x20 }, now[3] = { 0x83, 0xE0, 0x00 };
    bool ok = !memcmp((void*)0x4396EE, was, 3) && PatchBytes(0x4396EE, now, 3);
    Logf("pursuit: every car allowed (the Ferraris and the Mercedes too): %s\n", ok ? "on" : "patch FAILED");
}

// ---------------------------------------------------------------------------
// Every car and track in Single Race and Hot Pursuit (unlockQuickRace, as
// PUFrameFix's). The game mode is [0x6FD3B8]: 0 single race, 3 hot pursuit,
// 1 knockout, 2 tournament (set by 0x440160 from the menu).
//  - Bonus cars (El Nino, the Mercedes and the Jaguar, and the two cars won in
//    pursuits): 0x439C10 answers whether a car is still locked (a bonus car,
//    +0x380 bit 1, whose award bit in [0x6FD2A8] isn't set). The menus' car
//    lists grey such a car out with it, when a mode's menus are set up
//    (0x43A6E0). In the two quick modes it now answers "no".
//  - Empire City: the mode's menu setup puts it in the track menu (0x442B60(8):
//    item 8, enabled at 0x556392, its name at 0x55637E) when [0x6FD2AC] is set
//    (0x44C2AF). In the two quick modes it's put there regardless; in the other
//    two, if it isn't won, the item goes back to the game's own (locked), since
//    it stays in the menu once added.
// Nothing is written to the award flags, so tournaments, knockouts and the save
// are left as they are.
// ---------------------------------------------------------------------------
extern "C" { WORD g_empireName = 0; }               // item 8's name as the game has it before Empire City is won
extern "C" void QuickCarLockStub();
extern "C" void QuickEmpireStub();
asm(".text\n"
    ".globl _QuickCarLockStub\n"
    "_QuickCarLockStub:\n"                     // 0x439C10, eax = the car; eax = 1 if it's locked
    "    cmpl $0, 0x6FD3B8\n"
    "    je 1f\n"
    "    cmpl $3, 0x6FD3B8\n"
    "    je 1f\n"
    "    pushl %edx\n"                          // (the game's own first instructions)
    "    pushl %ebp\n"
    "    movl %esp, %ebp\n"
    "    testb $1, 0x380(%eax)\n"
    "    pushl $0x439C1B\n"                     // (jne next: push and ret leave the flags)
    "    ret\n"
    "1:  xorl %eax, %eax\n"
    "    ret\n"
    ".globl _QuickEmpireStub\n"
    "_QuickEmpireStub:\n"                      // 0x44C2AF: mov edi,[0x6FD2AC]; eax is live
    "    movl 0x6FD2AC, %edi\n"
    "    testl %edi, %edi\n"
    "    jnz 2f\n"
    "    cmpl $0, 0x6FD3B8\n"
    "    je 1f\n"
    "    cmpl $3, 0x6FD3B8\n"
    "    je 1f\n"
    "    pushl %eax\n"
    "    movw $0, 0x556392\n"
    "    movw _g_empireName, %ax\n"
    "    movw %ax, 0x55637E\n"
    "    popl %eax\n"
    "    ret\n"
    "1:  movl $1, %edi\n"
    "2:  ret\n");
void InstallQuickRaceUnlock() {
    if (!g_knownExe || !g_cfg.unlockQuickRace) return;
    static const BYTE carWas[11] = { 0x52, 0x55, 0x89, 0xE5, 0xF6, 0x80, 0x80, 0x03, 0x00, 0x00, 0x01 };   // push edx / push ebp / mov ebp,esp / test byte [eax+0x380],1
    static const BYTE empireWas[6] = { 0x8B, 0x3D, 0xAC, 0xD2, 0x6F, 0x00 };                            // mov edi,[0x6FD2AC]
    if (memcmp((void*)0x439C10, carWas, 11) || memcmp((void*)0x44C2AF, empireWas, 6) || Rd<WORD>(0x556392) != 0) {
        Logf("quick race: every car and track NOT unlocked (the game's code isn't as expected)\n");
        return;
    }
    g_empireName = Rd<WORD>(0x55637E);
    static const BYTE nop = 0x90;
    bool ok = PatchRel32(0x439C10, 0xE9, (void*)&QuickCarLockStub) &&
              PatchRel32(0x44C2AF, 0xE8, (void*)&QuickEmpireStub) && PatchBytes(0x44C2B4, &nop, 1);
    Logf("quick race: every car and track in Single Race and Hot Pursuit (tournaments and knockouts unchanged): %s\n",
         ok ? "on" : "patch FAILED");
}

// ---------------------------------------------------------------------------
// Texture sizes. Textures are loaded square, at a power of two: 0x49CEA0 picks
// the largest one <= the image's size, at most the caller's limit and at most
// 256. Callers' limits: 128 for a set loaded with the track (0x41DB10, with
// the loading bar; 0x41DB7B), 256 for the
// player's car and 128 for every other car (0x4B7D30). maxTextureSize raises
// all of them - with the Direct3D renderer. What a renderer says of itself is
// no help: _THRASH_about gives 256 as the largest texture for d3da.dll and
// softtria.dll alike (+0x14 width, +0x20 height), and d3da.dll takes larger
// ones all the same, where softtria.dll draws them as stripes (HD cars). So any
// other renderer keeps the game's 256 (g_texBig, set as the renderer is loaded).
// ---------------------------------------------------------------------------
static int Pow2Floor(int v) { int p = 1; while (p * 2 <= v && p < (1 << 14)) p *= 2; return p; }
static int g_texCfg = 256;
bool g_texBig = false;                     // the renderer DLL loaded last is the Direct3D one (HkLoadLibraryA)
extern "C" int __cdecl TexCap() {
    int cap = g_texBig ? g_texCfg : 256;          // (g_texCfg is 256 or more)
    static int logged = 0;
    if (cap != logged) {
        logged = cap;
        LogfAsync("textures: up to %dx%d%s\n", cap, cap, cap < g_texCfg ? " (this renderer takes no larger ones)" : "");
    }
    return cap;
}

asm(".text\n"
    // texture size (0x49CEB9, jmp from "cmp ebx,0x100"): eax = size struct,
    // ebx = the image's size, already <= the caller's limit. Largest power of
    // two <= ebx, at most TexCap() (the game: at most 256), into [eax], [eax+4].
    ".globl _TexSizeStub\n"
    "_TexSizeStub:\n"
    "    pushl %ecx\n"
    "    pushal\n"
    "    call _TexCap\n"
    "    movl %eax, 24(%esp)\n"      // -> ecx
    "    popal\n"
    "1:  cmpl $1, %ecx\n"
    "    jbe 2f\n"
    "    cmpl %ebx, %ecx\n"
    "    jle 2f\n"
    "    shrl $1, %ecx\n"
    "    jmp 1b\n"
    "2:  movl %ecx, 4(%eax)\n"
    "    movl %ecx, (%eax)\n"
    "    popl %ecx\n"
    "    pushl $0x49CF75\n"
    "    ret\n");

void InstallTextureSize() {
    if (!g_knownExe) return;
    int want = g_cfg.maxTextureSize;
    if (want < 256) want = 256;
    g_texCfg = Pow2Floor(want > 4096 ? 4096 : want);
    if (g_texCfg == 256) {
        if (g_cfg.fullDetailCars) {     // other cars' textures like the player's
            static const BYTE b[5] = { 0xBB, 0x00, 0x01, 0x00, 0x00 };
            Logf("textures: other cars %s\n", PatchBytes(0x4B7D5B, b, 5) ? "256x256 like yours" : "patch FAILED");
        }
        Logf("textures: the game's sizes (256x256 at most)\n");
        return;
    }
    BYTE lim[5] = { 0xBB }; memcpy(lim + 1, &g_texCfg, 4);
    bool ok = PatchRel32(0x49CEB9, 0xE9, (void*)&TexSizeStub) &&
              PatchBytes(0x41DB7B, lim, 5) && PatchBytes(0x4B7D54, lim, 5) &&
              (!g_cfg.fullDetailCars || PatchBytes(0x4B7D5B, lim, 5));
    Logf("textures: up to %dx%d (track and %s cars too; 256 with any renderer but Direct3D): %s\n",
         g_texCfg, g_texCfg, g_cfg.fullDetailCars ? "all" : "your", ok ? "on" : "patch FAILED");
}

// ---------------------------------------------------------------------------
// Room for cars with many polygons. Two sizes in the game are too small for
// them:
//   - its heap, one block taken at startup (0x4B6097: mov eax,0x1000000 /
//     call 0x4F92B0; 16 MB), which every loaded car's model comes out of;
//   - the buffer a frame's geometry is built in (0x4B56E0: mov edx,0xC3400 /
//     mov [eax],0xC3400; 800,000 bytes, taken from that heap by 0x4BBD80 and
//     started afresh each frame at 0x4BBD70).
// With enough polygons among the cars in a race one of the two runs out and
// the game crashes. Both sizes are plain numbers in the code and are raised
// here (heapMb, frameBufferMb).
// ---------------------------------------------------------------------------
void InstallCarMemory() {
    if (!g_knownExe) return;
    if (g_cfg.heapMb > 0) {
        int mb = g_cfg.heapMb < 32 ? 32 : g_cfg.heapMb > 512 ? 512 : g_cfg.heapMb;
        static const BYTE was[5] = { 0xB8, 0x00, 0x00, 0x00, 0x01 };
        if (memcmp((void*)0x4B6097, was, 5)) {
            Logf("memory: heap NOT enlarged (the game's code isn't as expected)\n");
        } else if (Rd<DWORD>(0x7A1A78)) {
            Logf("memory: heap NOT enlarged (the game has taken it already)\n");
        } else {
            DWORD bytes = (DWORD)mb << 20;
            bool ok = PatchBytes(0x4B6098, &bytes, 4);
            Logf("memory: heap %d MB (the game's own: 16): %s\n", mb, ok ? "on" : "patch FAILED");
        }
    }
    if (g_cfg.frameBufferMb > 0) {
        int mb = g_cfg.frameBufferMb < 2 ? 2 : g_cfg.frameBufferMb > 64 ? 64 : g_cfg.frameBufferMb;
        // mov edx,0xC3400 / mov [eax],0xC3400
        static const BYTE was[11] = { 0xBA, 0x00, 0x34, 0x0C, 0x00, 0xC7, 0x00, 0x00, 0x34, 0x0C, 0x00 };
        if (memcmp((void*)0x4B56E5, was, 11)) {
            Logf("memory: frame buffer NOT enlarged (the game's code isn't as expected)\n");
        } else if (Rd<DWORD>(0x55FE34)) {
            Logf("memory: frame buffer NOT enlarged (the game has taken it already)\n");
        } else {
            DWORD bytes = (DWORD)mb << 20;
            bool ok = PatchBytes(0x4B56E6, &bytes, 4) && PatchBytes(0x4B56EC, &bytes, 4);
            Logf("memory: frame buffer %d MB (the game's own: 0.76): %s\n", mb, ok ? "on" : "patch FAILED");
        }
    }
}
