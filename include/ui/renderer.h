#pragma once
#include "microui.h"
#include <SDL3/SDL.h>

#define RENDERER_MAX_THUMBNAILS 256

typedef struct {
  SDL_Texture *tex;
  SDL_FRect    dst;
  SDL_Rect     clip;
  bool         has_clip;
} ThumbnailDraw;

typedef struct {
  SDL_Renderer  *sdl_renderer;
  SDL_Texture   *font_atlas; /* populated by font.c */
  ThumbnailDraw  thumbs[RENDERER_MAX_THUMBNAILS];
  int            thumb_count;
} Renderer;

/* ── lifecycle ──────────────────────────────────────────────────────────── */
Renderer *renderer_create(SDL_Renderer *sdl_renderer);
void renderer_destroy(Renderer *r);

/* ── per-frame ──────────────────────────────────────────────────────────── */
void renderer_begin(Renderer *r);
void renderer_execute_commands(Renderer *r, mu_Context *ctx);
void renderer_end(Renderer *r);

/* Queue a thumbnail texture to be drawn AFTER the microui command list runs.
   Useful because microui has no native texture-blit command. Optionally
   honor a clip rect. */
void renderer_queue_thumbnail(Renderer *r, SDL_Texture *tex,
                              SDL_FRect dst, SDL_Rect *clip);
