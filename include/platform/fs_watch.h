#pragma once
#include <stdbool.h>

typedef void (*FsWatchCallback)(const char *changed_path, void *userdata);

typedef struct FsWatcher FsWatcher;

FsWatcher *fs_watch_start(const char *path, FsWatchCallback cb, void *userdata);
void fs_watch_stop(FsWatcher *w);
