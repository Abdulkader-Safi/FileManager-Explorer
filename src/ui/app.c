#include "ui/app.h"
#include "core/file_ops.h"
#include "core/filesystem.h"
#include "core/utils.h"
#include "platform/fs_watch.h"
#include "platform/macos_bridge.h"
#include "ui/breadcrumb.h"
#include "ui/context_menu.h"
#include "ui/icons.h"
#include "ui/search.h"
#include "ui/sidebar.h"
#include "ui/tabs.h"
#include "ui/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── constants (pencil design dimensions) ─────────────────────────────── */

#define SIDEBAR_W 240
#define TABBAR_H 48     /* top toolbar (window dots / title)      */
#define BREADCRUMB_H 48 /* second toolbar (path + search)         */
#define STATUS_H 25
#define HEADER_H 32 /* table header (Name | Size | Modified)  */
#define ROW_H 40    /* file row tall                          */
#define SCROLLBAR_W 10

/* ── AppState ───────────────────────────────────────────────────────────────
 */

struct AppState {
  SDL_Window *window;
  Renderer *renderer;
  Font *ui_font;
  AppConfig *cfg;

  SidebarState *sidebar;
  TabBar *tabbar;
  ContextMenu ctx_menu;
  SearchState *search;

  /* current directory listing (for active tab) */
  DirEntry *entries;
  int entry_count;
  DirEntry *filtered;
  int filtered_count;
  bool listing_dirty; /* need to re-read directory */

  FsWatcher *watcher;
  char watched_path[4096];

  /* clipboard */
  DirEntry *clipboard_entries;
  int clipboard_count;
  bool clipboard_is_cut;

  /* rename inline state */
  bool renaming;
  int rename_idx;
  char rename_buf[FS_NAME_LEN];
};

/* ── internal helpers ───────────────────────────────────────────────────────
 */

static void app_dir_changed_cb(const char *changed_path, void *userdata) {
  (void)changed_path;
  AppState *app = (AppState *)userdata;
  app->listing_dirty = true;
}

static void refresh_listing(AppState *app) {
  Tab *tab = tabbar_active(app->tabbar);

  if (app->entries)
    fs_free_entries(app->entries);
  if (app->filtered) {
    free(app->filtered);
    app->filtered = NULL;
  }

  fs_list_dir(tab->path, &app->entries, &app->entry_count,
              app->cfg->show_hidden);
  fs_sort(app->entries, app->entry_count, app->cfg->sort_key,
          app->cfg->sort_ascending, app->cfg->folders_first);

  /* apply search filter */
  app->filtered_count = search_filter(app->search, app->entries,
                                      app->entry_count, &app->filtered);
  app->listing_dirty = false;

  /* restart watcher on new path */
  if (app->watcher) {
    fs_watch_stop(app->watcher);
    app->watcher = NULL;
  }
  app->watcher = fs_watch_start(tab->path, app_dir_changed_cb, app);
  strncpy(app->watched_path, tab->path, sizeof(app->watched_path) - 1);
}

/* ── lifecycle ──────────────────────────────────────────────────────────────
 */

AppState *app_create(SDL_Window *window, Renderer *renderer, Font *ui_font,
                     AppConfig *cfg) {
  AppState *app = (AppState *)calloc(1, sizeof(AppState));
  app->window = window;
  app->renderer = renderer;
  app->ui_font = ui_font;
  app->cfg = cfg;

  app->sidebar = sidebar_create(cfg);
  app->tabbar = tabbar_create(cfg);
  app->search = search_create();
  app->listing_dirty = true;

  refresh_listing(app);
  return app;
}

void app_destroy(AppState *app) {
  if (!app)
    return;
  if (app->watcher)
    fs_watch_stop(app->watcher);
  if (app->entries)
    fs_free_entries(app->entries);
  if (app->filtered)
    free(app->filtered);
  if (app->clipboard_entries)
    free(app->clipboard_entries);
  sidebar_destroy(app->sidebar);
  tabbar_destroy(app->tabbar);
  search_destroy(app->search);
  free(app);
}

/* ── event handling ─────────────────────────────────────────────────────────
 */

