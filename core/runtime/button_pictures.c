#include "button_pictures.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "button_pictures_art.h"
#include "cfg.h"
#include "host.h"
#include "input.h"
#include "input_map.h"

// What a place shows: an action (B_*), whose button may be bound anew, or a control that stays.
enum {
    P_DPAD = ACTION_COUNT, P_STICK, P_STICK_L, P_STICK_R, P_STICK_DOWN, P_STICK_UP, P_STICK_LEFT, P_STICK_RIGHT, P_COUNT
};

typedef struct { uint16_t x, y, w, h, what; } Place;   // both games store the bottom row first, and y counts from it
#define PLACES_MAX 32
enum { SHOWN, PRESSED, UNAVAILABLE };   // PRESSED: the frame a prompt blinks to
struct ButtonTexture {
    uint64_t hash;
    uint16_t w, h, n;
    Place at[PLACES_MAX];
    uint8_t look;
};

#define ATLAS_PLACES 31
#define ATLAS \
    {31, 1542, 103, 104, B_X}, {200, 1542, 104, 104, B_Y}, {369, 1542, 103, 104, B_B}, {539, 1542, 103, 104, B_A}, \
    {28, 1374, 106, 107, B_ZL}, {198, 1374, 106, 107, B_ZR}, {364, 1380, 108, 95, B_L}, {534, 1380, 108, 95, B_R}, \
    {31, 1208, 103, 104, B_DOWN}, {199, 1209, 103, 103, B_UP}, {367, 1209, 105, 103, B_RIGHT}, {534, 1209, 104, 103, B_LEFT}, \
    {705, 1208, 103, 104, B_PLUS}, \
    {30, 1037, 111, 110, P_STICK}, {198, 1017, 108, 148, P_STICK_DOWN}, {366, 1020, 108, 145, P_STICK_UP}, {516, 1037, 146, 107, P_STICK_RIGHT}, \
    {685, 1037, 145, 107, P_STICK_LEFT}, \
    {27, 868, 111, 109, P_STICK_L}, {198, 861, 111, 128, B_STICK_L}, {366, 867, 111, 109, P_STICK_R}, {532, 861, 111, 127, B_STICK_R}, \
    {705, 872, 103, 104, B_MINUS}, \
    {33, 704, 103, 104, B_DOWN}, {201, 704, 103, 104, B_UP}, {369, 704, 103, 104, B_LEFT}, {537, 704, 103, 104, B_RIGHT}, \
    {30, 345, 108, 148, P_STICK_DOWN}, {198, 348, 108, 145, P_STICK_UP}, {348, 365, 146, 107, P_STICK_RIGHT}, {517, 365, 145, 107, P_STICK_LEFT}
