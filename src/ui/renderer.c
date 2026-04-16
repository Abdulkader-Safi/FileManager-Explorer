#include "ui/renderer.h"
#include "ui/font.h"
#include <stdlib.h>
#include <string.h>

Renderer *renderer_create(SDL_Renderer *sdl_renderer) {
  Renderer *r = (Renderer *)calloc(1, sizeof(Renderer));
  r->sdl_renderer = sdl_renderer;
  return r;
}

void renderer_destroy(Renderer *r) { free(r); }

void renderer_begin(Renderer *r) {
  /* clear clip so the full window is drawable */
  SDL_SetRenderClipRect(r->sdl_renderer, NULL);
}

void renderer_end(Renderer *r) {
  /* Flush queued thumbnail blits on top of microui's flat draw output */
  for (int i = 0; i < r->thumb_count; i++) {
    if (r->thumbs[i].has_clip)
      SDL_SetRenderClipRect(r->sdl_renderer, &r->thumbs[i].clip);
    else
      SDL_SetRenderClipRect(r->sdl_renderer, NULL);
    SDL_RenderTexture(r->sdl_renderer, r->thumbs[i].tex, NULL,
                      &r->thumbs[i].dst);
  }
  r->thumb_count = 0;
  SDL_SetRenderClipRect(r->sdl_renderer, NULL);
}

void renderer_queue_thumbnail(Renderer *r, SDL_Texture *tex, SDL_FRect dst,
                              SDL_Rect *clip) {
  if (r->thumb_count >= RENDERER_MAX_THUMBNAILS)
    return;
  ThumbnailDraw *t = &r->thumbs[r->thumb_count++];
  t->tex = tex;
  t->dst = dst;
  t->has_clip = (clip != NULL);
  if (clip)
    t->clip = *clip;
}

/* ── helpers ────────────────────────────────────────────────────────────────
 */

static void set_color(SDL_Renderer *ren, mu_Color c) {
  SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
  SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
}

static void draw_rect(SDL_Renderer *ren, mu_Rect rect, mu_Color color) {
  SDL_FRect r = {(float)rect.x, (float)rect.y, (float)rect.w, (float)rect.h};
  set_color(ren, color);
  SDL_RenderFillRect(ren, &r);
}

static void draw_text(Renderer *r, const char *text, mu_Vec2 pos,
                      mu_Color color) {
  Font *f = font_get_active();
  if (!f) {
    /* fallback: skip rendering if no font loaded */
    return;
  }
  SDL_Color sc = {color.r, color.g, color.b, color.a};
  font_draw_text(r->sdl_renderer, f, text, (float)pos.x, (float)pos.y, sc);
}

static void draw_icon(Renderer *r, int icon_id, mu_Rect rect, mu_Color color) {
  /* Phase 1: draw a simple colored rectangle as icon placeholder.
     Phase 2 will replace with an actual sprite atlas lookup. */
  (void)r;
  (void)icon_id;
  mu_Rect inner = {rect.x + rect.w / 4, rect.y + rect.h / 4, rect.w / 2,
                   rect.h / 2};
  draw_rect(r->sdl_renderer, inner, color);
}

/* ── command walker ─────────────────────────────────────────────────────────
 */

void renderer_execute_commands(Renderer *r, mu_Context *ctx) {
  mu_Command *cmd = NULL;
  while (mu_next_command(ctx, &cmd)) {
    switch (cmd->type) {
    case MU_COMMAND_RECT:
      draw_rect(r->sdl_renderer, cmd->rect.rect, cmd->rect.color);
      break;

    case MU_COMMAND_TEXT:
      draw_text(r, cmd->text.str, cmd->text.pos, cmd->text.color);
      break;

    case MU_COMMAND_ICON:
      draw_icon(r, cmd->icon.id, cmd->icon.rect, cmd->icon.color);
      break;

    case MU_COMMAND_CLIP: {
      if (cmd->clip.rect.w == 0x1000000) {
        /* sentinel: clear clip */
        SDL_SetRenderClipRect(r->sdl_renderer, NULL);
      } else {
        SDL_Rect cr = {cmd->clip.rect.x, cmd->clip.rect.y, cmd->clip.rect.w,
                       cmd->clip.rect.h};
        SDL_SetRenderClipRect(r->sdl_renderer, &cr);
      }
      break;
    }
    }
  }
}
