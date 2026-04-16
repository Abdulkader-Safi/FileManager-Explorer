#include "ui/sidebar.h"
#include "core/utils.h"
#include "ui/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FAVORITES 64

struct SidebarState {
  VolumeInfo *volumes;
  int volume_count;
  char favorites[MAX_FAVORITES][4096];
  int favorite_count;
  char selected_path[4096];
  int tree_scroll;
};

SidebarState *sidebar_create(AppConfig *cfg) {
  SidebarState *s = (SidebarState *)calloc(1, sizeof(SidebarState));
  int n = cfg->favorites_count < MAX_FAVORITES ? cfg->favorites_count
                                               : MAX_FAVORITES;
  for (int i = 0; i < n; i++)
    strncpy(s->favorites[i], cfg->favorites[i], sizeof(s->favorites[i]) - 1);
  s->favorite_count = n;
  sidebar_refresh_volumes(s);
  return s;
}

void sidebar_destroy(SidebarState *s) {
  if (!s)
    return;
  fs_free_volumes(s->volumes);
  free(s);
}

void sidebar_refresh_volumes(SidebarState *s) {
  if (s->volumes)
    fs_free_volumes(s->volumes);
  fs_get_volumes(&s->volumes, &s->volume_count);
}

void sidebar_add_favorite(SidebarState *s, const char *path) {
  if (s->favorite_count >= MAX_FAVORITES)
    return;
  for (int i = 0; i < s->favorite_count; i++)
    if (strcmp(s->favorites[i], path) == 0)
      return;
  strncpy(s->favorites[s->favorite_count++], path, sizeof(s->favorites[0]) - 1);
}

void sidebar_remove_favorite(SidebarState *s, const char *path) {
  for (int i = 0; i < s->favorite_count; i++) {
    if (strcmp(s->favorites[i], path) == 0) {
      memmove(&s->favorites[i], &s->favorites[i + 1],
              (size_t)(s->favorite_count - i - 1) * sizeof(s->favorites[0]));
      s->favorite_count--;
      return;
    }
  }
}

/* ── helpers ────────────────────────────────────────────────────────────────
 */

/* Section header: small, uppercase, muted color */
static void draw_section_header(mu_Context *ctx, int row_w, const char *title) {
  const ThemeColors *tc = theme_get();
  int spacer_w[1] = {row_w};
  mu_layout_row(ctx, 1, spacer_w, 6);
  mu_layout_next(ctx);
  int label_w[1] = {row_w};
  mu_layout_row(ctx, 1, label_w, 22);
  mu_Rect r = mu_layout_next(ctx);
  mu_draw_text(ctx, ctx->style->font, title, -1, (mu_Vec2){r.x + 12, r.y + 6},
               theme_to_mu(tc->text_label));
}

/* Sidebar item — full-width row with hover highlight + selected state.
   Returns true if clicked. */
static bool sidebar_item(mu_Context *ctx, const char *label, int row_w,
                         bool is_selected, int unique_key) {
  const ThemeColors *tc = theme_get();
  int row_widths[1] = {row_w};
  mu_layout_row(ctx, 1, row_widths, 30);

  mu_push_id(ctx, &unique_key, sizeof(unique_key));
  mu_Rect r = mu_layout_next(ctx);

  mu_Id id = mu_get_id(ctx, label, (int)strlen(label));
  mu_update_control(ctx, id, r, 0);
  bool clicked = (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id);

  /* Background: selected > hover > none */
  if (is_selected) {
    mu_draw_rect(ctx, r, theme_to_mu(tc->bg_selected));
  } else if (ctx->hover == id) {
    mu_draw_rect(ctx, r, theme_to_mu(tc->bg_hover));
  }

  /* Label text — left-aligned with padding */
  SDL_Color txt = is_selected ? tc->text_primary : tc->text_secondary;
  mu_draw_text(ctx, ctx->style->font, label, -1, (mu_Vec2){r.x + 16, r.y + 8},
               theme_to_mu(txt));

  mu_pop_id(ctx);
  return clicked;
}

/* ── draw ───────────────────────────────────────────────────────────────────
 */

const char *sidebar_draw(mu_Context *ctx, SidebarState *s,
                         const char *current_path, int x, int y, int w, int h) {
  const ThemeColors *tc = theme_get();
  const char *clicked = NULL;

  /* Solid sidebar background + right border */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));
  mu_draw_rect(ctx, (mu_Rect){x + w - 1, y, 1, h}, theme_to_mu(tc->border));

  mu_layout_set_next(ctx, (mu_Rect){x, y, w, h}, 0);
  mu_begin_panel_ex(ctx, "sidebar", MU_OPT_NOFRAME);

  int row_w = w - 16;

  /* ── FAVORITES ───────────────────────────────────────────────────── */
  draw_section_header(ctx, row_w, "FAVORITES");
  for (int i = 0; i < s->favorite_count; i++) {
    const char *name = path_basename(s->favorites[i]);
    char label[256];
    snprintf(label, sizeof(label), "%s", name);
    bool is_selected =
        (current_path && strcmp(current_path, s->favorites[i]) == 0);
    if (sidebar_item(ctx, label, row_w, is_selected, i + 1)) {
      strncpy(s->selected_path, s->favorites[i], sizeof(s->selected_path) - 1);
      clicked = s->selected_path;
    }
  }

  /* ── DEVICES ─────────────────────────────────────────────────────── */
  draw_section_header(ctx, row_w, "DEVICES");
  for (int i = 0; i < s->volume_count; i++) {
    char label[256];
    snprintf(label, sizeof(label), "%s", s->volumes[i].display_name);
    bool is_selected =
        (current_path && strcmp(current_path, s->volumes[i].path) == 0);
    if (sidebar_item(ctx, label, row_w, is_selected, i + 10000)) {
      strncpy(s->selected_path, s->volumes[i].path,
              sizeof(s->selected_path) - 1);
      clicked = s->selected_path;
    }
  }

  mu_end_panel(ctx);
  return clicked;
}
