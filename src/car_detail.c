/*
 * Detailed cars and traffic farther away: the mod car_detail
 * (config/mods.ini), off by default; its value "distance" (3 by default, the
 * Mods tab) is the factor.
 *
 * The game picks a vehicle's model by its distance from the camera:
 * sub_0018DE00 one of four for a race car, sub_001A4710 one of three for
 * traffic, wrecks included. The distances are five floats that sub_00017450
 * sets when a race loads; they are multiplied right after, so a new factor
 * takes effect from the next race. How it was found: docs/mods.md.
 */
#include <stdint.h>

#include "recomp_types.h"
#include "xr_mods.h"
#include "platform/host_log.h"

extern void sub_00017450_gen(void);

static const struct { uint32_t va; float stock; } distances[] = {
    { 0x4D61D8u, 15.0f }, { 0x4D61DCu, 30.0f }, { 0x4D61E0u, 60.0f }, /* race cars */
    { 0x4D61E4u, 20.0f }, { 0x4D61E8u, 80.0f },                       /* traffic */
};

void bo3_car_detail(void)
{
    static int on = -1;
    static float logged;
    int i, changed = 0;
    float factor;

    sub_00017450_gen();
    if (on < 0)
        on = xr_mod_on("car_detail");
    if (!on)
        return;
    factor = (float)xr_mod_value("car_detail", "distance");
    /* Only the game's own values: it can return without setting them again. */
    for (i = 0; i < 5; i++)
        if (MEMF(distances[i].va) == distances[i].stock) {
            MEMF(distances[i].va) = distances[i].stock * factor;
            changed++;
        }
    if (changed && factor != logged) {
        logged = factor;
        xbox_HostLog("[DETAIL] %d model distances x %g\n", changed, factor);
    }
}
