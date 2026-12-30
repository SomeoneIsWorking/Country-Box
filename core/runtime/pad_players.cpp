#include "pad_players.h"

#include <atomic>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "lucent/player_devices.h"

extern "C" {
#include "host.h"
}

namespace {

using lucent::player_devices::Kind;

constexpr std::size_t kFirst = 0, kSecond = 1, kPlayers = 2;
constexpr std::size_t kPadsMax = PLAYER_DEVICES_MAX - 1;
constexpr int kTriggerDown = 16384, kStickPushed = 20000;
// One controller seen twice (itself and Steam's copy) presses both a moment apart; a press counts once it is held so long.
constexpr std::uint64_t kHeldMs = 50;
constexpr std::uint64_t kLookMs = 1000, kLeaveMs = 1500, kKeptMs = 30000;
constexpr std::uint32_t kLeftTrigger = 1u << 30, kRightTrigger = 1u << 31;
constexpr std::uint32_t kShoulders = 1u << SDL_GAMEPAD_BUTTON_LEFT_SHOULDER | 1u << SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER;
constexpr std::uint32_t kStart = 1u << SDL_GAMEPAD_BUTTON_START;
constexpr const char *kKeyboard = "keyboard";

struct Pad {
    SDL_Gamepad *gamepad;
    SDL_JoystickID id;
    std::uint32_t was_up = 0;      // buttons seen released: one that is down from the start (a wheel's gear) is no press
    std::uint32_t pressed = 0;     // held now, and not by a player's pad since the press began
    std::uint64_t pressed_at = 0;
};

// Every button but Guide, which wakes a controller up, the two triggers and the left stick.
std::uint32_t held(SDL_Gamepad *g) {
    if (!g) return 0;
    std::uint32_t b = 0;
    for (int i = SDL_GAMEPAD_BUTTON_SOUTH; i <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT; i++)
        if (i != SDL_GAMEPAD_BUTTON_GUIDE && SDL_GetGamepadButton(g, static_cast<SDL_GamepadButton>(i))) b |= 1u << i;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > kTriggerDown) b |= kLeftTrigger;
    if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > kTriggerDown) b |= kRightTrigger;
    int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (std::abs(x) > kStickPushed || std::abs(y) > kStickPushed) b |= 1u << 29;
    return b;
}

bool has_all(std::uint32_t held, std::uint32_t buttons) { return (held & buttons) == buttons; }

class PadPlayers {
public:
    PadPlayers() {
        seats_.arrived({.id = kKeyboard, .kind = Kind::keyboard});
        seats_.assign(kKeyboard, kFirst);
    }

    void update(std::uint64_t now) {
        drop_disconnected(now);
        end_kept_place(now);
        leave_on_held_start(now);
        if (now >= next_look_) next_look_ = now + kLookMs, look_for_new();
        if (!gamepad_of(kFirst)) {
            first_used_ = false;
            for (const Pad &pad : pads_)
                if (!seats_.player_of(key(pad.id))) {
                    give(pad.id, kFirst);
                    break;
                }
        }
        take_presses(now);
    }

    SDL_Gamepad *gamepad_of(std::size_t player) const {
        for (const Pad &pad : pads_)
            if (seats_.player_of(key(pad.id)) == player) return pad.gamepad;
        return nullptr;
    }

    int keyboard() const { return number(seats_.player_of(kKeyboard)); }

    int list(PlayerDevice *out) const {
        int n = 0;
        out[n++] = {.id = 0, .player = keyboard(), .name = "Keyboard"};
        for (const Pad &pad : pads_) {
            PlayerDevice &d = out[n++];
            d = {.id = pad.id, .player = number(seats_.player_of(key(pad.id))), .name = ""};
            const char *name = SDL_GetGamepadName(pad.gamepad);
            SDL_strlcpy(d.name, name ? name : "Controller", sizeof d.name);
        }
        return n;
    }

    bool give(SDL_JoystickID id, std::optional<std::size_t> player) {
        if (!seats_.assign(id ? key(id) : kKeyboard, player)) return false;
        changed();
        if (player == kSecond || id == 0) kept_until_ = 0, start_since_ = 0;
        if (Pad *pad = find(id)) {
            pad->was_up = pad->pressed = 0;
            rt_log("input: \"%s\" plays for %s", SDL_GetGamepadName(pad->gamepad), !player ? "nobody" : *player ? "player 2" : "player 1");
        } else
            rt_log("input: the keyboard plays for %s", !player ? "nobody" : *player ? "player 2" : "player 1");
        return true;
    }

    unsigned version() const { return version_; }

    void wait_for_second(bool waiting) { waiting_ = waiting; }

private:
    static std::string key(SDL_JoystickID id) { return std::to_string(id); }
    static int number(std::optional<std::size_t> player) { return player ? static_cast<int>(*player) : PLAYER_NOBODY; }
    void changed() { version_++; }

