/**
 * Burnout 3: Takedown (Xbox) - recompiled game entry point
 *
 * Hosts the recompiled default.xbe on the xboxrecomp runtime. The title's own
 * boot sequence runs from its real entry point; the host only brings up the
 * hardware the XBE expects to find.
 *
 *   1. load the XBE (the recompiled code reads .rdata/.data from the image)
 *   2. map the Xbox memory layout at the original virtual addresses
 *   3. bring up the MCPX APU and USB controller models
 *   4. kernel replacement + thunk table
 *   5. set the guest stack pointer and jump to the recompiled entry point
 *
 * Usage: bo3 [--headless] [--game-dir DIR] [--seconds N]
 *
 * --game-dir defaults to the unpacked disc configured at build time
 * (XR_EXTRACTED_DIR/bo3). --seconds ends the process after N seconds, for
 * unattended smoke runs.
 *
 * XBE details (USA retail, XDK 5849, D3D8LTCG, Criterion):
 *   Title ID:       0x4541005B
 *   Base addr:      0x00010000
 *   Entry point:    0x001D2807
 *   .text:          0x00011000, 0x2BB200 bytes
 *   Kernel imports: 147
 *   Middleware:     XMV movies, WMA decoder, Dolby DSP code, XPP
 *   Network:        XONLINE, XNET and XVOICE linked (Xbox Live)
 *
 * The addresses below were found by the sp00nznet/burnout3 port (MIT), which
 * brought this title up on the same toolkit first.
 */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "recomp_icall_feedback.h"
#include "kernel.h"
#include "xbox_memory_layout.h"
#include "usb/ohci.h"
#include "xr_debug.h"

/* RECOMP_TLS is required: the runtime defines these thread-local, and a plain
 * extern resolves to the image's TLS template rather than this thread's copy. */
extern RECOMP_TLS uint32_t g_esp;
extern ptrdiff_t g_xbox_mem_offset;

extern void xbe_entry_point(void);
int recomp_dispatch_init(void);

#define BO3_ENTRY_POINT 0x001D2807u
#define BO3_SAVE_DIR    "saves\\bo3"

/* D3D's fence (XDK 5849 D3D8LTCG): g_pDevice (XbSymbolDatabase's
 * D3D_g_pDevice), the submitted fence at device+0x2C, a pointer to the GPU's
 * completed-fence word at device+0x30. D3D_BlockOnTime (0x00351770) compares
 * [dev+0x2C] - [[dev+0x30]]. */
#define BO3_D3D_DEVICE  0x0035FB48u
#define BO3_FENCE_PUT   0x2Cu
#define BO3_FENCE_GET   0x30u
/* The miniport (device+0x1C28)'s event at +0x1A4: D3D_BlockOnTime waits on
 * it (KeWaitForSingleObject at 0x003518C9) when the GPU is far behind. */
#define BO3_WAKE_EVENT  0x1DCCu
/* The swap counter the XMV player paces on: [device+0x1DE8], which only D3D's
 * vblank handler (sub_00350EC0) increments. The intro movie presents a frame
 * only once that count passes the frame's timestamp. */
#define BO3_SWAP_COUNT  0x1DE8u

#ifndef BO3_DEFAULT_GAME_DIR
#define BO3_DEFAULT_GAME_DIR "game\\bo3"
#endif

static BOOL load_xbe(const char *path, void **out_data, size_t *out_size)
{
    FILE *f = fopen(path, "rb");
    long size;
    void *data;

    if (!f) {
        fprintf(stderr, "Cannot open XBE: %s\n", path);
        return FALSE;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0 || !(data = malloc((size_t)size))) {
        fclose(f);
        return FALSE;
    }
    if (fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        fclose(f);
        return FALSE;
    }
    fclose(f);
    *out_data = data;
    *out_size = (size_t)size;
    return TRUE;
}