static const ButtonTexture k_textures[] = {
    // Returns HD
    {0x5d49e874b11c038dull, 69, 66, 1, {{7, 5, 55, 55, B_A}}, SHOWN},
    {0xdb6422bc395db2fcull, 69, 66, 1, {{7, 5, 55, 55, B_B}}, SHOWN},
    {0x8ae7f3a433eb2feaull, 1008, 1680, ATLAS_PLACES, {ATLAS}, SHOWN},   // atlas_buttons_complete_ok
    {0xe6acf1286d6c2324ull, 1008, 1680, ATLAS_PLACES, {ATLAS}, PRESSED},   // atlas_buttons_complete_ok_animation
    // Tropical Freeze: a texture for each picture, several copies of most
    {0x493a7bfbefbaf211ull, 64, 64, 1, {{14, 12, 37, 37, B_A}}, SHOWN},
    {0x8674c0c18b46eb3full, 64, 64, 1, {{11, 6, 44, 45, B_A}}, SHOWN},
    {0x9c2bdaf29edcb4c8ull, 64, 64, 1, {{11, 7, 43, 44, B_A}}, SHOWN},
    {0xd25ca6916766f0adull, 44, 44, 1, {{5, 3, 37, 37, B_B}}, SHOWN},
    {0x810921d48ddb6ed6ull, 64, 64, 1, {{11, 6, 44, 45, B_B}}, SHOWN},
    {0x8c8d57b000e09411ull, 64, 64, 1, {{11, 7, 44, 44, B_B}}, SHOWN},
    {0xca65fa68bcb1f47dull, 64, 64, 1, {{11, 7, 44, 44, B_X}}, SHOWN},
    {0x77290cf27ad88959ull, 64, 64, 1, {{14, 12, 36, 37, B_X}}, SHOWN},
    {0x4b8b564ae78ab6dbull, 64, 64, 1, {{11, 6, 44, 45, B_X}}, SHOWN},
    {0xd9970dad2b6a1495ull, 64, 64, 1, {{13, 12, 37, 37, B_Y}}, SHOWN},
    {0x2b1fd9c0e43b271dull, 64, 64, 1, {{11, 6, 44, 45, B_Y}}, SHOWN},
    {0xccd72bc062619036ull, 64, 64, 1, {{11, 7, 43, 44, B_Y}}, SHOWN},
    {0x42b8979749a84df1ull, 64, 64, 1, {{8, 13, 51, 36, B_L}}, SHOWN},
    {0xc3e0384f5b8c1c1eull, 64, 64, 1, {{7, 12, 49, 37, B_L}}, SHOWN},
    {0x2584ef8730e63e75ull, 64, 64, 1, {{6, 7, 55, 44, B_L}}, SHOWN},
    {0xe2d9424a0227dcb4ull, 64, 64, 1, {{12, 12, 41, 38, B_L}}, SHOWN},
    {0xc5d7c9c780c9e441ull, 72, 72, 1, {{17, 19, 39, 34, B_L}}, SHOWN},
    {0x85d99415d77dcfa0ull, 128, 64, 1, {{32, 13, 66, 35, B_L}}, SHOWN},
    {0x376ec40574b2d35aull, 128, 64, 1, {{33, 13, 65, 35, B_L}}, SHOWN},
    {0xff3d7dfd2ed57276ull, 64, 64, 1, {{12, 12, 41, 38, B_R}}, SHOWN},
    {0x9511cf717a9498c5ull, 64, 64, 1, {{6, 7, 54, 44, B_R}}, SHOWN},
    {0x0c1f6413c790ec36ull, 64, 64, 1, {{8, 13, 51, 36, B_R}}, SHOWN},
    {0x85a6d17b9e298612ull, 64, 64, 1, {{8, 12, 48, 37, B_R}}, SHOWN},
    {0x2c03972b0438dd0dull, 72, 72, 1, {{17, 19, 39, 34, B_R}}, SHOWN},
    {0xaf5238d28bf39a5eull, 128, 64, 1, {{30, 13, 70, 35, B_R}}, SHOWN},
    {0xaa573a30c09d6aafull, 128, 64, 1, {{32, 13, 66, 35, B_R}}, SHOWN},
    {0x0039523159f7a4f8ull, 44, 56, 1, {{9, 7, 28, 42, B_ZL}}, SHOWN},
    {0x9840924e18b82436ull, 64, 64, 1, {{12, 13, 41, 38, B_ZL}}, SHOWN},
    {0x8be2189404f6aafcull, 64, 64, 1, {{12, 10, 41, 41, B_ZL}}, SHOWN},
    {0x23e782d0e6d76522ull, 64, 64, 1, {{8, 8, 51, 44, B_ZL}}, SHOWN},
    {0x11e79e8e315fd979ull, 64, 64, 1, {{16, 5, 35, 50, B_ZL}}, SHOWN},
    {0x6cac5ea11c67629full, 72, 72, 1, {{16, 17, 39, 38, B_ZL}}, SHOWN},
    {0xe72ecf0cacbbe542ull, 44, 56, 1, {{9, 7, 28, 42, B_ZR}}, SHOWN},
    {0x6b4089132fa5c295ull, 64, 64, 1, {{12, 10, 41, 42, B_ZR}}, SHOWN},
    {0x527895fbe458febfull, 64, 64, 1, {{16, 5, 35, 50, B_ZR}}, SHOWN},
    {0xcfe6f1df767e64a8ull, 64, 64, 1, {{12, 13, 41, 38, B_ZR}}, SHOWN},
    {0x5de06f2542965e2dull, 64, 64, 1, {{8, 8, 51, 44, B_ZR}}, SHOWN},
    {0x9257c6662c8ad424ull, 72, 72, 1, {{16, 17, 39, 38, B_ZR}}, SHOWN},
    {0xc24b9198c664c6b9ull, 44, 44, 1, {{4, 3, 38, 37, B_PLUS}}, SHOWN},
    {0x01fce4c77f50de07ull, 64, 64, 1, {{12, 10, 41, 42, B_PLUS}}, SHOWN},
    {0x45351136214a6a25ull, 64, 64, 1, {{11, 7, 44, 44, B_PLUS}}, SHOWN},
    {0xa1fdd150a9501077ull, 72, 72, 1, {{19, 21, 33, 32, B_PLUS}}, SHOWN},
    {0xd271892a2aed551aull, 72, 72, 1, {{16, 17, 39, 38, B_PLUS}}, SHOWN},
    {0x73db44599e90814aull, 44, 44, 1, {{5, 3, 37, 37, B_MINUS}}, SHOWN},
    {0xb3004537e777591eull, 64, 64, 1, {{12, 10, 41, 41, B_MINUS}}, SHOWN},
    {0xddf7328f858a685eull, 64, 64, 1, {{11, 7, 44, 44, B_MINUS}}, SHOWN},
    {0xc3ffd91cd53845d0ull, 72, 72, 1, {{16, 17, 39, 38, B_MINUS}}, SHOWN},
    {0x7175bdb6e4c7599aull, 64, 64, 1, {{15, 22, 35, 17, B_MINUS}}, SHOWN},
    {0x25fc7d0fc390bbdcull, 72, 72, 1, {{19, 20, 33, 33, B_MINUS}}, SHOWN},
    {0x2f18ed2ad0a178a5ull, 64, 64, 1, {{11, 10, 41, 42, B_UP}}, SHOWN},
    {0xc0abc33a1b8d112full, 64, 64, 1, {{13, 11, 40, 40, B_UP}}, SHOWN},
    {0x6588997d90bf7c4full, 64, 64, 1, {{13, 11, 40, 40, B_UP}}, SHOWN},
    {0x802d9377be6bb62dull, 72, 72, 1, {{16, 17, 38, 38, B_UP}}, SHOWN},
    {0x1c21ad5e12931cb3ull, 72, 72, 1, {{17, 17, 38, 38, B_UP}}, SHOWN},
    {0x20f1d511c94a8bb7ull, 72, 72, 1, {{18, 17, 37, 38, B_UP}}, SHOWN},
    {0x50b6dbfdb8a6099eull, 64, 64, 1, {{13, 11, 40, 40, B_DOWN}}, SHOWN},
    {0x6bfe423b7ec78560ull, 64, 64, 1, {{13, 11, 40, 40, B_DOWN}}, SHOWN},
    {0xf4cc5a491a175ce1ull, 64, 64, 1, {{11, 11, 41, 40, B_DOWN}}, SHOWN},
    {0x4d2c7f282d22aa1bull, 72, 72, 1, {{16, 17, 39, 38, B_DOWN}}, SHOWN},
    {0xe1c39688e6838a03ull, 72, 72, 1, {{18, 16, 37, 38, B_DOWN}}, SHOWN},
    {0xd9593d43c78221e6ull, 72, 72, 1, {{17, 17, 38, 38, B_DOWN}}, SHOWN},
    {0xeeb08383e024913full, 64, 64, 1, {{13, 11, 40, 40, B_LEFT}}, SHOWN},
    {0x2aa892dcbc0ed04full, 64, 64, 1, {{11, 10, 42, 41, B_LEFT}}, SHOWN},
    {0x78c1c9076ec11149ull, 64, 64, 1, {{13, 11, 40, 40, B_LEFT}}, SHOWN},
    {0x316b7fce0a4a62e4ull, 72, 72, 1, {{16, 17, 39, 38, B_LEFT}}, SHOWN},
    {0xb191a6ce241d7e89ull, 72, 72, 1, {{16, 17, 39, 37, B_LEFT}}, SHOWN},
    {0x4e90d16c433496f0ull, 72, 72, 1, {{17, 17, 38, 38, B_LEFT}}, SHOWN},
    {0x8569b6247ab13a14ull, 64, 64, 1, {{13, 11, 40, 40, B_RIGHT}}, SHOWN},
    {0xc5bdf06a8d8fffcaull, 64, 64, 1, {{13, 11, 40, 40, B_RIGHT}}, SHOWN},
    {0x011b4601b64ffe8dull, 64, 64, 1, {{12, 10, 41, 42, B_RIGHT}}, SHOWN},
    {0xf183258d09844053ull, 72, 72, 1, {{17, 17, 38, 38, B_RIGHT}}, SHOWN},
    {0x2e68a7b6c506f0d0ull, 72, 72, 1, {{17, 17, 39, 38, B_RIGHT}}, SHOWN},
    {0x90a554c746bac1b3ull, 72, 72, 1, {{18, 17, 39, 37, B_RIGHT}}, SHOWN},
    {0xcb63d0060a5c7b9eull, 64, 64, 1, {{12, 10, 41, 41, P_DPAD}}, SHOWN},
    {0x8d5ee4e69b1a621aull, 64, 64, 1, {{15, 14, 35, 35, P_DPAD}}, SHOWN},
    {0x534d17d21f8ab77dull, 64, 64, 1, {{12, 11, 40, 40, P_DPAD}}, SHOWN},
    {0x1ada7946c87167c3ull, 64, 64, 1, {{13, 11, 40, 40, P_DPAD}}, SHOWN},
    {0x485f8ab3c4bf42adull, 64, 64, 1, {{11, 6, 46, 47, P_DPAD}}, SHOWN},
    {0xea8e4a497e651d34ull, 64, 64, 1, {{13, 11, 40, 40, P_DPAD}}, SHOWN},
    {0xe43a1688956127d5ull, 72, 72, 1, {{17, 17, 38, 38, P_DPAD}}, SHOWN},
    {0xe05b049371fd778eull, 72, 72, 1, {{17, 16, 39, 38, P_DPAD}}, SHOWN},
    {0x6d1694ea37570297ull, 72, 72, 1, {{17, 18, 37, 37, P_DPAD}}, SHOWN},
    {0x762bda86b228bedbull, 64, 64, 1, {{11, 6, 46, 47, P_STICK}}, SHOWN},
    {0x74ed10b927a9aebfull, 64, 64, 1, {{12, 11, 41, 40, P_STICK}}, SHOWN},
    {0xf4f213d1150f9a7bull, 64, 64, 1, {{11, 10, 43, 43, P_STICK}}, SHOWN},
    {0xa50c49cc8cccd528ull, 64, 64, 1, {{9, 8, 47, 47, P_STICK}}, SHOWN},
    {0xde318d081bc8b0ccull, 72, 72, 1, {{16, 17, 40, 39, P_STICK}}, SHOWN},
    {0x4f6aa2bf6ad2fc05ull, 64, 64, 1, {{11, 10, 43, 43, P_STICK_L}}, SHOWN},
    {0xde4ec56504041e89ull, 64, 64, 1, {{4, 6, 56, 49, P_STICK_L}}, SHOWN},
    {0xbd5f99657e8a7983ull, 72, 72, 1, {{16, 17, 40, 39, P_STICK_L}}, SHOWN},
    {0x81f9279e6f0c5365ull, 72, 72, 1, {{16, 17, 40, 39, P_STICK_R}}, SHOWN},
    {0x8e8590cc9d0e0777ull, 64, 64, 1, {{15, 13, 36, 37, B_X}}, PRESSED},
    {0xea872380b3d59e2aull, 64, 64, 1, {{14, 13, 37, 37, B_Y}}, PRESSED},
    {0x00d5c8b30dba7e6cull, 64, 64, 1, {{15, 13, 37, 35, B_A}}, PRESSED},
    {0xc3cc40abfe42a0b6ull, 44, 56, 1, {{9, 7, 28, 41, B_ZL}}, PRESSED},
    {0x9f58572090449ed0ull, 64, 64, 1, {{12, 12, 41, 38, B_ZL}}, PRESSED},
    {0xd8e51e2e5a6cd2d6ull, 72, 72, 1, {{16, 17, 39, 38, B_ZL}}, PRESSED},
    {0x2899b79a846335ecull, 44, 56, 1, {{9, 7, 28, 41, B_ZR}}, PRESSED},
    {0xb1b0255487944b77ull, 64, 64, 1, {{12, 12, 41, 38, B_ZR}}, PRESSED},
    {0x0aa13d7699f9ae1bull, 72, 72, 1, {{16, 17, 39, 38, B_ZR}}, PRESSED},
    {0xa83e22cb951c3f05ull, 64, 64, 1, {{8, 13, 49, 37, B_L}}, PRESSED},
    {0x73043708e44bc9e6ull, 64, 64, 1, {{7, 13, 51, 36, B_L}}, PRESSED},
    {0x0f69cb18d98f679eull, 72, 72, 1, {{17, 19, 39, 34, B_L}}, PRESSED},
    {0xa1ba71683df57b8full, 64, 64, 1, {{8, 13, 51, 36, B_R}}, PRESSED},
    {0x1793856edcd94747ull, 64, 64, 1, {{9, 13, 48, 37, B_R}}, PRESSED},
    {0xbc5d2ef2821cf668ull, 72, 72, 1, {{17, 19, 39, 34, B_R}}, PRESSED},
    {0x3c8da687b5e27305ull, 72, 72, 1, {{16, 17, 39, 38, B_PLUS}}, PRESSED},
    {0xde3823aef01d286dull, 72, 72, 1, {{19, 21, 33, 32, B_PLUS}}, PRESSED},
    {0x3f1f4e63298a5e06ull, 72, 72, 1, {{19, 20, 33, 33, B_MINUS}}, PRESSED},
    {0x8a8baa252730738bull, 72, 72, 1, {{16, 17, 39, 38, B_MINUS}}, PRESSED},
    {0xbe369b86871914a8ull, 72, 72, 1, {{16, 17, 38, 38, B_UP}}, PRESSED},
    {0xd6cffb934d1465b6ull, 72, 72, 1, {{16, 17, 38, 38, B_DOWN}}, PRESSED},
    {0x351d1cf078266643ull, 72, 72, 1, {{16, 17, 39, 38, B_LEFT}}, PRESSED},
    {0x540e1f30d9d8281cull, 72, 72, 1, {{17, 17, 39, 38, B_RIGHT}}, PRESSED},
    {0xfa6d1542cf56694cull, 64, 64, 1, {{13, 12, 38, 38, B_A}}, UNAVAILABLE},
    {0xd65fbaf214577150ull, 64, 64, 1, {{13, 12, 39, 38, B_A}}, UNAVAILABLE},
    {0xd1b35f562fe5c073ull, 44, 44, 1, {{4, 3, 38, 38, B_B}}, UNAVAILABLE},
    {0x919c3c278729aa54ull, 44, 44, 1, {{4, 3, 39, 38, B_B}}, UNAVAILABLE},
    {0x972441b1111c1c50ull, 44, 44, 1, {{4, 3, 39, 38, B_PLUS}}, UNAVAILABLE},
    {0xeca9c65ee8054597ull, 44, 44, 1, {{4, 3, 38, 38, B_PLUS}}, UNAVAILABLE},
    {0x1e88fab66bb76d0dull, 44, 44, 1, {{4, 3, 38, 38, B_MINUS}}, UNAVAILABLE},
    {0x761e023640d8ecaaull, 44, 44, 1, {{4, 3, 39, 38, B_MINUS}}, UNAVAILABLE},
    {0xde61bd2520ad5598ull, 128, 128, 2, {{6, 45, 41, 41, B_Y}, {80, 45, 41, 41, B_X}}, PRESSED},
    {0x2587da86b1f9a259ull, 128, 128, 2, {{6, 45, 41, 41, B_Y}, {80, 45, 41, 41, B_X}}, SHOWN},
};
#define TEXTURES (int)(sizeof k_textures / sizeof k_textures[0])

