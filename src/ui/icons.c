#define STB_IMAGE_IMPLEMENTATION
#include "ui/icons.h"
#include "core/utils.h"
#include "stb_image.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ── extension → icon type ─────────────────────────────────────────────── */

IconType icons_for_path(const char *path, bool is_dir) {
  if (is_dir)
    return ICON_FOLDER;
  const char *dot = strrchr(path, '.');
  if (!dot)
    return ICON_FILE;

  char ext[16];
  int j = 0;
  for (int i = 1; dot[i] && j < (int)sizeof(ext) - 1; i++)
    ext[j++] = (char)tolower((unsigned char)dot[i]);
  ext[j] = '\0';

  if (!strcmp(ext, "png") || !strcmp(ext, "jpg") || !strcmp(ext, "jpeg") ||
      !strcmp(ext, "gif") || !strcmp(ext, "webp") || !strcmp(ext, "bmp") ||
      !strcmp(ext, "heic") || !strcmp(ext, "tiff"))
    return ICON_IMAGE;

  if (!strcmp(ext, "mp4") || !strcmp(ext, "mov") || !strcmp(ext, "mkv") ||
      !strcmp(ext, "avi") || !strcmp(ext, "webm"))
    return ICON_VIDEO;

  if (!strcmp(ext, "mp3") || !strcmp(ext, "wav") || !strcmp(ext, "flac") ||
      !strcmp(ext, "m4a") || !strcmp(ext, "ogg"))
    return ICON_AUDIO;

  if (!strcmp(ext, "zip") || !strcmp(ext, "tar") || !strcmp(ext, "gz") ||
      !strcmp(ext, "bz2") || !strcmp(ext, "7z") || !strcmp(ext, "rar"))
    return ICON_ARCHIVE;

  if (!strcmp(ext, "c") || !strcmp(ext, "h") || !strcmp(ext, "cpp") ||
      !strcmp(ext, "py") || !strcmp(ext, "js") || !strcmp(ext, "ts") ||
      !strcmp(ext, "rs") || !strcmp(ext, "go") || !strcmp(ext, "html") ||
      !strcmp(ext, "css") || !strcmp(ext, "json") || !strcmp(ext, "yaml") ||
      !strcmp(ext, "md") || !strcmp(ext, "sh"))
    return ICON_CODE;

  if (!strcmp(ext, "pdf"))
    return ICON_PDF;

  return ICON_FILE;
}

/* ── vector icon drawing (uses microui rect primitives) ────────────────── */

