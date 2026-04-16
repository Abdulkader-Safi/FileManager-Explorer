#include "ui/theme.h"
#include "core/utils.h"
#include "platform/macos_bridge.h"
#include <string.h>

/* ── Light theme (matches Pencil design exactly) ──────────────────────── */
static const ThemeColors LIGHT = {
    .bg_primary = {245, 245, 247, 255},           /* #f5f5f7 */
    .bg_secondary = {255, 255, 255, 255},         /* #ffffff */
    .bg_tertiary = {243, 244, 246, 255},          /* #f3f4f6 */
    .bg_table_header = {249, 250, 251, 255},      /* #f9fafb */
    .bg_hover = {243, 244, 246, 255},             /* #f3f4f6 */
    .bg_selected = {219, 234, 254, 255},          /* #dbeafe */
    .bg_selected_inactive = {229, 231, 235, 255}, /* #e5e7eb */

    .text_primary = {17, 24, 39, 255},     /* #111827 */
    .text_secondary = {55, 65, 81, 255},   /* #374151 */
    .text_tertiary = {75, 85, 99, 255},    /* #4b5563 */
    .text_label = {107, 114, 128, 255},    /* #6b7280 */
    .text_disabled = {156, 163, 175, 255}, /* #9ca3af */
    .text_on_accent = {255, 255, 255, 255},

    .border = {209, 209, 214, 255},  /* #d1d1d6 */
    .divider = {229, 231, 235, 255}, /* #e5e7eb */

    .accent = {59, 130, 246, 255},       /* #3b82f6 */
    .accent_hover = {37, 99, 235, 255},  /* #2563eb */
    .accent_active = {30, 64, 175, 255}, /* #1e40af */

    .success = {34, 197, 94, 255},     /* #22c55e */
    .warning = {234, 179, 8, 255},     /* #eab308 */
    .error_color = {239, 68, 68, 255}, /* #ef4444 */
    .info = {59, 130, 246, 255},

    .dot_close = {239, 68, 68, 255},    /* #ef4444 */
    .dot_minimize = {234, 179, 8, 255}, /* #eab308 */
    .dot_maximize = {34, 197, 94, 255}, /* #22c55e */

    .term_bg = {255, 255, 255, 255},
    .term_fg = {17, 24, 39, 255},
};

/* ── Dark theme (semantic equivalents at low brightness) ─────────────── */
static const ThemeColors DARK = {
    .bg_primary = {26, 26, 29, 255},      /* #1a1a1d */
    .bg_secondary = {35, 35, 40, 255},    /* #232328 */
    .bg_tertiary = {45, 45, 51, 255},     /* #2d2d33 */
    .bg_table_header = {37, 37, 42, 255}, /* #25252a */
    .bg_hover = {46, 46, 52, 255},        /* #2e2e34 */
    .bg_selected = {30, 58, 95, 255},     /* #1e3a5f */
    .bg_selected_inactive = {45, 45, 51, 255},

    .text_primary = {243, 244, 246, 255},   /* #f3f4f6 */
    .text_secondary = {209, 213, 219, 255}, /* #d1d5db */
    .text_tertiary = {156, 163, 175, 255},  /* #9ca3af */
    .text_label = {107, 114, 128, 255},     /* #6b7280 */
    .text_disabled = {75, 85, 99, 255},     /* #4b5563 */
    .text_on_accent = {255, 255, 255, 255},

    .border = {58, 58, 64, 255}, /* #3a3a40 */
    .divider = {45, 45, 51, 255},

    .accent = {96, 165, 250, 255},       /* #60a5fa */
    .accent_hover = {59, 130, 246, 255}, /* #3b82f6 */
    .accent_active = {37, 99, 235, 255},

    .success = {34, 197, 94, 255},
    .warning = {234, 179, 8, 255},
    .error_color = {239, 68, 68, 255},
    .info = {96, 165, 250, 255},

    .dot_close = {239, 68, 68, 255},
    .dot_minimize = {234, 179, 8, 255},
    .dot_maximize = {34, 197, 94, 255},

    .term_bg = {17, 17, 20, 255},
    .term_fg = {209, 213, 219, 255},
};

/* ── runtime state ─────────────────────────────────────────────────────── */
static ThemeColors s_current;
static ThemeColors s_from;
static ThemeColors s_to;
static ThemeID s_current_id = THEME_LIGHT;
static float s_lerp_t = 1.0f;
#define LERP_DURATION 0.2f

/* ── helpers ───────────────────────────────────────────────────────────── */

static SDL_Color lerp_color(SDL_Color a, SDL_Color b, float t) {
  t = clampf(t, 0.0f, 1.0f);
  return (SDL_Color){
      (Uint8)((float)a.r + ((float)b.r - (float)a.r) * t),
      (Uint8)((float)a.g + ((float)b.g - (float)a.g) * t),
      (Uint8)((float)a.b + ((float)b.b - (float)a.b) * t),
      (Uint8)((float)a.a + ((float)b.a - (float)a.a) * t),
  };
}

