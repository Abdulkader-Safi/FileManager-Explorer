#include "ui/breadcrumb.h"
#include "core/utils.h"
#include "ui/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SEGMENTS 64
#define SEG_MAX_LEN 512

const char *breadcrumb_draw(mu_Context *ctx, const char *path, int x, int y,
                            int w, int h) {
  static char segments[MAX_SEGMENTS][SEG_MAX_LEN];
  static char seg_paths[MAX_SEGMENTS][4096];
  static char result_path[4096];
  int seg_count = 0;
  const ThemeColors *tc = theme_get();

  /* root */
  strncpy(segments[seg_count], "/", SEG_MAX_LEN - 1);
  strncpy(seg_paths[seg_count], "/", 4095);
  seg_count++;

  char tmp[4096];
  strncpy(tmp, path, sizeof(tmp) - 1);
  tmp[sizeof(tmp) - 1] = '\0';
  char *tok = strtok(tmp, "/");
  char running[4096] = "";
  while (tok && seg_count < MAX_SEGMENTS) {
    snprintf(running + strlen(running), sizeof(running) - strlen(running),
             "/%s", tok);
    strncpy(segments[seg_count], tok, SEG_MAX_LEN - 1);
    strncpy(seg_paths[seg_count], running, 4095);
    seg_count++;
    tok = strtok(NULL, "/");
  }

  /* Background strip */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));
  mu_draw_rect(ctx, (mu_Rect){x, y + h - 1, w, 1}, theme_to_mu(tc->border));

  /* Custom-render: text segments separated by "›" */
  int cursor_x = x + 16;
  int cy = y + (h - ctx->text_height(ctx->style->font)) / 2;
  const char *clicked = NULL;

  for (int i = 0; i < seg_count; i++) {
    const char *seg = segments[i];
    int tw = ctx->text_width(ctx->style->font, seg, (int)strlen(seg));

    /* Hit-test: register a control over the segment text */
    mu_Rect hit = {cursor_x - 6, y + 8, tw + 12, h - 16};
    int unique_key = i + 7000;
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, seg, (int)strlen(seg));
    mu_update_control(ctx, id, hit, 0);
    bool hovered = (ctx->hover == id);
    bool pressed = (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id);
    mu_pop_id(ctx);

    if (hovered) {
      mu_draw_rect(ctx, hit, theme_to_mu(tc->bg_hover));
    }
    if (pressed) {
      strncpy(result_path, seg_paths[i], sizeof(result_path) - 1);
      clicked = result_path;
    }

    /* Last segment is bolder/primary */
    SDL_Color c = (i == seg_count - 1) ? tc->text_primary : tc->text_secondary;
    mu_draw_text(ctx, ctx->style->font, seg, -1, (mu_Vec2){cursor_x, cy},
                 theme_to_mu(c));
    cursor_x += tw + 6;

    /* Separator chevron between segments */
    if (i < seg_count - 1) {
      const char *sep = ">";
      int sw = ctx->text_width(ctx->style->font, sep, 1);
      mu_draw_text(ctx, ctx->style->font, sep, -1, (mu_Vec2){cursor_x, cy},
                   theme_to_mu(tc->text_disabled));
      cursor_x += sw + 6;
    }
  }

  return clicked;
}
