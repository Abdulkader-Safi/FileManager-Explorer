#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include "microui.h" /* for mu_Font typedef (void*) */
#include "ui/font.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* characters to bake: ASCII 32-127 + common Latin-1 (128-255) */
#define FIRST_CHAR 32
#define NUM_CHARS 224

struct Font {
  SDL_Texture *atlas;
  float size;
  float line_height;
  float ascent;        /* pixels from top to baseline */
  stbtt_bakedchar chars[NUM_CHARS];
};

static Font *s_active_font = NULL;

/* ── lifetime ───────────────────────────────────────────────────────────────
 */

Font *font_load(SDL_Renderer *renderer, const char *ttf_path, float size) {
  /* read TTF file */
  FILE *f = fopen(ttf_path, "rb");
  if (!f) {
    SDL_Log("font_load: cannot open %s", ttf_path);
    return NULL;
  }
  fseek(f, 0, SEEK_END);
  long file_size = ftell(f);
  fseek(f, 0, SEEK_SET);
  unsigned char *ttf_buf = (unsigned char *)malloc((size_t)file_size);
  fread(ttf_buf, 1, (size_t)file_size, f);
  fclose(f);

  /* bake font into 1-channel bitmap */
  int aw = FONT_ATLAS_W, ah = FONT_ATLAS_H;
  unsigned char *bitmap = (unsigned char *)calloc((size_t)(aw * ah), 1);

  Font *font = (Font *)calloc(1, sizeof(Font));
  font->size = size;

  int ret = stbtt_BakeFontBitmap(ttf_buf, 0, size, bitmap, aw, ah, FIRST_CHAR,
                                 NUM_CHARS, font->chars);
  free(ttf_buf);

  if (ret <= 0) {
    SDL_Log("font_load: stbtt_BakeFontBitmap failed (ret=%d) for %s", ret,
            ttf_path);
    free(bitmap);
    free(font);
    return NULL;
  }

  /* convert 1-channel to RGBA (white glyph on transparent background) */
  unsigned char *rgba = (unsigned char *)malloc((size_t)(aw * ah * 4));
  for (int i = 0; i < aw * ah; i++) {
    rgba[i * 4 + 0] = 255;
    rgba[i * 4 + 1] = 255;
    rgba[i * 4 + 2] = 255;
    rgba[i * 4 + 3] = bitmap[i]; /* alpha = coverage */
  }
  free(bitmap);

  /* RGBA32 is byte-order R,G,B,A in memory on all endianness — RGBA8888
     is word-order, which on little-endian becomes A,B,G,R in memory. */
  SDL_Texture *tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                       SDL_TEXTUREACCESS_STATIC, aw, ah);
  if (!tex) {
    SDL_Log("font_load: SDL_CreateTexture failed: %s", SDL_GetError());
    free(rgba);
    free(font);
    return NULL;
  }
  SDL_UpdateTexture(tex, NULL, rgba, aw * 4);
  SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
  free(rgba);

  font->atlas = tex;

  /* estimate line height from metrics */
  stbtt_fontinfo info;
  unsigned char *ttf_buf2 = NULL;
  {
    FILE *f2 = fopen(ttf_path, "rb");
    if (f2) {
      fseek(f2, 0, SEEK_END);
      long fs2 = ftell(f2);
      fseek(f2, 0, SEEK_SET);
      ttf_buf2 = (unsigned char *)malloc((size_t)fs2);
      fread(ttf_buf2, 1, (size_t)fs2, f2);
      fclose(f2);
      stbtt_InitFont(&info, ttf_buf2, 0);
      float scale = stbtt_ScaleForPixelHeight(&info, size);
      int ascent, descent, line_gap;
      stbtt_GetFontVMetrics(&info, &ascent, &descent, &line_gap);
      font->ascent      = (float)ascent * scale;
      font->line_height = (float)(ascent - descent + line_gap) * scale;
      free(ttf_buf2);
    } else {
      font->ascent      = size * 0.8f;
      font->line_height = size * 1.2f;
    }
  }

  return font;
}

void font_destroy(Font *f) {
  if (!f)
    return;
  if (f->atlas)
    SDL_DestroyTexture(f->atlas);
  if (s_active_font == f)
    s_active_font = NULL;
  free(f);
}

/* ── active font ────────────────────────────────────────────────────────────
 */

void font_set_active(Font *f) { s_active_font = f; }
Font *font_get_active(void) { return s_active_font; }

/* ── measurement callbacks for microui ───────────────────────────────────── */

SDL_Texture *font_get_atlas(Font *f) { return f ? f->atlas : NULL; }

int font_text_width(void *mu_f, const char *text, int len) {
  (void)mu_f;
  Font *f = s_active_font;
  if (!f || !text)
    return (int)(FONT_SIZE_UI * 0.6f * (len > 0 ? len : (int)strlen(text)));

  float x = 0.0f;
  int n = (len >= 0) ? len : (int)strlen(text);
  for (int i = 0; i < n; i++) {
    unsigned char c = (unsigned char)text[i];
    if (c < FIRST_CHAR || c >= FIRST_CHAR + NUM_CHARS) {
      x += f->size * 0.5f;
      continue;
    }
    stbtt_aligned_quad q;
    float cx = x, cy = 0;
    stbtt_GetBakedQuad(f->chars, FONT_ATLAS_W, FONT_ATLAS_H, c - FIRST_CHAR,
                       &cx, &cy, &q, 1);
    x = cx;
  }
  return (int)x;
}

int font_text_height(void *mu_f) {
  (void)mu_f;
  Font *f = s_active_font;
  if (!f)
    return (int)(FONT_SIZE_UI * 1.2f);
  return (int)f->line_height;
}

/* ── rendering ──────────────────────────────────────────────────────────────
 */

void font_draw_text(SDL_Renderer *renderer, Font *f, const char *text, float x,
                    float y, SDL_Color color) {
  if (!f || !text)
    return;
  SDL_SetTextureColorMod(f->atlas, color.r, color.g, color.b);
  SDL_SetTextureAlphaMod(f->atlas, color.a);

  /* Caller passes top-y; stb_truetype expects baseline-y, so add ascent. */
  float cx = x, cy = y + f->ascent;
  for (const char *p = text; *p; p++) {
    unsigned char c = (unsigned char)*p;
    if (c < FIRST_CHAR || c >= FIRST_CHAR + NUM_CHARS) {
      cx += f->size * 0.5f;
      continue;
    }
    stbtt_aligned_quad q;
    stbtt_GetBakedQuad(f->chars, FONT_ATLAS_W, FONT_ATLAS_H, c - FIRST_CHAR,
                       &cx, &cy, &q, 1);
    SDL_FRect src = {q.s0 * FONT_ATLAS_W, q.t0 * FONT_ATLAS_H,
                     (q.s1 - q.s0) * FONT_ATLAS_W,
                     (q.t1 - q.t0) * FONT_ATLAS_H};
    SDL_FRect dst = {q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0};
    SDL_RenderTexture(renderer, f->atlas, &src, &dst);
  }
}
