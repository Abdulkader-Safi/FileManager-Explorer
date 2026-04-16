#pragma once
#include "microui.h"
#include <SDL3/SDL.h>

/* Theme palette matched to the Pencil design (.pen) for File Manager.
   Both LIGHT and DARK variants share the same semantic roles. */
typedef struct {
  /* Surfaces */
  SDL_Color bg_primary;      /* root window bg                */
  SDL_Color bg_secondary;    /* sidebar, toolbar              */
  SDL_Color bg_tertiary;     /* search input, status bar      */
  SDL_Color bg_table_header; /* file list header strip        */
  SDL_Color bg_hover;        /* row/button hover              */
  SDL_Color bg_selected;     /* active row selection          */
  SDL_Color bg_selected_inactive;

  /* Text */
  SDL_Color text_primary;   /* file names, important text    */
  SDL_Color text_secondary; /* sidebar items, body           */
  SDL_Color text_tertiary;  /* metadata cells (size, date)   */
  SDL_Color text_label;     /* SECTION HEADERS (uppercase)   */
  SDL_Color text_disabled;
  SDL_Color text_on_accent; /* text on accent backgrounds    */

  /* Lines */
  SDL_Color border;  /* toolbar bottom, table border  */
  SDL_Color divider; /* row separator                 */

  /* Accent */
  SDL_Color accent; /* active tab, primary button    */
  SDL_Color accent_hover;
  SDL_Color accent_active;

  /* Status colors (kept for future ops UI) */
  SDL_Color success;
  SDL_Color warning;
  SDL_Color error_color;
  SDL_Color info;

  /* Window control dots */
  SDL_Color dot_close;
  SDL_Color dot_minimize;
  SDL_Color dot_maximize;

  /* Terminal (Phase 4) */
  SDL_Color term_bg;
  SDL_Color term_fg;
} ThemeColors;

typedef enum { THEME_DARK = 0, THEME_LIGHT } ThemeID;

/* ── lifecycle ──────────────────────────────────────────────────────────── */
void theme_init(void);
void theme_set(ThemeID id);
void theme_toggle(void); /* cycle dark <-> light */
void theme_auto_detect(void);
void theme_tick(float dt); /* advance lerp animation */

/* ── access ─────────────────────────────────────────────────────────────── */
const ThemeColors *theme_get(void);
ThemeID theme_current_id(void);

/* ── apply to microui style ─────────────────────────────────────────────── */
void theme_apply_to_mu(mu_Context *ctx);
mu_Color theme_to_mu(SDL_Color c);