int button_pictures_shape(uint32_t w, uint32_t h, uint32_t levels, int block_bytes, int block_w) {
    if (levels != 1) return 0;
    if (block_bytes == 4 && block_w == 1) return w == 69 && h == 66;
    if (block_bytes != 16) return 0;
    return (block_w == 4 && w == 1008 && h == 1680) || (block_w == 5 && w >= 44 && w <= 128 && h >= 44 && h <= 128);
}

// FNV-1a over 64-bit words, the last one filled up with zeros.
static uint64_t hash(const uint8_t *p, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; i += 8) {
        uint64_t w = 0;
        memcpy(&w, p + i, n - i < 8 ? n - i : 8);
        h = (h ^ w) * 0x100000001b3ull;
    }
    return h;
}

const ButtonTexture *button_pictures_find(uint32_t w, uint32_t h, const uint8_t *blocks, size_t bytes) {
    uint64_t id = hash(blocks, bytes);
    for (int i = 0; i < TEXTURES; i++)
        if (k_textures[i].hash == id && k_textures[i].w == w && k_textures[i].h == h) return &k_textures[i];
    return NULL;
}

// ---- which picture each place shows
static int8_t g_art[P_COUNT];   // set * ART_COUNT + ART_*; -1: the game's own
static uint32_t g_gen = 1;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static int art_of_pad(int pad) {
    static const uint8_t art[PAD_COUNT] = {
        [PAD_SOUTH] = ART_FACE_A + 1, [PAD_EAST] = ART_FACE_B + 1, [PAD_WEST] = ART_FACE_X + 1, [PAD_NORTH] = ART_FACE_Y + 1,
        [PAD_L] = ART_LB + 1, [PAD_R] = ART_RB + 1, [PAD_ZL] = ART_LT + 1, [PAD_ZR] = ART_RT + 1,
        [PAD_START] = ART_MENU + 1, [PAD_BACK] = ART_VIEW + 1, [PAD_LSTICK] = ART_LS + 1, [PAD_RSTICK] = ART_RS + 1,
        [PAD_DPAD_LEFT] = ART_DPAD_LEFT + 1, [PAD_DPAD_UP] = ART_DPAD_UP + 1,
        [PAD_DPAD_RIGHT] = ART_DPAD_RIGHT + 1, [PAD_DPAD_DOWN] = ART_DPAD_DOWN + 1,
    };
    return pad > PAD_NONE && pad < PAD_COUNT ? art[pad] - 1 : -1;
}

