#include "ui/search.h"
#include "ui/icons.h"
#include "ui/theme.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

struct SearchState {
    char query[512];
    char prev_query[512];
};

SearchState *search_create(void) {
    return (SearchState *)calloc(1, sizeof(SearchState));
}

void search_destroy(SearchState *s) { free(s); }

const char *search_query(const SearchState *s) { return s->query; }
void search_clear(SearchState *s) { s->query[0] = '\0'; }

int search_filter(SearchState *s, const DirEntry *entries, int count,
                  DirEntry **out_filtered) {
    if (!s->query[0]) {
        *out_filtered = (DirEntry *)malloc((size_t)count * sizeof(DirEntry));
        memcpy(*out_filtered, entries, (size_t)count * sizeof(DirEntry));
        return count;
    }
    DirEntry *result = (DirEntry *)malloc((size_t)count * sizeof(DirEntry));
    int n = 0;
    for (int i = 0; i < count; i++) {
        if (strcasestr(entries[i].name, s->query))
            result[n++] = entries[i];
    }
    *out_filtered = result;
    return n;
}

/* small clickable icon-button helper */
static bool icon_btn(mu_Context *ctx, IconType icon,
                     mu_Rect r, bool active, int unique_key) {
    const ThemeColors *tc = theme_get();
    mu_push_id(ctx, &unique_key, sizeof(unique_key));
    mu_Id id = mu_get_id(ctx, &icon, sizeof(icon));
    mu_update_control(ctx, id, r, 0);
    bool clicked = (ctx->mouse_pressed == MU_MOUSE_LEFT && ctx->focus == id);

    if (active)
        mu_draw_rect(ctx, r, theme_to_mu(tc->bg_selected));
    else if (ctx->hover == id)
        mu_draw_rect(ctx, r, theme_to_mu(tc->bg_hover));

    icon_draw(ctx, icon, r,
              theme_to_mu(active ? tc->accent : tc->text_secondary));
    mu_pop_id(ctx);
    return clicked;
}

bool search_draw_bar(mu_Context *ctx, SearchState *s,
                     ViewMode *view_mode,
                     int x, int y, int w, int h) {
    const ThemeColors *tc = theme_get();

    /* Background strip + bottom border */
    mu_draw_rect(ctx, (mu_Rect){x, y, w, h}, theme_to_mu(tc->bg_secondary));
    mu_draw_rect(ctx, (mu_Rect){x, y + h - 1, w, 1}, theme_to_mu(tc->border));

    /* Right-aligned cluster: [search input] [list] [grid] */
    int btn_size  = 28;
    int gap       = 6;
    int input_w   = 256;
    int input_h   = 34;

    int cluster_x = x + w - 16;
    /* grid button */
    cluster_x -= btn_size;
    mu_Rect grid_r = { cluster_x, y + (h - btn_size)/2, btn_size, btn_size };
    if (icon_btn(ctx, ICON_GRID_VIEW, grid_r, *view_mode == VIEW_GRID, 91))
        *view_mode = VIEW_GRID;
    cluster_x -= gap;

    /* list button */
    cluster_x -= btn_size;
    mu_Rect list_r = { cluster_x, y + (h - btn_size)/2, btn_size, btn_size };
    if (icon_btn(ctx, ICON_LIST_VIEW, list_r, *view_mode == VIEW_LIST, 92))
        *view_mode = VIEW_LIST;
    cluster_x -= gap * 2;

    /* search input pill */
    cluster_x -= input_w;
    int input_x = cluster_x;
    int input_y = y + (h - input_h) / 2;

    mu_draw_rect(ctx, (mu_Rect){input_x, input_y, input_w, input_h},
                 theme_to_mu(tc->bg_tertiary));
    /* Search icon inside pill (left side) */
    mu_Rect search_icon = { input_x + 8, input_y + 7, 20, 20 };
    icon_draw(ctx, ICON_SEARCH, search_icon, theme_to_mu(tc->text_disabled));

    /* Render textbox over the pill (offset for the icon) */
    mu_layout_set_next(
        ctx, (mu_Rect){input_x + 32, input_y + 6, input_w - 40, input_h - 12}, 0);
    char prev[512];
    strncpy(prev, s->query, sizeof(prev) - 1);
    prev[sizeof(prev) - 1] = '\0';
    mu_textbox_ex(ctx, s->query, sizeof(s->query), MU_OPT_NOFRAME);

    /* Placeholder when empty */
    if (!s->query[0]) {
        mu_draw_text(ctx, ctx->style->font, "Search...", -1,
                     (mu_Vec2){input_x + 36, input_y + 10},
                     theme_to_mu(tc->text_disabled));
    }

    return strcmp(prev, s->query) != 0;
}
