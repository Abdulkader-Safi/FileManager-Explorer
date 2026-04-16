#pragma once
#include <stdbool.h>
#include <stddef.h>

/* Move a file or directory to the macOS Trash.
   Returns true on success, false on error (sets err_out). */
bool macos_move_to_trash(const char *path, char *err_out, size_t err_len);

/* Open a file with its default application (NSWorkspace). */
bool macos_open_file(const char *path);

/* Detect system appearance: returns 1 for dark, 0 for light. */
int macos_is_dark_mode(void);