static int set_wanted(int connected) {
    const char *choice = cfg_value("MP4_BUTTON_PICTURES");
    if (!strcmp(choice, "xbox")) return ART_XBOX;
    if (!strcmp(choice, "playstation")) return ART_PLAYSTATION;
    int label = connected && strcmp(choice, "nintendo") ? input_pad_label(PAD_SOUTH) : PAD_LABEL_NONE;
    return label == PAD_LABEL_A ? ART_XBOX : label == PAD_LABEL_CROSS ? ART_PLAYSTATION : -1;
}

static void pick(int8_t art[P_COUNT]) {
    static const int8_t fixed[P_COUNT - ACTION_COUNT] = {ART_DPAD, ART_STICK, ART_STICK_L, ART_STICK_R,
                                                         ART_LS_DOWN, ART_LS_UP, ART_LS_LEFT, ART_LS_RIGHT};
    int layout = input_pad_layout(), set = set_wanted(layout >= 0);
    memset(art, -1, P_COUNT);
    if (set < 0) return;
    if (layout < 0) layout = PAD_LAYOUT_XBOX;
    for (int a = 0; a < B_SL_LEFT; a++) {
        uint8_t pads[INPUT_PAD_BINDING_MAX];
        if (input_map_pads_of(&input_map, a, layout, pads, INPUT_PAD_BINDING_MAX) > 0) art[a] = (int8_t)art_of_pad(pads[0]);
    }
    memcpy(art + ACTION_COUNT, fixed, sizeof fixed);
    for (int i = 0; i < P_COUNT; i++)
        if (art[i] >= 0) art[i] = (int8_t)(art[i] + set * ART_COUNT);
}

