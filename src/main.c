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
#include "xr_defaults.h"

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

    /* Two pads, for the split-screen modes. */
    xr_default("RECOMP_USB_PADS", "2", 0);
    /* On the NV2A path, D3D's far-fence wait at Present spins until the
     * segment scan has run everything queued, and the GPU then starves while
     * the next frame is made. The DMA walk lets it go on when its fence is
     * reached; it needs the wake event fence_target() registers. Left alone
     * with the Vulkan renderer, which has no such wait. */
    if (getenv("XD3D_RENDERER") && strcmp(getenv("XD3D_RENDERER"), "vk") != 0)
        xr_default("RECOMP_PB_WALK", "dma", 0);
    /* The environment defaults every game shares (static-cling's
     * xr_defaults.c); set any of them yourself to override. The game steps
     * once per frame, so without flip pacing it runs fast-forward. The DSP
     * doorbell (RECOMP_APU_DSP_ACK) is left to the toolkit, which finds it. */
    xr_defaults_common(headless);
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
#ifdef XBOXRECOMP_NV2A_VK
    /* The toolkit's Vulkan rasteriser, with XD3D_RENDERER=nv2a and
     * RECOMP_NV2A_VK=1; before the title submits work. */
    {
        extern void nv2a_vk_init_from_env(void);
        nv2a_vk_init_from_env();
    }
#endif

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
