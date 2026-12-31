/*
 * A button skips every movie. Always on (user's call, 2026-12-31).
 *
 * Two of the game's screens play a movie and wait for its end. Both can skip it
 * with a button, if the screen was opened with a flag that allows it. Many are
 * not: the first legal screen, and the training movies of about two minutes.
 *
 * So the screen is shown that flag as set while it waits. A skip the game
 * itself allows is left as it is. For one it does not, the screen is told that the
 * movie ended, not that it was skipped: whatever opened it gets the answer it
 * expects, and goes on as after the whole movie.
 */
#include <stdint.h>

#include "recomp_types.h"
#include "platform/host_log.h"

#define MOVIE_NUMBER 0x4D4248u

/* A movie's screen, in ecx. Its own "may be skipped" flag is at 0xE or 0xC. */
#define STATE 4u
#define STATE_PLAYING 2u
#define STATE_ENDED 3u
#define STATE_SKIPPED 4u

extern void sub_000787C0_gen(void);
extern void sub_000871D0_gen(void);

static void movie(void (*game)(void), uint32_t may_skip)
{
    const uint32_t screen = g_ecx;

    if (MEM32(screen + STATE) != STATE_PLAYING || MEM8(screen + may_skip)) {
        game();
        return;
    }
    MEM8(screen + may_skip) = 1;
    game();
    MEM8(screen + may_skip) = 0;
    if (MEM32(screen + STATE) == STATE_SKIPPED) {
        MEM32(screen + STATE) = STATE_ENDED;
        xbox_HostLog("[SKIP MOVIES] movie %u\n", (unsigned)MEM32(MOVIE_NUMBER));
    }
}

void bo3_movie_in_menu(void) { movie(sub_000787C0_gen, 0xE); }
void bo3_movie_alone(void) { movie(sub_000871D0_gen, 0xC); }