void button_pictures_follow(void) {
    int8_t art[P_COUNT];
    pick(art);
    pthread_mutex_lock(&g_lock);
    static int known;
    if (!known || memcmp(art, g_art, sizeof art)) {
        rt_log("button pictures: %s", art[P_DPAD] < 0 ? "the game's" : art[P_DPAD] < ART_COUNT ? "Xbox" : "PlayStation");
        memcpy(g_art, art, sizeof art);
        known = 1;
        __atomic_add_fetch(&g_gen, 1, __ATOMIC_RELEASE);
    }
    pthread_mutex_unlock(&g_lock);
}

uint32_t button_pictures_gen(void) { return __atomic_load_n(&g_gen, __ATOMIC_ACQUIRE); }

// ---- drawing
static const uint8_t *art_pixels(int a) {
    static uint8_t *all;
    static size_t start[ART_SETS * ART_COUNT];
    if (!all) {   // under g_lock
        uLongf n = ART_BYTES;
        all = malloc(ART_BYTES);
        if (!all || uncompress(all, &n, art_packed, sizeof art_packed) != Z_OK || n != ART_BYTES) rt_fatal("button pictures: bad art");
        for (int i = 1; i < ART_SETS * ART_COUNT; i++) start[i] = start[i - 1] + (size_t)art_size[i - 1].w * art_size[i - 1].h * 4;
    }
    return all + start[a];
}

