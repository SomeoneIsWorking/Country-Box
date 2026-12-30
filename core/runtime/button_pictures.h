// The button pictures in the games' textures: with a gamepad that carries Xbox labels they become that pad's own, for the
// button each action is bound to. The games' textures are recognised by their content; nothing of them ships.
//
//   CB_BUTTON_PICTURES=xbox   as with an Xbox pad, whatever is connected
//   CB_BUTTON_PICTURES=game   leaves the games' pictures
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct ButtonTexture ButtonTexture;

// Whether a texture of this size and block size may hold button pictures.
int button_pictures_shape(uint32_t w, uint32_t h, uint32_t levels, int block_bytes, int block_w);
// The texture whose top level this is (rows of blocks without gaps); NULL when it is none of them.
const ButtonTexture *button_pictures_find(uint32_t w, uint32_t h, const uint8_t *blocks, size_t bytes);
// Draws the pictures over the decoded RGBA texels of t, as input_* says now.
void button_pictures_draw(const ButtonTexture *t, uint8_t *rgba);
// Changes when the pictures do: another pad, layout or binding.
uint32_t button_pictures_gen(void);
void button_pictures_follow(void);   // once a frame
