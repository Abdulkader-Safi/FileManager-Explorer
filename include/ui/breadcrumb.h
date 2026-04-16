#pragma once
#include "microui.h"

/* Renders a clickable breadcrumb bar for the given path.
   Returns the path segment the user clicked, or NULL. */
const char *breadcrumb_draw(mu_Context *ctx, const char *path, int x, int y,
                            int w, int h);
