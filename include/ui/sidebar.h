#pragma once
#include "core/config.h"
#include "core/filesystem.h"
#include "microui.h"

typedef struct SidebarState SidebarState;

SidebarState *sidebar_create(AppConfig *cfg);
void sidebar_destroy(SidebarState *s);

/* returns path user clicked, or NULL */
const char *sidebar_draw(mu_Context *ctx, SidebarState *s,
                         const char *current_path, int x, int y, int w, int h);

void sidebar_refresh_volumes(SidebarState *s);
void sidebar_add_favorite(SidebarState *s, const char *path);
void sidebar_remove_favorite(SidebarState *s, const char *path);