void icon_draw(mu_Context *ctx, IconType type, mu_Rect rect, mu_Color tint) {
  int s = (rect.w < rect.h ? rect.w : rect.h);
  int x = rect.x + (rect.w - s) / 2;
  int y = rect.y + (rect.h - s) / 2;

/* unit grid: divide s by 16 for proportions */
#define U(n) ((n) * s / 16)

  switch (type) {

  case ICON_FOLDER: {
    /* tab on top */
    mu_draw_rect(ctx, (mu_Rect){x + U(1), y + U(3), U(6), U(2)}, tint);
    /* main body */
    mu_draw_rect(ctx, (mu_Rect){x + U(1), y + U(4), U(14), U(9)}, tint);
    break;
  }

  case ICON_IMAGE: {
    /* outline */
    mu_draw_rect(ctx, (mu_Rect){x + U(2), y + U(3), U(12), U(10)}, tint);
    /* "highlight" inner = subtler */
    mu_Color inner = {tint.r, tint.g, tint.b, (Uint8)(tint.a * 2 / 3)};
    mu_draw_rect(ctx, (mu_Rect){x + U(3), y + U(4), U(10), U(7)}, inner);
    /* "sun" dot */
    mu_draw_rect(ctx, (mu_Rect){x + U(11), y + U(5), U(2), U(2)}, tint);
    break;
  }

  case ICON_VIDEO: {
    mu_draw_rect(ctx, (mu_Rect){x + U(2), y + U(4), U(12), U(8)}, tint);
    /* play triangle approximated by 3 stacked rects */
    mu_Color hi = {255, 255, 255, tint.a};
    mu_draw_rect(ctx, (mu_Rect){x + U(7), y + U(6), U(3), U(4)}, hi);
    break;
  }

  case ICON_AUDIO: {
    mu_draw_rect(ctx, (mu_Rect){x + U(6), y + U(2), U(2), U(10)}, tint);
    mu_draw_rect(ctx, (mu_Rect){x + U(4), y + U(10), U(4), U(3)}, tint);
    break;
  }

  case ICON_ARCHIVE: {
    mu_draw_rect(ctx, (mu_Rect){x + U(2), y + U(3), U(12), U(10)}, tint);
    mu_draw_rect(ctx, (mu_Rect){x + U(7), y + U(3), U(2), U(10)},
                 (mu_Color){0, 0, 0, tint.a / 2});
    break;
  }

  case ICON_CODE: {
    mu_draw_rect(ctx, (mu_Rect){x + U(2), y + U(3), U(12), U(10)}, tint);
    /* "<>" approximated by chevrons of inverse */
    mu_Color hi = {255, 255, 255, tint.a};
    mu_draw_rect(ctx, (mu_Rect){x + U(4), y + U(7), U(2), U(2)}, hi);
    mu_draw_rect(ctx, (mu_Rect){x + U(10), y + U(7), U(2), U(2)}, hi);
    break;
  }

  case ICON_PDF: {
    mu_draw_rect(ctx, (mu_Rect){x + U(2), y + U(3), U(12), U(10)}, tint);
    mu_Color hi = {230, 230, 230, tint.a};
    mu_draw_rect(ctx, (mu_Rect){x + U(4), y + U(5), U(8), U(1)}, hi);
    mu_draw_rect(ctx, (mu_Rect){x + U(4), y + U(7), U(8), U(1)}, hi);
    mu_draw_rect(ctx, (mu_Rect){x + U(4), y + U(9), U(5), U(1)}, hi);
    break;
  }

  case ICON_SEARCH: {
    /* magnifier circle (square approx) */
    mu_draw_rect(ctx, (mu_Rect){x + U(3), y + U(3), U(8), U(8)}, tint);
    /* handle */
    mu_draw_rect(ctx, (mu_Rect){x + U(10), y + U(10), U(4), U(2)}, tint);
    break;
  }

  case ICON_LIST_VIEW: {
    for (int i = 0; i < 3; i++) {
      mu_draw_rect(ctx, (mu_Rect){x + U(3), y + U(3 + i * 4), U(2), U(2)},
                   tint);
      mu_draw_rect(ctx, (mu_Rect){x + U(6), y + U(4 + i * 4), U(7), U(1)},
                   tint);
    }
    break;
  }

  case ICON_GRID_VIEW: {
    for (int r = 0; r < 2; r++)
      for (int c = 0; c < 2; c++)
        mu_draw_rect(ctx,
                     (mu_Rect){x + U(3 + c * 6), y + U(3 + r * 6), U(4), U(4)},
                     tint);
    break;
  }

  case ICON_FILE:
  default: {
    /* generic file with corner fold */
    mu_draw_rect(ctx, (mu_Rect){x + U(3), y + U(2), U(8), U(12)}, tint);
    mu_Color fold = {tint.r, tint.g, tint.b, (Uint8)(tint.a / 2)};
    mu_draw_rect(ctx, (mu_Rect){x + U(9), y + U(2), U(2), U(2)}, fold);
    break;
  }
  }
#undef U
}

/* ── Thumbnail cache ───────────────────────────────────────────────────── */

#define THUMB_CACHE_MAX 64

typedef struct {
  char path[4096];
  SDL_Texture *tex;
  int w, h;
  int last_used;
} ThumbEntry;

static ThumbEntry s_cache[THUMB_CACHE_MAX];
static int s_clock = 0;