    Pad *find(SDL_JoystickID id) {
        for (Pad &pad : pads_)
            if (pad.id == id) return &pad;
        return nullptr;
    }

    bool taken(std::size_t player) const { return gamepad_of(player) || keyboard() == static_cast<int>(player); }

    void drop_disconnected(std::uint64_t now) {
        for (std::size_t i = pads_.size(); i-- > 0;) {
            if (SDL_GamepadConnected(pads_[i].gamepad)) continue;
            const std::string id = key(pads_[i].id);
            const auto player = seats_.player_of(id);
            if (player) rt_log("input: player %d's gamepad disconnected", static_cast<int>(*player) + 1);
            if (player == kSecond) kept_until_ = now + kKeptMs, kept_ = id;
            SDL_CloseGamepad(pads_[i].gamepad);
            pads_.erase(pads_.begin() + static_cast<std::ptrdiff_t>(i));
            seats_.left(id);
            if (player != kSecond) seats_.assign(id, std::nullopt);
            next_look_ = 0;
            changed();
        }
    }

    void end_kept_place(std::uint64_t now) {
        if (!kept_until_ || now < kept_until_) return;
        kept_until_ = 0;
        if (seats_.player_of(kept_) == kSecond) seats_.assign(kept_, std::nullopt);
    }

    void look_for_new() {
        int n = 0;
        SDL_JoystickID *ids = SDL_GetGamepads(&n);
        for (int i = 0; ids && i < n && pads_.size() < kPadsMax; i++) {
            SDL_Gamepad *g = find(ids[i]) ? nullptr : SDL_OpenGamepad(ids[i]);
            if (!g) continue;
            pads_.push_back({.gamepad = g, .id = ids[i]});
            seats_.arrived({.id = key(ids[i]), .kind = Kind::gamepad, .lasting = false});
            changed();
        }
        SDL_free(ids);
    }

    void leave_on_held_start(std::uint64_t now) {
        SDL_Gamepad *second = gamepad_of(kSecond);
        if (!(held(second) & kStart)) {
            start_since_ = 0;
            return;
        }
        if (!start_since_) start_since_ = now;
        if (now - start_since_ >= kLeaveMs) give(SDL_GetGamepadID(second), std::nullopt);
    }

    // Whose the gamepad becomes on which `pressed` went down.
    std::optional<std::size_t> player_for(std::uint32_t pressed) const {
        if (!first_used_) return kFirst;
        if (taken(kSecond)) return std::nullopt;
        if ((pressed & kStart) || kept_until_) return kSecond;
        if (waiting_) {
            const bool both = has_all(pressed, kShoulders) || has_all(pressed, kLeftTrigger | kRightTrigger);
            return both ? std::optional(kSecond) : std::nullopt;
        }
        if (held(gamepad_of(kFirst))) return std::nullopt;   // not out of the hands of someone playing
        return kFirst;
    }

    void take_presses(std::uint64_t now) {
        const std::uint32_t players = held(gamepad_of(kFirst)) | held(gamepad_of(kSecond));
        if (held(gamepad_of(kFirst))) first_used_ = true;
        for (Pad &pad : pads_) {
            if (seats_.player_of(key(pad.id))) continue;
            const std::uint32_t down = held(pad.gamepad), before = pad.pressed;
            pad.pressed = down & pad.was_up & ~players;
            pad.was_up |= ~down;
            pad.was_up &= ~(players & down);   // a player's own press, seen a second time
            if (!pad.pressed || !before) {
                pad.pressed_at = now;
                continue;
            }
            if (now - pad.pressed_at < kHeldMs) continue;
            if (const auto player = player_for(pad.pressed); player && give(pad.id, player)) {
                first_used_ = true;
                return;
            }
        }
    }

    lucent::player_devices::Seats seats_{kPlayers};
    std::vector<Pad> pads_;
    bool first_used_ = false;         // player 1 has pressed something on their gamepad
    std::uint64_t next_look_ = 0;
    std::uint64_t kept_until_ = 0;    // player 2's gamepad went: the next one used is theirs
    std::string kept_;
    std::uint64_t start_since_ = 0;   // player 2 holds Start
    std::atomic<bool> waiting_{false};   // the game asks player 2 for L + R
    unsigned version_ = 1;
};

PadPlayers g_players;

} // namespace

void pad_players_update(uint64_t now_ms) { g_players.update(now_ms); }
SDL_Gamepad *pad_player(int player) { return g_players.gamepad_of(static_cast<std::size_t>(player)); }
int keyboard_player(void) { return g_players.keyboard(); }
int player_devices(PlayerDevice out[PLAYER_DEVICES_MAX]) { return g_players.list(out); }
int player_device_give(SDL_JoystickID id, int player) {
    return g_players.give(id, player < 0 ? std::nullopt : std::optional<std::size_t>(player));
}
void pad_players_wait_for_second(int waiting) { g_players.wait_for_second(waiting != 0); }
unsigned player_devices_version(void) { return g_players.version(); }
