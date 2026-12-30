// Country-Box: two players land on one enemy, through the shipping runtime/dkcr_coop.c (Returns HD 1.0.0). The game's
// functions are stand-ins with 1.0.0's behaviour: a touch kills a live enemy, and a dead one takes no touch.
// Run by tests/coop_check.py.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dkcr_offsets.h"

#define MAIN 0x8000000ull

const int rt_game_version = 100;
void dkcr_coop_init(uint64_t main_base);

typedef struct { _Alignas(8) unsigned char b[0x400]; int bounced; } Object;

static struct { uint64_t addr; RtEntryHook fn; void *arg; } g_hooks[8];
static int g_nhooks, g_rewards, g_can_touch = 1, g_failed, g_checks;
static uint64_t g_result;

void rt_log(const char *fmt, ...) { (void)fmt; }
void rt_entry_hook_set(uint64_t addr, RtEntryHook fn, void *arg) {
    if (g_nhooks == 8) abort();
    g_hooks[g_nhooks].addr = addr, g_hooks[g_nhooks].fn = fn, g_hooks[g_nhooks++].arg = arg;
}

static int entry(Cpu *c, uint64_t off) {
    for (int i = 0; i < g_nhooks; i++)
        if (g_hooks[i].addr == MAIN + off) return g_hooks[i].fn(c, g_hooks[i].arg);
    return 0;
}

static void process_contact(Cpu *c) {
    const DkcrOff *o = &dkcr_off_100;
    if (entry(c, o->creature_process_contact)) return;
    uint64_t creature = c->x[0];
    g_rewards++;
    ST8(creature + o->creature_alive, 0);
    float left = 0.5f;
    memcpy((void *)(uintptr_t)(creature + o->creature_remove_timer), &left, 4);
}

static void resolve_contact(Cpu *c) {
    const DkcrOff *o = &dkcr_off_100;
    uint64_t creature = c->x[0], toucher = c->x[1];
    c->x[1] = (uint64_t)(uintptr_t)&g_result, c->x[2] = toucher;
    if (!entry(c, o->creature_cr_resolve_contact)) ((Object *)(uintptr_t)toucher)->bounced++;
    c->x[0] = creature, c->x[30] = MAIN + o->creature_process_contact_ret;
    process_contact(c);
}

static void notify_touch(Cpu *c) {
    const DkcrOff *o = &dkcr_off_100;
    if (entry(c, o->creature_notify_touch)) return;
    if (LD8(c->x[0] + o->creature_alive)) resolve_contact(c);
}

uint64_t rt_call(Cpu *c, uint64_t fn, int n, ...) {
    va_list a;
    va_start(a, n);
    for (int i = 0; i < n; i++) c->x[i] = va_arg(a, uint64_t);
    va_end(a);
    uint64_t lr = c->x[30];
    if (fn == MAIN + dkcr_off_100.creature_can_touch_player) c->x[0] = (uint64_t)g_can_touch;
    else if (fn == MAIN + dkcr_off_100.creature_resolve_contact) resolve_contact(c);
    else abort();
    c->x[30] = lr;
    return c->x[0];
}

static Cpu g_cpu;
static unsigned char g_stack[4096];
static Object g_enemy, g_dk, g_diddy, g_barrel;

static void touch(Object *by) {
    g_cpu.x[0] = (uint64_t)(uintptr_t)&g_enemy, g_cpu.x[1] = (uint64_t)(uintptr_t)by, g_cpu.x[2] = 0;
    notify_touch(&g_cpu);
}

static void fresh_enemy(void) {
    g_enemy.b[dkcr_off_100.creature_alive] = 1;
    g_cpu.x[0] = (uint64_t)(uintptr_t)&g_enemy;
    entry(&g_cpu, dkcr_off_100.creature_init_common);
    g_dk.bounced = g_diddy.bounced = g_barrel.bounced = g_rewards = 0;
}

static void check(int ok, const char *what) {
    g_checks++;
    if (!ok) g_failed++, printf("FAILED: %s\n", what);
}

int main(void) {
    g_cpu.sp = (uint64_t)(uintptr_t)(g_stack + sizeof g_stack) & ~15ull;
    uint64_t sp = g_cpu.sp;
    g_dk.b[dkcr_off_100.object_player] = g_diddy.b[dkcr_off_100.object_player] = 1;

    fresh_enemy();
    touch(&g_dk), touch(&g_diddy);
    check(!g_diddy.bounced, "the stand-ins show 1.0.0's fault without the repair");

    dkcr_coop_init(MAIN);
    fresh_enemy();
    touch(&g_dk), touch(&g_diddy);
    check(g_dk.bounced == 1 && g_diddy.bounced == 1, "both players bounce");
    check(g_rewards == 1, "the enemy is beaten once");
    touch(&g_diddy), touch(&g_diddy);
    check(g_diddy.bounced == 1, "a player bounces once off a dead enemy");
    check(g_cpu.sp == sp, "the stack is as it was");

    fresh_enemy();
    touch(&g_dk), touch(&g_dk);
    check(g_dk.bounced == 1, "a single player bounces once");

    fresh_enemy();
    touch(&g_dk), touch(&g_barrel);
    check(!g_barrel.bounced, "only a player bounces off a dead enemy");

    fresh_enemy();
    touch(&g_dk);
    float late = 0.2f;
    memcpy(g_enemy.b + dkcr_off_100.creature_remove_timer, &late, 4);
    touch(&g_diddy);
    check(!g_diddy.bounced, "an enemy dead for longer is passed through");

    fresh_enemy();
    touch(&g_diddy), touch(&g_dk);
    check(g_dk.bounced == 1 && g_diddy.bounced == 1, "an enemy that comes back works again, with the players the other way round");

    g_can_touch = 0;
    fresh_enemy();
    touch(&g_dk), touch(&g_diddy);
    check(!g_diddy.bounced, "a player the enemy may not touch does not bounce");
    printf("co-op: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
