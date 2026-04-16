#import <Foundation/Foundation.h>
#import <CoreServices/CoreServices.h>
#include "platform/fs_watch.h"
#include <stdlib.h>
#include <string.h>

struct FsWatcher {
    FSEventStreamRef  stream;
    CFRunLoopRef      runloop;
    FsWatchCallback   callback;
    void             *userdata;
    char              watched_path[4096];
};

static void fs_events_cb(
    ConstFSEventStreamRef streamRef,
    void *clientCallBackInfo,
    size_t numEvents,
    void *eventPaths,
    const FSEventStreamEventFlags *eventFlags,
    const FSEventStreamEventId *eventIds)
{
    (void)streamRef; (void)eventFlags; (void)eventIds;
    FsWatcher *w   = (FsWatcher *)clientCallBackInfo;
    char **paths   = (char **)eventPaths;
    for (size_t i = 0; i < numEvents; i++) {
        if (w->callback) w->callback(paths[i], w->userdata);
    }
}

FsWatcher *fs_watch_start(const char *path, FsWatchCallback cb, void *userdata)
{
    FsWatcher *w = (FsWatcher *)calloc(1, sizeof(FsWatcher));
    w->callback = cb;
    w->userdata = userdata;
    strncpy(w->watched_path, path, sizeof(w->watched_path) - 1);

    CFStringRef cf_path = CFStringCreateWithCString(NULL, path,
                              kCFStringEncodingUTF8);
    CFArrayRef paths = CFArrayCreate(NULL, (const void **)&cf_path, 1, NULL);

    FSEventStreamContext ctx = {0, w, NULL, NULL, NULL};
    w->stream = FSEventStreamCreate(
        NULL, fs_events_cb, &ctx, paths,
        kFSEventStreamEventIdSinceNow, 0.5,
        kFSEventStreamCreateFlagFileEvents |
        kFSEventStreamCreateFlagUseCFTypes);

    CFRelease(paths);
    CFRelease(cf_path);

    /* run the stream on a dedicated background thread's runloop */
    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_LOW, 0), ^{
        w->runloop = CFRunLoopGetCurrent();
        FSEventStreamScheduleWithRunLoop(w->stream, w->runloop,
                                         kCFRunLoopDefaultMode);
        FSEventStreamStart(w->stream);
        CFRunLoopRun();
    });

    return w;
}

void fs_watch_stop(FsWatcher *w)
{
    if (!w) return;
    if (w->stream) {
        FSEventStreamStop(w->stream);
        FSEventStreamInvalidate(w->stream);
        FSEventStreamRelease(w->stream);
        w->stream = NULL;
    }
    if (w->runloop) {
        CFRunLoopStop(w->runloop);
        w->runloop = NULL;
    }
    free(w);
}