void app_handle_event(AppState *app, SDL_Event *event) {
  if (event->type != SDL_EVENT_KEY_DOWN)
    return;

  SDL_Keymod mods = SDL_GetModState();
  bool cmd = (mods & SDL_KMOD_GUI) != 0;
  bool shift = (mods & SDL_KMOD_SHIFT) != 0;
  Tab *tab = tabbar_active(app->tabbar);

  switch (event->key.key) {
  /* navigation */
  case SDLK_LEFTBRACKET:
    if (cmd) {
      tab_go_back(tab);
      app->listing_dirty = true;
    }
    break;
  case SDLK_RIGHTBRACKET:
    if (cmd) {
      tab_go_forward(tab);
      app->listing_dirty = true;
    }
    break;
  case SDLK_UP:
    if (cmd) {
      tab_go_up(tab);
      app->listing_dirty = true;
    }
    break;
  case SDLK_R:
    if (cmd) {
      app->listing_dirty = true;
    }
    break;

  /* tabs */
  case SDLK_T:
    if (cmd) {
      const char *home = getenv("HOME");
      tabbar_new_tab(app->tabbar, home ? home : "/");
      app->listing_dirty = true;
    }
    break;
  case SDLK_W:
    if (cmd) {
      tabbar_close_tab(app->tabbar, tabbar_active_idx(app->tabbar));
      app->listing_dirty = true;
    }
    break;

  /* theme toggle: Cmd+J */
  case SDLK_J:
    if (cmd) {
      theme_toggle();
      app->cfg->theme_pref = (theme_current_id() == THEME_DARK)
                                 ? THEME_PREF_DARK
                                 : THEME_PREF_LIGHT;
    }
    break;

  /* hidden files */
  case SDLK_PERIOD:
    if (cmd && shift) {
      app->cfg->show_hidden = !app->cfg->show_hidden;
      app->listing_dirty = true;
    }
    break;

  /* open selected file */
  case SDLK_RETURN:
  case SDLK_DOWN: {
    if (!cmd)
      break;
    if (tab->selected_idx < 0 || tab->selected_idx >= app->filtered_count)
      break;
    DirEntry *e = &app->filtered[tab->selected_idx];
    if (e->is_dir) {
      tab_navigate(tab, e->path);
      app->listing_dirty = true;
    } else {
      macos_open_file(e->path);
    }
    break;
  }

  /* rename */
  case SDLK_F2:
    if (tab->selected_idx >= 0 && !app->renaming) {
      app->renaming = true;
      app->rename_idx = tab->selected_idx;
      strncpy(app->rename_buf, app->filtered[tab->selected_idx].name,
              sizeof(app->rename_buf) - 1);
    }
    break;
  case SDLK_ESCAPE:
    app->renaming = false;
    app->ctx_menu.visible = false;
    break;

  /* delete */
  case SDLK_BACKSPACE:
    if (cmd && tab->selected_idx >= 0) {
      DirEntry *e = &app->filtered[tab->selected_idx];
      if (shift)
        file_op_delete_permanent(e->path);
      else
        file_op_delete(e->path);
      app->listing_dirty = true;
    }
    break;

  default:
    break;
  }
}

/* ── tick ───────────────────────────────────────────────────────────────────
 */

void app_tick(AppState *app, float dt) {
  (void)dt;
  if (app->listing_dirty)
    refresh_listing(app);
}

/* ── file list draw ─────────────────────────────────────────────────────────
 */

static void draw_file_grid(AppState *app, mu_Context *ctx, int x, int y, int w,
                            int h);

