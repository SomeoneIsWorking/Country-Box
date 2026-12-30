// Country-Box: co-op of Returns HD. The game's controller screen, which waits for player 2's L + R, is passed on to pad_players;
// 1.0.0 is repaired as the game's 1.1.0 update does it.
//
// Two players who land on one enemy together should both bounce. 1.0.0 drops the second touch because the first one has
// already killed the enemy, so that player falls through it. 1.1.0 adds one branch to Creature.ISOH_NotifyTouch: a dead
// enemy still bounces a player who has not touched it yet, during the first quarter second after its death, and nothing
// else comes of that contact (no second hit, no second reward).
#include <string.h>

#include "dkcr_offsets.h"
#include "host.h"
#include "pad_players.h"

#define TOUCHED_MAX 64
#define BOUNCE_LEFT 0.25f   // of the 0.5 s a dead enemy keeps its collision

// 1.1.0 keeps the last toucher in a field of the creature that 1.0.0 lacks. Game thread only.
static struct { uint64_t creature, toucher; } g_touched[TOUCHED_MAX];
static unsigned g_next;
static uint64_t g_main;
static uint64_t g_bouncing;   // the dead creature whose contact is resolved for the bounce alone

static int touched_slot(uint64_t creature) {
    for (int i = 0; i < TOUCHED_MAX; i++)
        if (g_touched[i].creature == creature) return i;
    return -1;
}

static int hook_init_common(Cpu *c, void *arg) {
    (void)arg;
    int i = touched_slot(arg_x(c, 0));
    if (i >= 0) g_touched[i].creature = g_touched[i].toucher = 0;
    return 0;
}

// (creature, out result, toucher, ...)
static int hook_cr_resolve(Cpu *c, void *arg) {
    (void)arg;
    int i = touched_slot(arg_x(c, 0));
    if (i < 0) i = (int)(g_next++ % TOUCHED_MAX);
    g_touched[i].creature = arg_x(c, 0);
    g_touched[i].toucher = arg_x(c, 2);
    return 0;
}

static int hook_process_contact(Cpu *c, void *arg) {
    (void)arg;
    return g_bouncing && arg_x(c, 0) == g_bouncing && c->x[30] == g_main + dkcr_off()->creature_process_contact_ret;
}

static int may_bounce(Cpu *c, uint64_t creature, uint64_t toucher) {
    const DkcrOff *o = dkcr_off();
    if (LD8(creature + o->creature_alive) || toucher == LD64(creature + o->creature_killed_by)) return 0;
    int i = touched_slot(creature);
    if (i >= 0 && g_touched[i].toucher == toucher) return 0;
    if (!LD64(toucher + o->object_player)) return 0;
    uint32_t bits = LD32(creature + o->creature_remove_timer);
    float left;
    memcpy(&left, &bits, 4);
    return left > BOUNCE_LEFT && (rt_call(c, g_main + o->creature_can_touch_player, 3, creature, toucher, 0ull) & 1);
}

// (creature, toucher)
static int hook_notify_touch(Cpu *c, void *arg) {
    (void)arg;
    uint64_t creature = arg_x(c, 0), toucher = arg_x(c, 1), method = arg_x(c, 2);
    if (!creature || !toucher || g_bouncing) return 0;
    if (may_bounce(c, creature, toucher)) {
        c->sp -= 0x50;   // the contact's description, empty as in 1.1.0
        for (int i = 0; i < 0x40; i += 8) ST64(c->sp + i, 0);
        g_bouncing = creature;
        rt_call(c, g_main + dkcr_off()->creature_resolve_contact, 5, creature, toucher, c->sp, 0xffffffffull, 0ull);
        g_bouncing = 0;
        c->sp += 0x50;
        rt_log("co-op: the second player bounces off an enemy the first one beat");
    }
    c->x[0] = creature, c->x[1] = toucher, c->x[2] = method;
    return 0;
}

static int hook_nx_input(Cpu *c, void *arg) {
    (void)arg;
    uint64_t mode = arg_x(c, 0) + dkcr_off()->nx_input_mode;
    pad_players_wait_for_second(LD32(mode) != 0 && LD32(mode + 4) == 2);
    return 0;
}

void dkcr_coop_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    rt_entry_hook_set(g_main + o->nx_input_update, hook_nx_input, NULL);
    if (!o->creature_notify_touch) return;   // the game's update repaired it
    rt_entry_hook_set(g_main + o->creature_init_common, hook_init_common, NULL);
    rt_entry_hook_set(g_main + o->creature_cr_resolve_contact, hook_cr_resolve, NULL);
    rt_entry_hook_set(g_main + o->creature_process_contact, hook_process_contact, NULL);
    rt_entry_hook_set(g_main + o->creature_notify_touch, hook_notify_touch, NULL);
    rt_log("co-op: repaired as in the game's 1.1.0 update");
}
