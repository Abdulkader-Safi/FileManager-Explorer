#pragma once
#include "core/config.h"     /* ViewMode */
#include "core/filesystem.h"
#include "microui.h"
#include <stdbool.h>

typedef struct SearchState SearchState;

SearchState *search_create(void);
void search_destroy(SearchState *s);

/* Apply filter — returns filtered subset (caller must free) */
int search_filter(SearchState *s, const DirEntry *entries, int count,
                  DirEntry **out_filtered);

/* Draw the toolbar: search input on the right + view-mode toggle.
   `view_mode` is read AND written (modified when user clicks toggle).
   Returns true if query changed. */
bool search_draw_bar(mu_Context *ctx, SearchState *s,
                     ViewMode *view_mode,
                     int x, int y, int w, int h);

const char *search_query(const SearchState *s);
void search_clear(SearchState *s);