static void draw_file_list(AppState *app, mu_Context *ctx, int x, int y, int w,
                           int h) {
  Tab *tab = tabbar_active(app->tabbar);
  const ThemeColors *tc = theme_get();

  /* Background fill (entire content area below header). */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));

  /* ── Table header (fixed, not scrolling) ─────────────────────────── */
  int col_name_w = w - 240;
  int col_size_w = 100;
  int col_date_w = 120;
  int col_x[3] = {x + 16, x + 16 + col_name_w,
                  x + 16 + col_name_w + col_size_w};

  mu_draw_rect(ctx, (mu_Rect){x, y, w, HEADER_H},
               theme_to_mu(tc->bg_table_header));
  mu_draw_rect(ctx, (mu_Rect){x, y + HEADER_H - 1, w, 1},
               theme_to_mu(tc->border));

  int header_th = ctx->text_height(ctx->style->font);
  int header_ty = y + (HEADER_H - header_th) / 2;
  const char *headers[3] = {"Name", "Size", "Modified"};
  SortKey sort_keys[3] = {SORT_NAME, SORT_SIZE, SORT_DATE_MODIFIED};
  for (int c = 0; c < 3; c++) {
    int hw = (c == 0) ? col_name_w : (c == 1 ? col_size_w : col_date_w);
    mu_Rect hit = {col_x[c] - 8, y, hw, HEADER_H};
    int unique_key = 8000 + c;
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, headers[c], (int)strlen(headers[c]));
    mu_update_control(ctx, id, hit, 0);
    if (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id) {
      app->cfg->sort_key = sort_keys[c];
      app->listing_dirty = true;
    }
    mu_pop_id(ctx);
    mu_draw_text(ctx, ctx->style->font, headers[c], -1,
                 (mu_Vec2){col_x[c], header_ty}, theme_to_mu(tc->text_label));
  }

  /* ── Body: virtual-scroll rows ───────────────────────────────────── */
  int body_y = y + HEADER_H;
  int body_h = h - HEADER_H;
  int total_rows = app->filtered_count;
  int total_content_h = total_rows * ROW_H;

  /* Scroll handling: Tab struct already stores scroll_y; clamp to range */
  int max_scroll = total_content_h - body_h;
  if (max_scroll < 0)
    max_scroll = 0;

  /* Pipe wheel events from microui ctx → tab scroll */
  if (ctx->mouse_pos.x >= x && ctx->mouse_pos.x < x + w &&
      ctx->mouse_pos.y >= body_y && ctx->mouse_pos.y < body_y + body_h) {
    tab->scroll_y += ctx->scroll_delta.y;
  }
  if (tab->scroll_y < 0)
    tab->scroll_y = 0;
  if (tab->scroll_y > max_scroll)
    tab->scroll_y = max_scroll;

  /* Clip body to its rect (so rows don't bleed into status bar) */
  mu_push_clip_rect(ctx, (mu_Rect){x, body_y, w, body_h});

  int first_visible = tab->scroll_y / ROW_H;
  int last_visible = (tab->scroll_y + body_h) / ROW_H + 1;
  if (last_visible > total_rows)
    last_visible = total_rows;

  for (int i = first_visible; i < last_visible; i++) {
    DirEntry *e = &app->filtered[i];
    int row_y = body_y + (i * ROW_H) - tab->scroll_y;
    mu_Rect row_r = {x, row_y, w, ROW_H};

    bool selected = (i == tab->selected_idx);

    /* Hit-test for click/right-click (whole-row) */
    int unique_key = 6000 + i;
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, e->name, (int)strlen(e->name));
    mu_update_control(ctx, id, row_r, 0);
    bool hovered = (ctx->hover == id);
    bool clicked = (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id);
    bool rclicked =
        (ctx->mouse_pressed == MU_MOUSE_RIGHT && ctx->mouse_pos.x >= x &&
         ctx->mouse_pos.x < x + w && ctx->mouse_pos.y >= row_y &&
         ctx->mouse_pos.y < row_y + ROW_H);
    mu_pop_id(ctx);

    /* Background by state */
    if (selected) {
      mu_draw_rect(ctx, row_r, theme_to_mu(tc->bg_selected));
    } else if (hovered) {
      mu_draw_rect(ctx, row_r, theme_to_mu(tc->bg_hover));
    }

    /* Row separator divider */
    mu_draw_rect(ctx, (mu_Rect){x + 16, row_y + ROW_H - 1, w - 32, 1},
                 theme_to_mu(tc->divider));

    /* Click → select (and open on second click of same row) */
    if (clicked) {
      if (tab->selected_idx == i) {
        if (e->is_dir) {
          tab_navigate(tab, e->path);
          app->listing_dirty = true;
        } else
          macos_open_file(e->path);
      } else {
        tab->selected_idx = i;
      }
    }
    if (rclicked) {
      tab->selected_idx = i;
      context_menu_open(&app->ctx_menu, ctx->mouse_pos.x, ctx->mouse_pos.y,
                        &app->filtered[i], 1);
    }

    /* Text columns — vertical center alignment */
    int row_ty = row_y + (ROW_H - header_th) / 2;
    SDL_Color text_c = selected ? tc->text_primary : tc->text_secondary;

    /* Icon (or thumbnail for image files) */
    IconType ic = icons_for_path(e->path, e->is_dir);
    int icon_size = 22;
    mu_Rect icon_rect = {col_x[0], row_y + (ROW_H - icon_size) / 2, icon_size,
                         icon_size};

    if (ic == ICON_IMAGE) {
      SDL_Texture *thumb = icons_get_thumbnail(app->renderer->sdl_renderer,
                                               e->path, 64);
      if (thumb) {
        SDL_FRect dst = {(float)icon_rect.x, (float)icon_rect.y,
                         (float)icon_rect.w, (float)icon_rect.h};
        SDL_Rect clip = {x, body_y, w, body_h};
        renderer_queue_thumbnail(app->renderer, thumb, dst, &clip);
      } else {
        icon_draw(ctx, ic, icon_rect, theme_to_mu(tc->accent));
      }
    } else {
      mu_Color tint;
      switch (ic) {
      case ICON_FOLDER:  tint = theme_to_mu(tc->accent); break;
      case ICON_VIDEO:   tint = theme_to_mu(tc->error_color); break;
      case ICON_AUDIO:   tint = theme_to_mu(tc->warning); break;
      case ICON_ARCHIVE: tint = theme_to_mu(tc->text_secondary); break;
      case ICON_CODE:    tint = theme_to_mu(tc->success); break;
      case ICON_PDF:     tint = theme_to_mu(tc->error_color); break;
      default:           tint = theme_to_mu(tc->text_tertiary); break;
      }
      icon_draw(ctx, ic, icon_rect, tint);
    }

    /* Name (offset to leave room for icon) */
    mu_draw_text(ctx, ctx->style->font, e->name, -1,
                 (mu_Vec2){col_x[0] + icon_size + 12, row_ty},
                 theme_to_mu(text_c));

    /* Size */
    char size_str[32];
    str_human_size(e->size, size_str, sizeof(size_str));
    mu_draw_text(ctx, ctx->style->font, size_str, -1,
                 (mu_Vec2){col_x[1], row_ty}, theme_to_mu(tc->text_tertiary));

    /* Date */
    char date_str[64];
    str_human_date(e->mtime, date_str, sizeof(date_str));
    mu_draw_text(ctx, ctx->style->font, date_str, -1,
                 (mu_Vec2){col_x[2], row_ty}, theme_to_mu(tc->text_tertiary));
  }

  mu_pop_clip_rect(ctx);

  /* ── Vertical scrollbar (only if needed) ─────────────────────────── */
  if (max_scroll > 0) {
    int track_x = x + w - 8;
    mu_draw_rect(ctx, (mu_Rect){track_x, body_y, 4, body_h},
                 theme_to_mu(tc->bg_tertiary));
    int thumb_h = (body_h * body_h) / total_content_h;
    if (thumb_h < 24)
      thumb_h = 24;
    int thumb_y = body_y + (tab->scroll_y * (body_h - thumb_h)) / max_scroll;
    mu_draw_rect(ctx, (mu_Rect){track_x, thumb_y, 4, thumb_h},
                 theme_to_mu(tc->text_disabled));
  }
}

