#pragma once
#include "core/config.h"
#include "core/filesystem.h"
#include "microui.h"
#include <stdbool.h>

#define TABS_MAX 32
#define TAB_HISTORY_DEPTH 64

typedef struct {
  char path[4096];
  char back_stack[TAB_HISTORY_DEPTH][4096];
  char fwd_stack[TAB_HISTORY_DEPTH][4096];
  int back_top;
  int fwd_top;
  int scroll_y;
  int selected_idx;         /* -1 = none */
  int selected_multi[4096]; /* indices of multi-selected items */
  int selected_multi_count;
  bool pinned;
} Tab;

typedef struct TabBar TabBar;

/* ── lifecycle ──────────────────────────────────────────────────────────── */
TabBar *tabbar_create(AppConfig *cfg);
void tabbar_destroy(TabBar *tb);

/* ── manipulation ───────────────────────────────────────────────────────── */
int tabbar_new_tab(TabBar *tb, const char *path);
void tabbar_close_tab(TabBar *tb, int idx);
Tab *tabbar_active(TabBar *tb);
int tabbar_active_idx(TabBar *tb);
void tabbar_set_active(TabBar *tb, int idx);
int tabbar_count(TabBar *tb);

/* ── navigation ─────────────────────────────────────────────────────────── */
void tab_navigate(Tab *tab, const char *path);
bool tab_can_go_back(const Tab *tab);
bool tab_can_go_forward(const Tab *tab);
void tab_go_back(Tab *tab);
void tab_go_forward(Tab *tab);
void tab_go_up(Tab *tab);

/* ── draw ───────────────────────────────────────────────────────────────── */
void tabbar_draw(mu_Context *ctx, TabBar *tb, int x, int y, int w, int h);
