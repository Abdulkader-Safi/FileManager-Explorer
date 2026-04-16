#include "features/preview.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct PreviewState {
  char path[4096];
  char *text_content;
  long text_size;
  bool loaded;
};

PreviewState *preview_create(void) {
  return (PreviewState *)calloc(1, sizeof(PreviewState));
}

void preview_destroy(PreviewState *p) {
  if (!p)
    return;
  free(p->text_content);
  free(p);
}

void preview_load(PreviewState *p, const DirEntry *entry) {
  free(p->text_content);
  p->text_content = NULL;
  p->loaded = false;
  strncpy(p->path, entry->path, sizeof(p->path) - 1);

  /* load up to 64KB of text for preview */
  if (!entry->is_dir && entry->size > 0 && entry->size < 64 * 1024) {
    FILE *f = fopen(entry->path, "rb");
    if (f) {
      p->text_content = (char *)malloc((size_t)entry->size + 1);
      p->text_size = (long)fread(p->text_content, 1, (size_t)entry->size, f);
      p->text_content[p->text_size] = '\0';
      fclose(f);
      p->loaded = true;
    }
  }
}

void preview_clear(PreviewState *p) {
  free(p->text_content);
  p->text_content = NULL;
  p->loaded = false;
  p->path[0] = '\0';
}

void preview_draw(mu_Context *ctx, PreviewState *p, int x, int y, int w,
                  int h) {
  mu_Rect panel_rect = {x, y, w, h};
  mu_layout_set_next(ctx, panel_rect, 0);
  mu_begin_panel(ctx, "preview");
  {
    mu_layout_row(ctx, 1, (int[]){w - 16}, 0);
    if (p->loaded && p->text_content) {
      mu_text(ctx, p->text_content);
    } else if (p->path[0]) {
      mu_label(ctx, "No preview available");
    } else {
      mu_label(ctx, "No file selected");
    }
    mu_end_panel(ctx);
  }
}
