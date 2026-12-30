// Country-Box: infinite lives (gameplay.infinite_lives), in both games. A life lost at a respawn is given back; the count shown
// stays what it was, and the last life never leads to Game Over. Off, the games' own code runs untouched.
#include <string.h>

#include "cfg.h"
#include "dkcr_offsets.h"
#include "host.h"

static int on(void) { return cfg_value("MP4_INFINITE_LIVES")[0] == '1'; }

// ---- Returns HD
static uint64_t g_main;
static __thread int g_inside;

// The item count of the player's state that holds the lives (CPlayerState, EItemType 11).
static uint64_t returns_lives(void) {
    const DkcrOff *o = dkcr_off();
    uint64_t globals = LD64(g_main + o->script_globals_class), at = globals ? LD64(globals + 0xb8) : 0;   // Il2CppClass.static_fields
    const uint64_t path[] = {o->globals_state_manager, o->manager_player_state, 0x10};
    for (size_t i = 0; at && i < sizeof path / sizeof *path; i++) at = LD64(at + path[i]);
    return at ? at + 0x4c : 0;
}

// The game's function at main+arg, with the lives put back after it.
static int hook_returns(Cpu *c, void *arg) {
    if (g_inside || !on()) return 0;
    uint64_t lives = returns_lives();
    if (!lives) return 0;
    uint32_t had = LD32(lives);
    if ((int32_t)had < 1) ST32(lives, had = 1);
    g_inside = 1;
    rt_call(c, g_main + (uint64_t)(uintptr_t)arg, 2, c->x[0], c->x[1]);
    g_inside = 0;
    lives = returns_lives();
    if (lives && LD32(lives) < had) ST32(lives, had);
    return 1;
}

void dkcr_lives_init(uint64_t main_base) {
    const DkcrOff *o = dkcr_off();
    g_main = main_base;
    const uint64_t at[] = {o->player_respawn_update, o->checkpoint_spawn_player, o->rise_multiplayer_think};
    for (size_t i = 0; i < sizeof at / sizeof *at; i++) rt_entry_hook_set(g_main + at[i], hook_returns, (void *)(uintptr_t)at[i]);
}

// ---- Tropical Freeze
#define TF_LIVES 8   // NPlayerState::EItemType
static uint64_t g_player_state;   // CGameState::PlayerState()

// CPlayerState::RemoveFromInventory(CGameState const &, item, amount)
static int hook_tf_remove(Cpu *c, void *arg) {
    (void)arg;
    return (uint32_t)c->x[2] == TF_LIVES && on();
}

// CPlayerRespawnGOC::Think(CStateManager &, float), which finds no life left and ends the game
static int hook_tf_respawn(Cpu *c, void *arg) {
    (void)arg;
    if (!on()) return 0;
    uint64_t self = c->x[0], manager = c->x[1], states = LD64(manager), game = states ? LD64(states + 8) : 0;
    __typeof__(c->v[0]) dt = c->v[0];
    uint64_t player = game ? rt_call(c, g_player_state, 1, game) : 0;
    if (player && (int32_t)LD32(player + 4 + 4 * TF_LIVES) < 1) ST32(player + 4 + 4 * TF_LIVES, 1);
    c->x[0] = self, c->x[1] = manager, c->v[0] = dt;
    return 0;
}

void dktf_lives_init(void) {
    uint64_t remove = ldr_symbol("_ZN12CPlayerState19RemoveFromInventoryERK10CGameStateN12NPlayerState9EItemTypeEi");
    uint64_t respawn = ldr_symbol("_ZN17CPlayerRespawnGOC5ThinkER13CStateManagerf");
    g_player_state = ldr_symbol("_ZN10CGameState11PlayerStateEv");
    if (!remove || !respawn || !g_player_state) {
        rt_log("infinite lives: main lacks the functions; the option does nothing");
        return;
    }
    rt_entry_hook_set(remove, hook_tf_remove, NULL);
    rt_entry_hook_set(respawn, hook_tf_respawn, NULL);
}
