#pragma once
#include "core/filesystem.h"
#include "microui.h"

typedef struct PreviewState PreviewState;

PreviewState *preview_create(void);
void preview_destroy(PreviewState *p);

/* Load a file for preview (may be async for large files). */
void preview_load(PreviewState *p, const DirEntry *entry);
void preview_clear(PreviewState *p);

/* Draw the preview panel inside the given rect. */
void preview_draw(mu_Context *ctx, PreviewState *p, int x, int y, int w, int h);