void icons_init(SDL_Renderer *renderer) {
  (void)renderer;
  memset(s_cache, 0, sizeof(s_cache));
  s_clock = 0;
}

void icons_shutdown(void) {
  for (int i = 0; i < THUMB_CACHE_MAX; i++) {
    if (s_cache[i].tex) {
      SDL_DestroyTexture(s_cache[i].tex);
      s_cache[i].tex = NULL;
    }
  }
}

static int find_or_evict_slot(void) {
  int oldest = 0;
  int oldest_age = s_cache[0].last_used;
  for (int i = 1; i < THUMB_CACHE_MAX; i++) {
    if (!s_cache[i].tex)
      return i; /* free slot */
    if (s_cache[i].last_used < oldest_age) {
      oldest_age = s_cache[i].last_used;
      oldest = i;
    }
  }
  if (s_cache[oldest].tex) {
    SDL_DestroyTexture(s_cache[oldest].tex);
    s_cache[oldest].tex = NULL;
  }
  return oldest;
}

SDL_Texture *icons_get_thumbnail(SDL_Renderer *renderer, const char *path,
                                 int max_size) {
  s_clock++;

  /* lookup */
  for (int i = 0; i < THUMB_CACHE_MAX; i++) {
    if (s_cache[i].tex && strcmp(s_cache[i].path, path) == 0) {
      s_cache[i].last_used = s_clock;
      return s_cache[i].tex;
    }
  }

  /* load via stb_image */
  int w, h, ch;
  unsigned char *pixels = stbi_load(path, &w, &h, &ch, 4);
  if (!pixels)
    return NULL;

  /* downscale if too big — simple box-ish via integer step (not pretty
     but cheap; fine for thumbnails).  */
  int dst_w = w, dst_h = h;
  if (w > max_size || h > max_size) {
    float ratio = (float)max_size / (float)(w > h ? w : h);
    dst_w = (int)((float)w * ratio);
    dst_h = (int)((float)h * ratio);
    if (dst_w < 1)
      dst_w = 1;
    if (dst_h < 1)
      dst_h = 1;
  }

  unsigned char *small = (unsigned char *)malloc((size_t)(dst_w * dst_h * 4));
  for (int y = 0; y < dst_h; y++) {
    int sy = y * h / dst_h;
    for (int x = 0; x < dst_w; x++) {
      int sx = x * w / dst_w;
      const unsigned char *sp = &pixels[(sy * w + sx) * 4];
      unsigned char *dp = &small[(y * dst_w + x) * 4];
      dp[0] = sp[0];
      dp[1] = sp[1];
      dp[2] = sp[2];
      dp[3] = sp[3];
    }
  }
  stbi_image_free(pixels);

  SDL_Texture *tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STATIC, dst_w, dst_h);
  if (!tex) {
    free(small);
    return NULL;
  }
  SDL_UpdateTexture(tex, NULL, small, dst_w * 4);
  SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
  free(small);

  int slot = find_or_evict_slot();
  strncpy(s_cache[slot].path, path, sizeof(s_cache[slot].path) - 1);
  s_cache[slot].path[sizeof(s_cache[slot].path) - 1] = '\0';
  s_cache[slot].tex = tex;
  s_cache[slot].w = dst_w;
  s_cache[slot].h = dst_h;
  s_cache[slot].last_used = s_clock;
  return tex;
}

void icon_draw_thumbnail(SDL_Renderer *renderer, mu_Context *ctx,
                         const char *path, IconType fallback, mu_Rect rect,
                         mu_Color tint) {
  /* Try to load as image; if it works we'll defer the blit to the renderer
     via a dedicated draw path... but microui's command list doesn't have
     a "blit texture" command. So we draw directly using SDL_Renderer here.
     This bypasses the microui command list — only safe when we know the
     drawing order is compatible (called from app_draw after mu_end). */
  (void)tint;
  (void)renderer;
  /* For now, just draw the icon glyph. Real blit is wired in renderer.c. */
  icon_draw(ctx, fallback, rect, tint);
}