/* ── grid view ─────────────────────────────────────────────────────────── */

#define GRID_TILE     128   /* total tile (icon + label area)           */
#define GRID_ICON     64    /* icon/thumbnail size inside tile          */
#define GRID_LABEL_H  32    /* space for filename below icon            */
#define GRID_PADDING  16    /* outer + inter-tile padding               */

static void draw_file_grid(AppState *app, mu_Context *ctx, int x, int y, int w,
                            int h) {
  Tab *tab = tabbar_active(app->tabbar);
  const ThemeColors *tc = theme_get();

  /* Background fill */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));

  /* Tile layout: how many columns fit? */
  int usable_w = w - GRID_PADDING * 2;
  int cols     = usable_w / GRID_TILE;
  if (cols < 1) cols = 1;
  int total_rows = (app->filtered_count + cols - 1) / cols;
  int total_h    = total_rows * GRID_TILE;
  int max_scroll = total_h - h;
  if (max_scroll < 0) max_scroll = 0;

  /* Mouse-wheel scroll (same handler shape as list view) */
  if (ctx->mouse_pos.x >= x && ctx->mouse_pos.x < x + w &&
      ctx->mouse_pos.y >= y && ctx->mouse_pos.y < y + h) {
    tab->scroll_y += ctx->scroll_delta.y;
  }
  if (tab->scroll_y < 0)          tab->scroll_y = 0;
  if (tab->scroll_y > max_scroll) tab->scroll_y = max_scroll;

  /* Clip body */
  mu_push_clip_rect(ctx, (mu_Rect){x, y, w, h});

  int th = ctx->text_height(ctx->style->font);
  int first_row = tab->scroll_y / GRID_TILE;
  int last_row  = (tab->scroll_y + h) / GRID_TILE + 1;
  if (last_row * cols > app->filtered_count)
    last_row = (app->filtered_count + cols - 1) / cols;

  for (int r = first_row; r < last_row; r++) {
    for (int c = 0; c < cols; c++) {
      int i = r * cols + c;
      if (i >= app->filtered_count) break;
      DirEntry *e = &app->filtered[i];

      int tile_x = x + GRID_PADDING + c * GRID_TILE;
      int tile_y = y + r * GRID_TILE - tab->scroll_y;
      mu_Rect tile_r = { tile_x, tile_y, GRID_TILE, GRID_TILE };

      bool selected = (i == tab->selected_idx);

      int unique_key = 7000 + i;
      mu_push_id(ctx, &unique_key, sizeof(unique_key));
      mu_Id id = mu_get_id(ctx, e->name, (int)strlen(e->name));
      mu_update_control(ctx, id, tile_r, 0);
      bool hovered  = (ctx->hover == id);
      bool clicked  = (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id);
      mu_pop_id(ctx);

      /* Background by state */
      if (selected) {
        mu_draw_rect(ctx, tile_r, theme_to_mu(tc->bg_selected));
      } else if (hovered) {
        mu_draw_rect(ctx, tile_r, theme_to_mu(tc->bg_hover));
      }

      if (clicked) {
        if (tab->selected_idx == i) {
          if (e->is_dir) { tab_navigate(tab, e->path); app->listing_dirty = true; }
          else            macos_open_file(e->path);
        } else {
          tab->selected_idx = i;
        }
      }

      /* Icon / thumbnail centered horizontally, near top */
      int icon_x = tile_x + (GRID_TILE - GRID_ICON) / 2;
      int icon_y = tile_y + 16;
      mu_Rect icon_rect = { icon_x, icon_y, GRID_ICON, GRID_ICON };

      IconType ic = icons_for_path(e->path, e->is_dir);
      if (ic == ICON_IMAGE) {
        SDL_Texture *thumb = icons_get_thumbnail(app->renderer->sdl_renderer,
                                                 e->path, 128);
        if (thumb) {
          SDL_FRect dst = { (float)icon_x, (float)icon_y,
                            (float)GRID_ICON, (float)GRID_ICON };
          SDL_Rect clip = { x, y, w, h };
          renderer_queue_thumbnail(app->renderer, thumb, dst, &clip);
        } else {
          icon_draw(ctx, ic, icon_rect, theme_to_mu(tc->accent));
        }
      } else {
        mu_Color tint;
        switch (ic) {
        case ICON_FOLDER:  tint = theme_to_mu(tc->accent); break;
        case ICON_VIDEO:   tint = theme_to_mu(tc->error_color); break;
        case ICON_AUDIO:   tint = theme_to_mu(tc->warning); break;
        case ICON_ARCHIVE: tint = theme_to_mu(tc->text_secondary); break;
        case ICON_CODE:    tint = theme_to_mu(tc->success); break;
        case ICON_PDF:     tint = theme_to_mu(tc->error_color); break;
        default:           tint = theme_to_mu(tc->text_tertiary); break;
        }
        icon_draw(ctx, ic, icon_rect, tint);
      }

      /* Label (truncated to one line, centered horizontally) */
      const char *name = e->name;
      char buf[64];
      int max_chars = (GRID_TILE - 16) / 8;  /* rough chars-that-fit */
      if ((int)strlen(name) > max_chars) {
        if (max_chars > 3) {
          memcpy(buf, name, max_chars - 3);
          buf[max_chars - 3] = '.';
          buf[max_chars - 2] = '.';
          buf[max_chars - 1] = '.';
          buf[max_chars]     = '\0';
          name = buf;
        }
      }
      int tw = ctx->text_width(ctx->style->font, name, (int)strlen(name));
      int label_y = icon_y + GRID_ICON + 8;
      SDL_Color text_c = selected ? tc->text_primary : tc->text_secondary;
      mu_draw_text(ctx, ctx->style->font, name, -1,
                   (mu_Vec2){ tile_x + (GRID_TILE - tw) / 2, label_y },
                   theme_to_mu(text_c));
      (void)th;
    }
  }

  mu_pop_clip_rect(ctx);

  /* Vertical scrollbar */
  if (max_scroll > 0) {
    int track_x = x + w - 8;
    mu_draw_rect(ctx, (mu_Rect){track_x, y, 4, h},
                 theme_to_mu(tc->bg_tertiary));
    int thumb_h = (h * h) / total_h;
    if (thumb_h < 24) thumb_h = 24;
    int thumb_y = y + (tab->scroll_y * (h - thumb_h)) / max_scroll;
    mu_draw_rect(ctx, (mu_Rect){track_x, thumb_y, 4, thumb_h},
                 theme_to_mu(tc->text_disabled));
  }
}

