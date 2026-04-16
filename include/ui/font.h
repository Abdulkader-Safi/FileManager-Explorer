#pragma once
#include <SDL3/SDL.h>
/* Do not include microui.h here — font.h is included by renderer.h which is
   included before microui in some translation units. mu_Font = void*. */

#define FONT_SIZE_UI 15.0f
#define FONT_SIZE_SMALL 12.0f
#define FONT_SIZE_MONO 13.0f
#define FONT_ATLAS_W 1024
#define FONT_ATLAS_H 1024

/* Opaque — internals (stb_truetype data) live only in font.c */
typedef struct Font Font;

/* ── lifecycle ──────────────────────────────────────────────────────────── */
Font *font_load(SDL_Renderer *renderer, const char *ttf_path, float size);
void font_destroy(Font *f);
SDL_Texture *font_get_atlas(Font *f); /* for renderer.c */

/* ── measurement (microui callback signatures: mu_Font is void*) ────────── */
int font_text_width(void *font, const char *text, int len);
int font_text_height(void *font);

/* ── rendering ──────────────────────────────────────────────────────────── */
void font_draw_text(SDL_Renderer *renderer, Font *f, const char *text, float x,
                    float y, SDL_Color color);

/* ── active font (set by renderer, read by callbacks) ───────────────────── */
void font_set_active(Font *f);
Font *font_get_active(void);
