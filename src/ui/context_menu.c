#include "ui/context_menu.h"
#include "ui/theme.h"
#include <string.h>

void context_menu_open(ContextMenu *cm, int x, int y, DirEntry *entries,
                       int count) {
  cm->visible = true;
  cm->x = x;
  cm->y = y;
  cm->entries = entries;
  cm->entry_count = count;
  cm->last_action = CTX_ACTION_NONE;
}

void context_menu_close(ContextMenu *cm) {
  cm->visible = false;
  cm->entries = NULL;
  cm->entry_count = 0;
}

/* ── draw ───────────────────────────────────────────────────────────────────
 */

#define CTX_ITEM(label, action)                                                \
  if (mu_button(ctx, label)) {                                                 \
    result = (action);                                                         \
  }

CtxAction context_menu_draw(mu_Context *ctx, ContextMenu *cm) {
  if (!cm->visible)
    return CTX_ACTION_NONE;

  CtxAction result = CTX_ACTION_NONE;
  bool has_selection = (cm->entry_count > 0);

  /* position popup at mouse coords */
  mu_Rect popup_rect = {cm->x, cm->y, 200, 320};
  mu_layout_set_next(ctx, popup_rect, 0);

  if (mu_begin_popup(ctx, "ctx_menu")) {
    mu_layout_row(ctx, 1, (int[]){-1}, 0);

    if (has_selection) {
      CTX_ITEM("Open", CTX_ACTION_OPEN)
      CTX_ITEM("Open in Terminal", CTX_ACTION_OPEN_IN_TERMINAL)
      mu_label(ctx, "────────────────");
      CTX_ITEM("Rename", CTX_ACTION_RENAME)
      CTX_ITEM("Duplicate", CTX_ACTION_DUPLICATE)
      mu_label(ctx, "────────────────");
      CTX_ITEM("Copy", CTX_ACTION_COPY)
      CTX_ITEM("Cut", CTX_ACTION_CUT)
      CTX_ITEM("Paste", CTX_ACTION_PASTE)
      mu_label(ctx, "────────────────");
      CTX_ITEM("Move to Trash", CTX_ACTION_DELETE_TRASH)
      CTX_ITEM("Delete Permanently", CTX_ACTION_DELETE_PERMANENT)
      mu_label(ctx, "────────────────");
      CTX_ITEM("Copy Path", CTX_ACTION_COPY_PATH)
      CTX_ITEM("Get Info", CTX_ACTION_GET_INFO)
    } else {
      CTX_ITEM("New File", CTX_ACTION_NEW_FILE)
      CTX_ITEM("New Folder", CTX_ACTION_NEW_FOLDER)
      CTX_ITEM("Paste", CTX_ACTION_PASTE)
    }

    mu_end_popup(ctx);
  }

  if (result != CTX_ACTION_NONE) {
    cm->last_action = result;
    context_menu_close(cm);
  }
  /* popup closes itself when user clicks outside (microui handles this) */
  return result;
}