/* With the software GPU on, the fence must be honest: the executor writes the
 * title's own BACK_END_WRITE_SEMAPHORE_RELEASE values into D3D's fence word
 * as it executes them. An instant mirror lets the CPU race the GPU (flashing,
 * partial frames). The word is known only once the device exists.
 *
 * Keep watching and follow a new device or fence word: a title that creates
 * the device again (Halo did, at boot) would otherwise have the GPU's progress
 * land in the freed word, and the next Present would wait for ever. */
extern void nv2a_pb_set_semaphore_target(uint32_t guest_va);
extern void nv2a_pb_set_wake_event(uint32_t guest_va);

static DWORD WINAPI fence_target(LPVOID arg)
{
    const uint8_t *mem = (const uint8_t *)(uintptr_t)g_xbox_mem_offset;
    uint32_t last_dev = 0, last_word = 0;
    (void)arg;
    for (;;) {
        uint32_t dev = *(volatile const uint32_t *)(mem + BO3_D3D_DEVICE);
        if (dev && xr_guest_readable(dev + BO3_FENCE_GET, 4)) {
            uint32_t word = *(volatile const uint32_t *)(mem + dev + BO3_FENCE_GET);
            if (word && xr_guest_readable(word, 4) && (word != last_word || dev != last_dev)) {
                nv2a_pb_set_semaphore_target(word);
                if (BO3_WAKE_EVENT)
                    nv2a_pb_set_wake_event(dev + BO3_WAKE_EVENT);
                fprintf(stderr, "[FENCE] semaphore target 0x%08X, wake event 0x%08X (device 0x%08X)\n",
                        word, dev + BO3_WAKE_EVENT, dev);
                last_dev = dev;
                last_word = word;
            }
        }
        Sleep(1);
    }
}

static void fence_start(void)
{
    if (!BO3_D3D_DEVICE) {
        fprintf(stderr, "[FENCE] g_pDevice not known yet: no fence registered\n");
        return;
    }
    if (getenv("RECOMP_PB_EXEC") && *getenv("RECOMP_PB_EXEC"))
        CloseHandle(CreateThread(NULL, 0, fence_target, NULL, 0, NULL));
    else
        xbox_Nv2aMirrorFence(BO3_D3D_DEVICE, BO3_FENCE_PUT, BO3_FENCE_GET);
}

/* From the toolkit's nv2a_mmio_hook.h (declared here to keep its platform
 * header out of a file that includes windows.h). */
extern void nv2a_hook_init(ptrdiff_t xbox_mem_offset);

static DWORD WINAPI exit_timer(LPVOID arg)
{
    Sleep((DWORD)(uintptr_t)arg * 1000u);
    fprintf(stderr, "\n[HOST] --seconds elapsed, exiting\n");
    fflush(stderr);
    ExitProcess(0);
}

static const char *game_dir = BO3_DEFAULT_GAME_DIR;
static char xbe_path[MAX_PATH];
static int bo3_host_main(void);