/* ── progress overlay ───────────────────────────────────────────────────────
 */

static void draw_ops_progress(AppState *app, mu_Context *ctx, int x, int y,
                              int w) {
  int count = 0;
  FileOp *ops = file_ops_get_active(&count);
  if (count == 0) {
    (void)ops;
    return;
  }

  mu_Rect rect = {x + w - 260, y, 250, 24 * count + 8};
  mu_layout_set_next(ctx, rect, 0);
  mu_begin_panel(ctx, "ops_progress");
  {
    mu_layout_row(ctx, 1, (int[]){-1}, 0);
    FileOp *op = ops;
    while (op) {
      char buf[128];
      float pct = atomic_load(&op->progress) * 100.0f;
      snprintf(buf, sizeof(buf), "%.0f%%  %s", pct,
               op->type == OP_COPY     ? "Copying..."
               : op->type == OP_MOVE   ? "Moving..."
               : op->type == OP_DELETE ? "Deleting..."
                                       : "...");
      mu_label(ctx, buf);
      op = op->next;
    }
    mu_end_panel(ctx);
  }
}

/* ── status bar ─────────────────────────────────────────────────────────────
 */

static void draw_status_bar(AppState *app, mu_Context *ctx, int x, int y,
                            int w) {
  Tab *tab = tabbar_active(app->tabbar);
  const ThemeColors *tc = theme_get();

  char status[256];
  char free_str[32];
  str_human_size(fs_free_space(tab->path), free_str, sizeof(free_str));
  snprintf(status, sizeof(status), "%d items%s%s   |   %s free",
           app->filtered_count,
           tab->selected_idx >= 0 ? "   |   1 selected" : "",
           tab->selected_multi_count > 0 ? " (multi)" : "", free_str);

  /* Background + top border */
  mu_draw_rect(ctx, (mu_Rect){x, y, w, STATUS_H}, theme_to_mu(tc->bg_tertiary));
  mu_draw_rect(ctx, (mu_Rect){x, y, w, 1}, theme_to_mu(tc->border));

  /* Centered text */
  int th = ctx->text_height(ctx->style->font);
  mu_draw_text(ctx, ctx->style->font, status, -1,
               (mu_Vec2){x + 16, y + (STATUS_H - th) / 2},
               theme_to_mu(tc->text_tertiary));
}