#define LERP_FIELD(field) out.field = lerp_color(from->field, to->field, t)

static ThemeColors lerp_theme(const ThemeColors *from, const ThemeColors *to,
                              float t) {
  ThemeColors out;
  LERP_FIELD(bg_primary);
  LERP_FIELD(bg_secondary);
  LERP_FIELD(bg_tertiary);
  LERP_FIELD(bg_table_header);
  LERP_FIELD(bg_hover);
  LERP_FIELD(bg_selected);
  LERP_FIELD(bg_selected_inactive);
  LERP_FIELD(text_primary);
  LERP_FIELD(text_secondary);
  LERP_FIELD(text_tertiary);
  LERP_FIELD(text_label);
  LERP_FIELD(text_disabled);
  LERP_FIELD(text_on_accent);
  LERP_FIELD(border);
  LERP_FIELD(divider);
  LERP_FIELD(accent);
  LERP_FIELD(accent_hover);
  LERP_FIELD(accent_active);
  LERP_FIELD(success);
  LERP_FIELD(warning);
  LERP_FIELD(error_color);
  LERP_FIELD(info);
  LERP_FIELD(dot_close);
  LERP_FIELD(dot_minimize);
  LERP_FIELD(dot_maximize);
  LERP_FIELD(term_bg);
  LERP_FIELD(term_fg);
  return out;
}

/* ── public API ────────────────────────────────────────────────────────── */

void theme_init(void) {
  s_current_id = THEME_LIGHT;
  s_current = LIGHT;
  s_from = LIGHT;
  s_to = LIGHT;
  s_lerp_t = 1.0f;
}

void theme_set(ThemeID id) {
  if (id == s_current_id && s_lerp_t >= 1.0f)
    return;
  s_current_id = id;
  s_from = s_current;
  s_to = (id == THEME_DARK) ? DARK : LIGHT;
  s_lerp_t = 0.0f;
}

void theme_toggle(void) {
  theme_set(s_current_id == THEME_DARK ? THEME_LIGHT : THEME_DARK);
}

void theme_auto_detect(void) {
  theme_set(macos_is_dark_mode() ? THEME_DARK : THEME_LIGHT);
}

void theme_tick(float dt) {
  if (s_lerp_t >= 1.0f)
    return;
  s_lerp_t += dt / LERP_DURATION;
  if (s_lerp_t > 1.0f)
    s_lerp_t = 1.0f;
  s_current = lerp_theme(&s_from, &s_to, s_lerp_t);
}

const ThemeColors *theme_get(void) { return &s_current; }
ThemeID theme_current_id(void) { return s_current_id; }

mu_Color theme_to_mu(SDL_Color c) { return (mu_Color){c.r, c.g, c.b, c.a}; }

/* Map our semantic palette onto microui's MU_COLOR_* slots. */
void theme_apply_to_mu(mu_Context *ctx) {
  const ThemeColors *tc = &s_current;
  mu_Style *s = ctx->style; /* ctx->style is already mu_Style* */

  /* spacing tweaks for a more macOS feel */
  s->padding = 8;
  s->spacing = 4;
  s->indent = 16;
  s->title_height = 28;
  s->scrollbar_size = 10;
  s->thumb_size = 10;

  s->colors[MU_COLOR_TEXT] = theme_to_mu(tc->text_primary);
  s->colors[MU_COLOR_BORDER] = theme_to_mu(tc->border);
  s->colors[MU_COLOR_WINDOWBG] = theme_to_mu(tc->bg_primary);
  s->colors[MU_COLOR_TITLEBG] = theme_to_mu(tc->bg_secondary);
  s->colors[MU_COLOR_TITLETEXT] = theme_to_mu(tc->text_primary);
  s->colors[MU_COLOR_PANELBG] = theme_to_mu(tc->bg_secondary);
  s->colors[MU_COLOR_BUTTON] =
      theme_to_mu((SDL_Color){0, 0, 0, 0}); /* transparent */
  s->colors[MU_COLOR_BUTTONHOVER] = theme_to_mu(tc->bg_hover);
  s->colors[MU_COLOR_BUTTONFOCUS] = theme_to_mu(tc->bg_selected);
  s->colors[MU_COLOR_BASE] = theme_to_mu(tc->bg_tertiary);
  s->colors[MU_COLOR_BASEHOVER] = theme_to_mu(tc->bg_hover);
  s->colors[MU_COLOR_BASEFOCUS] = theme_to_mu(tc->accent);
  s->colors[MU_COLOR_SCROLLBASE] = theme_to_mu(tc->bg_tertiary);
  s->colors[MU_COLOR_SCROLLTHUMB] = theme_to_mu(tc->text_disabled);
}