int main(int argc, char **argv)
{
    unsigned seconds = 0;
    int headless = 0, i;

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--headless"))
            headless = 1;
        else if (!strcmp(argv[i], "--game-dir") && i + 1 < argc)
            game_dir = argv[++i];
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc)
            seconds = (unsigned)strtoul(argv[++i], NULL, 10);
        else {
            fprintf(stderr, "usage: %s [--headless] [--game-dir DIR] "
                            "[--seconds N]\n", argv[0]);
            return 2;
        }
    }
    snprintf(xbe_path, sizeof xbe_path, "%s\\default.xbe", game_dir);

    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    xr_debug_init();
    if (seconds)
        CloseHandle(CreateThread(NULL, 0, exit_timer,
                                 (LPVOID)(uintptr_t)seconds, 0, NULL));

    if (!recomp_dispatch_init())
        fprintf(stderr, "[BOOT] flat dispatch unavailable; "
                        "indirect calls will use the binary search\n");

    printf("=== Burnout 3: Takedown (Xbox) - Static Recompilation ===\n");
    printf("Game dir: %s\n", game_dir);

    /* Hardware defaults, as in Shrapnel Prison. Set any of these yourself to
     * override. The DSP doorbell (RECOMP_APU_DSP_ACK) is left to the
     * toolkit, which finds it. */
    if (!getenv("RECOMP_AC97_READY"))
        _putenv_s("RECOMP_AC97_READY", "1");
    if (!getenv("RECOMP_USB"))
        _putenv_s("RECOMP_USB", "1");
    /* Two pads, for the split-screen modes. */
    if (!getenv("RECOMP_USB_PADS"))
        _putenv_s("RECOMP_USB_PADS", "2");
    /* The software NV2A: without it nothing is drawn. RECOMP_PB_EXEC=0 turns
     * it off (the runtime tests only for presence) for faster boot tracing. */
    if (!getenv("RECOMP_PB_EXEC"))
        _putenv_s("RECOMP_PB_EXEC", "1");
    else if (!strcmp(getenv("RECOMP_PB_EXEC"), "0"))
        _putenv_s("RECOMP_PB_EXEC", "");
    /* Keep contiguous blocks off the image's physical pages, as the console's
     * kernel does (Splinter Cell's push buffer landed on DirectSound's
     * silence buffer without it). */
    if (!getenv("RECOMP_CONTIG_AVOID_IMAGE"))
        _putenv_s("RECOMP_CONTIG_AVOID_IMAGE", "1");
    /* Reuse freed heap properly (Splinter Cell ran out of heap after a few
     * loads without it). RECOMP_HEAP_RECLAIM=0 turns it off. */
    if (!getenv("RECOMP_HEAP_RECLAIM"))
        _putenv_s("RECOMP_HEAP_RECLAIM", "1");
    else if (!strcmp(getenv("RECOMP_HEAP_RECLAIM"), "0"))
        _putenv_s("RECOMP_HEAP_RECLAIM", "");
    /* The one-CPU DISPATCH gate: raised-IRQL code and DirectSound's DPC never
     * run together, as on the console. Without it DirectSound's DPC raced the
     * main thread's voice-list edits: stopped sounds were never retired, a
     * later StopEx waited for ever, and race sound stuttered.
     * RECOMP_DISPATCH_GATE=0 turns it off. */
    if (!getenv("RECOMP_DISPATCH_GATE"))
        _putenv_s("RECOMP_DISPATCH_GATE", "1");
    /* The console's frame rate: a 60 Hz guest vblank, and each flip held to
     * the presentation interval the title sets (one vblank: 60 fps). The game
     * steps once per frame, so unpaced it runs fast-forward.
     * RECOMP_FLIP_PACING=0 lets it run unpaced; RECOMP_VBLANK=0 turns
     * vblanks off. */
    if (!getenv("RECOMP_FLIP_PACING"))
        _putenv_s("RECOMP_FLIP_PACING", "1");
    if (!getenv("RECOMP_VBLANK") && strcmp(getenv("RECOMP_FLIP_PACING"), "0"))
        _putenv_s("RECOMP_VBLANK", "paced");
    /* Paced (RECOMP_VBLANK and RECOMP_FLIP_PACING set), the NV2A ack thread
     * sleeps between kickoffs: 24% -> 7% of a core at 60 fps, no cost.
     * Unpaced it stays polling. Needs a toolkit with RECOMP_ACK_SLEEP;
     * RECOMP_ACK_SLEEP=0 turns it off. */
    if (!getenv("RECOMP_ACK_SLEEP")) {
        const char *v = getenv("RECOMP_VBLANK"), *f = getenv("RECOMP_FLIP_PACING");
        if (v && *v && strcmp(v, "0") && f && *f && strcmp(f, "0"))
            _putenv_s("RECOMP_ACK_SLEEP", "1");
    }
    /* The attract-mode trailer's stream voice runs dry in about half of all
     * runs; under xemu's rule for an empty segment list it then drops out at
     * every packet to the end of the movie. */
    if (!getenv("RECOMP_APU_SSL_ADVANCE"))
        _putenv_s("RECOMP_APU_SSL_ADVANCE", "1");
    /* No Ethernet cable, so the linked network stack stays idle at boot
     * (with a link, XNet's DHCP holds the loading screen about 10 s). */
    if (!getenv("RECOMP_ETH_LINK"))
        _putenv_s("RECOMP_ETH_LINK", "0");
    /* The Vulkan renderer (common/d3d). XD3D_RENDERER=nv2a (any other value)
     * draws with the toolkit's software executor, the reference. */
    if (!getenv("XD3D_RENDERER"))
        _putenv_s("XD3D_RENDERER", "vk");
    if (!headless && !getenv("RECOMP_FB_WINDOW"))
        _putenv_s("RECOMP_FB_WINDOW", "1");
    return bo3_host_main();
}