// The mean of the source under one target pixel, weighted by alpha: px gets r, g, b, a.
static void sample(const uint8_t *src, int sw, int sh, double x0, double y0, double x1, double y1, uint8_t px[4]) {
    double sum[4] = {0}, area = 0;
    for (int y = (int)y0; y < sh && y < y1; y++)
        for (int x = (int)x0; x < sw && x < x1; x++) {
            double wx = (x + 1 < x1 ? x + 1 : x1) - (x > x0 ? x : x0), wy = (y + 1 < y1 ? y + 1 : y1) - (y > y0 ? y : y0);
            const uint8_t *s = src + ((size_t)y * (size_t)sw + (size_t)x) * 4;
            double w = wx * wy, wa = w * s[3];
            sum[0] += wa * s[0], sum[1] += wa * s[1], sum[2] += wa * s[2], sum[3] += wa;
            area += w;
        }
    for (int i = 0; i < 3; i++) px[i] = sum[3] > 0 ? (uint8_t)(sum[i] / sum[3] + 0.5) : 0;
    px[3] = area > 0 ? (uint8_t)(sum[3] / area + 0.5) : 0;
}

#define EDGE 6   // what the game's picture may have around the place (its shadow)

static void draw(const ButtonTexture *t, const Place *p, int a, uint8_t *rgba) {
    int sw = art_size[a].w, sh = art_size[a].h;
    double k = (double)p->w / sw < (double)p->h / sh ? (double)p->w / sw : (double)p->h / sh;
    if (t->look == PRESSED) k *= 0.88;
    int w = (int)(sw * k + 0.5), h = (int)(sh * k + 0.5);
    int left = p->x + (p->w - w) / 2, low = p->y + (p->h - h) / 2;
    const uint8_t *src = art_pixels(a);
    for (int y = p->y - EDGE; y < p->y + p->h + EDGE; y++)
        for (int x = p->x - EDGE; x < p->x + p->w + EDGE; x++)
            if (x >= 0 && y >= 0 && x < t->w && y < t->h) rgba[((size_t)y * t->w + (size_t)x) * 4 + 3] = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint8_t *px = rgba + ((size_t)(low + h - 1 - y) * t->w + (size_t)(left + x)) * 4;
            sample(src, sw, sh, x / k, y / k, (x + 1) / k, (y + 1) / k, px);
            if (t->look == UNAVAILABLE) px[3] = (uint8_t)(px[3] * 2 / 5);
        }
}

void button_pictures_draw(const ButtonTexture *t, uint8_t *rgba) {
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < t->n; i++)
        if (g_art[t->at[i].what] >= 0) draw(t, &t->at[i], g_art[t->at[i].what], rgba);
    pthread_mutex_unlock(&g_lock);
}