/* ── main draw ──────────────────────────────────────────────────────────────
 */

void app_draw(AppState *app, mu_Context *ctx) {
  int win_w, win_h;
  SDL_GetWindowSize(app->window, &win_w, &win_h);

  /* single full-window mu_window with no decoration */
  mu_Rect full = {0, 0, win_w, win_h};
  if (mu_begin_window_ex(ctx, "SafiFiles", full,
                         MU_OPT_NOTITLE | MU_OPT_NORESIZE | MU_OPT_NOSCROLL |
                             MU_OPT_NOCLOSE)) {

    int content_w = win_w;
    int content_h = win_h;

    /* ── 1. Top tab bar (full width) ────────────────────────────── */
    tabbar_draw(ctx, app->tabbar, 0, 0, content_w, TABBAR_H);

    /* ── 2. Sidebar (full vertical height under tab bar) ────────── */
    Tab *tab = tabbar_active(app->tabbar);
    int sidebar_y = TABBAR_H;
    int sidebar_h = content_h - TABBAR_H - STATUS_H;
    const char *sidebar_nav = sidebar_draw(ctx, app->sidebar, tab->path, 0,
                                           sidebar_y, SIDEBAR_W, sidebar_h);
    if (sidebar_nav) {
      tab_navigate(tab, sidebar_nav);
      app->listing_dirty = true;
    }

    /* ── 3. Right side: breadcrumb + search + table ─────────────── */
    int cx = SIDEBAR_W;
    int cw = content_w - SIDEBAR_W;
    int y_cursor = TABBAR_H;

    /* breadcrumb */
    const char *nav =
        breadcrumb_draw(ctx, tab->path, cx, y_cursor, cw, BREADCRUMB_H);
    if (nav) {
      tab_navigate(tab, nav);
      app->listing_dirty = true;
    }
    y_cursor += BREADCRUMB_H;

    /* search filter bar (height: BREADCRUMB_H so we have room) */
    bool query_changed = search_draw_bar(ctx, app->search,
                                          &app->cfg->default_view,
                                          cx, y_cursor, cw, BREADCRUMB_H);
    if (query_changed) {
      if (app->filtered)
        free(app->filtered);
      app->filtered_count = search_filter(app->search, app->entries,
                                          app->entry_count, &app->filtered);
    }
    int file_list_y = y_cursor + BREADCRUMB_H;
    int file_list_h = content_h - file_list_y - STATUS_H;

    /* file list — switch on view mode */
    if (app->cfg->default_view == VIEW_GRID) {
      draw_file_grid(app, ctx, cx, file_list_y, cw, file_list_h);
    } else {
      draw_file_list(app, ctx, cx, file_list_y, cw, file_list_h);
    }

    /* ── status bar ──────────────────────────────────────────────── */
    draw_status_bar(app, ctx, 0, content_h - STATUS_H, content_w);

    /* ── active operations progress ──────────────────────────────── */
    draw_ops_progress(app, ctx, 0, y_cursor, content_w);

    /* ── context menu ────────────────────────────────────────────── */
    CtxAction action = context_menu_draw(ctx, &app->ctx_menu);
    if (action != CTX_ACTION_NONE) {
      DirEntry *e =
          (app->ctx_menu.entry_count > 0) ? app->ctx_menu.entries : NULL;
      switch (action) {
      case CTX_ACTION_DELETE_TRASH:
        if (e) {
          file_op_delete(e->path);
          app->listing_dirty = true;
        }
        break;
      case CTX_ACTION_DELETE_PERMANENT:
        if (e) {
          file_op_delete_permanent(e->path);
          app->listing_dirty = true;
        }
        break;
      case CTX_ACTION_RENAME:
        if (e && tab->selected_idx >= 0) {
          app->renaming = true;
          app->rename_idx = tab->selected_idx;
          strncpy(app->rename_buf, e->name, sizeof(app->rename_buf) - 1);
        }
        break;
      case CTX_ACTION_OPEN:
        if (e) {
          if (e->is_dir) {
            tab_navigate(tab, e->path);
            app->listing_dirty = true;
          } else
            macos_open_file(e->path);
        }
        break;
      case CTX_ACTION_NEW_FOLDER:
        file_op_mkdir(tab->path, "New Folder");
        app->listing_dirty = true;
        break;
      default:
        break;
      }
    }

    mu_end_window(ctx);
  }
}