/* Everything from loading the XBE to the title's entry point. */
static int bo3_host_main(void)
{
    void *xbe_data = NULL;
    size_t xbe_size = 0;

    if (!load_xbe(xbe_path, &xbe_data, &xbe_size))
        return 1;
    printf("XBE loaded: %zu bytes\n", xbe_size);

    if (!xbox_MemoryLayoutInit(xbe_data, xbe_size)) {
        fprintf(stderr, "Xbox memory layout init failed "
                        "(required VA range unavailable?)\n");
        free(xbe_data);
        return 1;
    }
    g_xbox_mem_offset = xbox_GetMemoryOffset();
    printf("Xbox memory mapped at host offset 0x%llX\n",
           (unsigned long long)g_xbox_mem_offset);
    /* NV2A register model + PVIDEO trap (the video overlay); xr_debug's
     * exception handler routes the faults. */
    nv2a_hook_init(g_xbox_mem_offset);

    /* The APU reads physical RAM, which is mapped at g_xbox_mem_offset. */
    {
        typedef struct MCPXAPUState MCPXAPUState;
        extern MCPXAPUState *mcpx_apu_init_standalone(uint8_t *ram_ptr);
        extern MCPXAPUState *g_apu_state;

        g_apu_state = mcpx_apu_init_standalone(
            (uint8_t *)(uintptr_t)xbox_GetMemoryOffset());
        printf("MCPX APU: %s\n", g_apu_state ? "initialised" : "FAILED");
    }

    xbox_OhciInit();
    xbox_WatchdogStart();

    printf("Initializing kernel replacement...\n");
    xbox_kernel_init();
    /* HDD partition images live here; without the folder XAPI cannot create
     * them and quick-reboots at once. BO3_SAVE_DIR picks another folder
     * (parallel test runs each with their own). */
    const char *save_dir = getenv("BO3_SAVE_DIR");
    if (!save_dir || !*save_dir)
        save_dir = BO3_SAVE_DIR;
    CreateDirectoryA("saves", NULL);
    CreateDirectoryA(save_dir, NULL);
    xbox_path_init(game_dir, save_dir);
    xbox_kernel_bridge_init();

    fence_start();
    /* Without the vblank handler's swap count the intro movie holds on its
     * first frame and the boot goes no further. */
    xbox_Nv2aFrameCounter(BO3_D3D_DEVICE, BO3_SWAP_COUNT);

    g_esp = XBOX_STACK_TOP;
    xr_debug_start();

    printf("\nStarting game at entry point 0x%08X...\n", BO3_ENTRY_POINT);
    RECOMP_ICALL_FEEDBACK_INIT();
    xbe_entry_point();

    printf("\nGame returned. Cleaning up...\n");
    xbox_OhciReport();
    RECOMP_ICALL_FEEDBACK_DUMP();
    xbox_kernel_shutdown();
    xbox_MemoryLayoutShutdown();
    free(xbe_data);
    return 0;
}
