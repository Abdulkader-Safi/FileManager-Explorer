#pragma once
#include "core/filesystem.h"
#include "microui.h"
#include <stdbool.h>

typedef enum {
  CTX_ACTION_NONE = 0,
  CTX_ACTION_OPEN,
  CTX_ACTION_OPEN_WITH,
  CTX_ACTION_OPEN_IN_TERMINAL,
  CTX_ACTION_RENAME,
  CTX_ACTION_COPY,
  CTX_ACTION_CUT,
  CTX_ACTION_PASTE,
  CTX_ACTION_DUPLICATE,
  CTX_ACTION_DELETE_TRASH,
  CTX_ACTION_DELETE_PERMANENT,
  CTX_ACTION_NEW_FILE,
  CTX_ACTION_NEW_FOLDER,
  CTX_ACTION_GET_INFO,
  CTX_ACTION_COPY_PATH,
  CTX_ACTION_SET_FAVORITE,
} CtxAction;

typedef struct {
  bool visible;
  int x, y;
  /* files the menu was opened on */
  DirEntry *entries;
  int entry_count;
  CtxAction last_action; /* set on selection, cleared each frame */
} ContextMenu;

void context_menu_open(ContextMenu *cm, int x, int y, DirEntry *entries,
                       int count);
void context_menu_close(ContextMenu *cm);
CtxAction context_menu_draw(mu_Context *ctx, ContextMenu *cm);
