#pragma once
#include "microui.h"
#include <SDL3/SDL.h>

typedef enum {
  ICON_FOLDER = 0,
  ICON_FILE,
  ICON_IMAGE,
  ICON_VIDEO,
  ICON_AUDIO,
  ICON_ARCHIVE,
  ICON_CODE,
  ICON_PDF,
  ICON_SEARCH,
  ICON_LIST_VIEW,
  ICON_GRID_VIEW,
} IconType;

void icons_init(SDL_Renderer *renderer);
void icons_shutdown(void);

/* Pick the right glyph for a file based on extension. */
IconType icons_for_path(const char *path, bool is_dir);

/* Vector-style draw — uses microui's draw command queue. */
void icon_draw(mu_Context *ctx, IconType type, mu_Rect rect, mu_Color tint);

/* Load and cache a file's actual image as a thumbnail texture (PNG/JPG/etc).
   Returns the cached SDL_Texture* on success, NULL otherwise.
   Thumbnails are LRU-cached up to ~64 entries. */
SDL_Texture *icons_get_thumbnail(SDL_Renderer *renderer, const char *path,
                                 int max_size);

/* Draw a thumbnail (or fall back to the file icon) for the given file. */
void icon_draw_thumbnail(SDL_Renderer *renderer, mu_Context *ctx,
                         const char *path, IconType fallback, mu_Rect rect,
                         mu_Color tint);
