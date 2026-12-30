// Country-Box: the size the game draws its picture at, and the only place that decides it: the window's pixels (Auto) or
// the fixed Resolution (MP4_RENDER_RESOLUTION), divided by the FSR quality's factor (MP4_UPSCALER).
// Both on Auto, an integrated GPU draws at most 1080 lines and FSR scales them up: a handheld on a 4K television.
#pragma once

typedef struct { int w, h; } RenderSize;

enum { RENDER_SHAPE_16_9, RENDER_SHAPE_16_10 };
RenderSize render_size(int shape);        // any thread
unsigned render_size_version(void);       // another number whenever render_size may answer something else
void render_size_follow(void);            // at every present: takes the window's size once it has stopped changing
