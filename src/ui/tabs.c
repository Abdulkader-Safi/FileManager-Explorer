#include "ui/tabs.h"
#include "core/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct TabBar {
  Tab tabs[TABS_MAX];
  int count;
  int active;
};

/* ── lifecycle ──────────────────────────────────────────────────────────────
 */

TabBar *tabbar_create(AppConfig *cfg) {
  (void)cfg;
  TabBar *tb = (TabBar *)calloc(1, sizeof(TabBar));
  /* open home directory as the first tab */
  const char *home = getenv("HOME");
  tabbar_new_tab(tb, home ? home : "/");
  return tb;
}

void tabbar_destroy(TabBar *tb) { free(tb); }

/* ── manipulation ───────────────────────────────────────────────────────────
 */

int tabbar_new_tab(TabBar *tb, const char *path) {
  if (tb->count >= TABS_MAX)
    return -1;
  int idx = tb->count++;
  Tab *t = &tb->tabs[idx];
  memset(t, 0, sizeof(Tab));
  strncpy(t->path, path ? path : "/", sizeof(t->path) - 1);
  t->selected_idx = -1;
  tb->active = idx;
  return idx;
}

void tabbar_close_tab(TabBar *tb, int idx) {
  if (idx < 0 || idx >= tb->count)
    return;
  memmove(&tb->tabs[idx], &tb->tabs[idx + 1],
          (size_t)(tb->count - idx - 1) * sizeof(Tab));
  tb->count--;
  if (tb->count == 0) {
    tabbar_new_tab(tb, getenv("HOME"));
    return;
  }
  if (tb->active >= tb->count)
    tb->active = tb->count - 1;
}

Tab *tabbar_active(TabBar *tb) { return &tb->tabs[tb->active]; }
int tabbar_active_idx(TabBar *tb) { return tb->active; }
void tabbar_set_active(TabBar *tb, int idx) {
  if (idx >= 0 && idx < tb->count)
    tb->active = idx;
}
int tabbar_count(TabBar *tb) { return tb->count; }

/* ── navigation ─────────────────────────────────────────────────────────────
 */

void tab_navigate(Tab *tab, const char *path) {
  if (!path || strcmp(path, tab->path) == 0)
    return;
  /* push current onto back stack */
  if (tab->back_top < TAB_HISTORY_DEPTH) {
    strncpy(tab->back_stack[tab->back_top++], tab->path,
            sizeof(tab->back_stack[0]) - 1);
  }
  /* clear forward stack */
  tab->fwd_top = 0;
  strncpy(tab->path, path, sizeof(tab->path) - 1);
  tab->selected_idx = -1;
  tab->selected_multi_count = 0;
  tab->scroll_y = 0;
}

bool tab_can_go_back(const Tab *tab) { return tab->back_top > 0; }
bool tab_can_go_forward(const Tab *tab) { return tab->fwd_top > 0; }

void tab_go_back(Tab *tab) {
  if (!tab_can_go_back(tab))
    return;
  /* push current to forward stack */
  if (tab->fwd_top < TAB_HISTORY_DEPTH)
    strncpy(tab->fwd_stack[tab->fwd_top++], tab->path,
            sizeof(tab->fwd_stack[0]) - 1);
  strncpy(tab->path, tab->back_stack[--tab->back_top], sizeof(tab->path) - 1);
  tab->selected_idx = -1;
  tab->scroll_y = 0;
}

void tab_go_forward(Tab *tab) {
  if (!tab_can_go_forward(tab))
    return;
  strncpy(tab->back_stack[tab->back_top++], tab->path,
          sizeof(tab->back_stack[0]) - 1);
  strncpy(tab->path, tab->fwd_stack[--tab->fwd_top], sizeof(tab->path) - 1);
  tab->selected_idx = -1;
  tab->scroll_y = 0;
}

void tab_go_up(Tab *tab) {
  char parent[4096];
  path_dirname(tab->path, parent, sizeof(parent));
  if (strcmp(parent, tab->path) != 0)
    tab_navigate(tab, parent);
}

/* ── draw ───────────────────────────────────────────────────────────────────
 */
#include "ui/theme.h"

void tabbar_draw(mu_Context *ctx, TabBar *tb, int x, int y, int w, int h) {
  const ThemeColors *tc = theme_get();

  /* Top toolbar background + bottom border */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));
  mu_draw_rect(ctx, (mu_Rect){x, y + h - 1, w, 1}, theme_to_mu(tc->border));

  /* macOS-style traffic-light dots are real OS chrome — skip drawing them.
     Render tabs starting after a small left padding (12px from sidebar edge).
   */

  int tab_x = x + 16;
  int tab_y = y + 8;
  int tab_h = h - 16;
  int tab_w = 180;

  for (int i = 0; i < tb->count; i++) {
    Tab *t = &tb->tabs[i];
    const char *name = path_basename(t->path);
    if (!name || name[0] == '\0')
      name = "/";

    bool active = (i == tb->active);
    mu_Rect r = {tab_x, tab_y, tab_w, tab_h};

    /* Tab background */
    mu_draw_rect(ctx, r,
                 active ? theme_to_mu(tc->bg_primary)
                        : theme_to_mu(tc->bg_secondary));

    /* Hit-test */
    int unique_key = i + 5000;
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, name, (int)strlen(name));
    mu_update_control(ctx, id, r, 0);
    if (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id) {
      tabbar_set_active(tb, i);
    }
    mu_pop_id(ctx);

    /* Hover highlight (when not active) */
    if (!active && ctx->hover == id) {
      mu_draw_rect(ctx, r, theme_to_mu(tc->bg_hover));
    }

    /* Label centered */
    int tw = ctx->text_width(ctx->style->font, name, (int)strlen(name));
    int th = ctx->text_height(ctx->style->font);
    SDL_Color c = active ? tc->text_primary : tc->text_secondary;
    mu_draw_text(ctx, ctx->style->font, name, -1,
                 (mu_Vec2){r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2},
                 theme_to_mu(c));

    tab_x += tab_w + 4;
  }

  /* "+" new tab button */
  {
    mu_Rect r = {tab_x, tab_y, tab_h, tab_h}; /* square */
    int unique_key = 9999;
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, "newtab", 6);
    mu_update_control(ctx, id, r, 0);
    if (ctx->hover == id) {
      mu_draw_rect(ctx, r, theme_to_mu(tc->bg_hover));
    }
    if (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id) {
      const char *home = getenv("HOME");
      tabbar_new_tab(tb, home ? home : "/");
    }
    int th = ctx->text_height(ctx->style->font);
    int tw = ctx->text_width(ctx->style->font, "+", 1);
    mu_draw_text(ctx, ctx->style->font, "+", -1,
                 (mu_Vec2){r.x + (r.w - tw) / 2, r.y + (r.h - th) / 2},
                 theme_to_mu(tc->text_secondary));
    mu_pop_id(ctx);
  }
}
