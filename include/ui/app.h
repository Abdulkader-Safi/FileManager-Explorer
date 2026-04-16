#pragma once
#include "core/config.h"
#include "microui.h"
#include "ui/font.h"
#include "ui/renderer.h"
#include <SDL3/SDL.h>

typedef struct AppState AppState;

/* ── lifecycle ──────────────────────────────────────────────────────────── */
AppState *app_create(SDL_Window *window, Renderer *renderer, Font *ui_font,
                     AppConfig *cfg);
void app_destroy(AppState *app);

/* ── per-frame ──────────────────────────────────────────────────────────── */
void app_handle_event(AppState *app, SDL_Event *event);
void app_tick(AppState *app, float dt);        /* background logic */
void app_draw(AppState *app, mu_Context *ctx); /* build microui cmd list */
