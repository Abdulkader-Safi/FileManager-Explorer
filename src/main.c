#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/file_ops.h"
#include "ui/icons.h"
#include "microui.h"
#include "ui/app.h"
#include "ui/font.h"
#include "ui/renderer.h"
#include "ui/theme.h"

#define WINDOW_TITLE "SafiFiles"
#define WINDOW_W 1280
#define WINDOW_H 800

static int mu_text_width_cb(mu_Font font, const char *text, int len);
static int mu_text_height_cb(mu_Font font);

int main(int argc, char *argv[]) {
  (void)argc;
  (void)argv;

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
    SDL_Log("SDL_Init failed: %s", SDL_GetError());
    return 1;
  }

  /* ── load config ───────────────────────────────────────────────────── */
  AppConfig cfg;
  config_defaults(&cfg);
  config_load(&cfg);

  /* ── window + renderer ─────────────────────────────────────────────── */
  SDL_Window *window = SDL_CreateWindow(
      WINDOW_TITLE, cfg.window_w > 0 ? cfg.window_w : WINDOW_W,
      cfg.window_h > 0 ? cfg.window_h : WINDOW_H,
      SDL_WINDOW_RESIZABLE); /* no HIGH_PIXEL_DENSITY: keep 1:1 logical=pixel */
  if (!window) {
    SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  SDL_Renderer *sdl_renderer = SDL_CreateRenderer(window, NULL);
  if (!sdl_renderer) {
    SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }
  SDL_SetRenderVSync(sdl_renderer, 1);

  /* ── font ──────────────────────────────────────────────────────────── */
  Font *ui_font = font_load(sdl_renderer, "resources/fonts/Inter-Regular.ttf",
                            FONT_SIZE_UI);
  if (!ui_font) {
    SDL_Log("font_load failed — using fallback metrics");
  }

  /* ── theme ─────────────────────────────────────────────────────────── */
  theme_init();
  if (cfg.theme_pref == THEME_PREF_AUTO) {
    theme_auto_detect();
  } else {
    theme_set(cfg.theme_pref == THEME_PREF_DARK ? THEME_DARK : THEME_LIGHT);
  }

  /* ── renderer wrapper ──────────────────────────────────────────────── */
  Renderer *renderer = renderer_create(sdl_renderer);
  if (ui_font)
    renderer->font_atlas = font_get_atlas(ui_font);

  /* ── microui ───────────────────────────────────────────────────────── */
  mu_Context *ctx =
      (mu_Context *)calloc(1, sizeof(mu_Context)); /* must be zeroed */
  mu_init(ctx);
  ctx->text_width = mu_text_width_cb;
  ctx->text_height = mu_text_height_cb;
  if (ui_font)
    font_set_active(ui_font);

  /* ── app state ─────────────────────────────────────────────────────── */
  file_ops_init();
  icons_init(sdl_renderer);
  AppState *app = app_create(window, renderer, ui_font, &cfg);

  /* ── main loop ─────────────────────────────────────────────────────── */
  bool running = true;
  Uint64 last_tick = SDL_GetTicks();

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT) {
        running = false;
      }
      app_handle_event(app, &event);

      /* pipe SDL events into microui */
      switch (event.type) {
      case SDL_EVENT_MOUSE_MOTION:
        mu_input_mousemove(ctx, (int)event.motion.x, (int)event.motion.y);
        break;
      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: {
        int btn = (event.button.button == SDL_BUTTON_LEFT)     ? MU_MOUSE_LEFT
                  : (event.button.button == SDL_BUTTON_RIGHT)  ? MU_MOUSE_RIGHT
                  : (event.button.button == SDL_BUTTON_MIDDLE) ? MU_MOUSE_MIDDLE
                                                               : 0;
        if (btn) {
          if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            mu_input_mousedown(ctx, (int)event.button.x, (int)event.button.y,
                               btn);
          else
            mu_input_mouseup(ctx, (int)event.button.x, (int)event.button.y,
                             btn);
        }
        break;
      }
      case SDL_EVENT_MOUSE_WHEEL:
        mu_input_scroll(ctx, (int)(-event.wheel.x * 30),
                        (int)(-event.wheel.y * 30));
        break;
      case SDL_EVENT_KEY_DOWN: {
        /* translate SDL keysym → microui key constant */
        int key = 0;
        switch (event.key.key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT:
          key = MU_KEY_SHIFT;
          break;
        case SDLK_LCTRL:
        case SDLK_RCTRL:
          key = MU_KEY_CTRL;
          break;
        case SDLK_LALT:
        case SDLK_RALT:
          key = MU_KEY_ALT;
          break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
          key = MU_KEY_RETURN;
          break;
        case SDLK_BACKSPACE:
          key = MU_KEY_BACKSPACE;
          break;
        default:
          break;
        }
        if (key)
          mu_input_keydown(ctx, key);
        break;
      }
      case SDL_EVENT_KEY_UP: {
        int key = 0;
        switch (event.key.key) {
        case SDLK_LSHIFT:
        case SDLK_RSHIFT:
          key = MU_KEY_SHIFT;
          break;
        case SDLK_LCTRL:
        case SDLK_RCTRL:
          key = MU_KEY_CTRL;
          break;
        case SDLK_LALT:
        case SDLK_RALT:
          key = MU_KEY_ALT;
          break;
        default:
          break;
        }
        if (key)
          mu_input_keyup(ctx, key);
        break;
      }
      case SDL_EVENT_TEXT_INPUT:
        mu_input_text(ctx, event.text.text);
        break;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        /* handled by app */
        break;
      }
    }

    /* ── tick ──────────────────────────────────────────────────────── */
    Uint64 now = SDL_GetTicks();
    float dt = (float)(now - last_tick) / 1000.0f;
    last_tick = now;

    theme_tick(dt);
    app_tick(app, dt);

    /* ── build UI ──────────────────────────────────────────────────── */
    theme_apply_to_mu(ctx);
    mu_begin(ctx);
    app_draw(app, ctx);
    mu_end(ctx);

    /* ── render ────────────────────────────────────────────────────── */
    const ThemeColors *tc = theme_get();
    renderer_begin(renderer);
    SDL_SetRenderDrawColor(sdl_renderer, tc->bg_primary.r, tc->bg_primary.g,
                           tc->bg_primary.b, tc->bg_primary.a);
    SDL_RenderClear(sdl_renderer);
    renderer_execute_commands(renderer, ctx);
    renderer_end(renderer);
    SDL_RenderPresent(sdl_renderer);
  }

  /* ── cleanup ───────────────────────────────────────────────────────── */
  config_save(&cfg);
  app_destroy(app);
  icons_shutdown();
  file_ops_shutdown();
  free(ctx);
  renderer_destroy(renderer);
  if (ui_font)
    font_destroy(ui_font);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}

static int mu_text_width_cb(void *font, const char *text, int len) {
  return font_text_width(font, text, len);
}

static int mu_text_height_cb(void *font) { return font_text_height(font); }
