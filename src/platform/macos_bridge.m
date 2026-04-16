#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#include "platform/macos_bridge.h"
#include <string.h>

bool macos_move_to_trash(const char *path, char *err_out, size_t err_len)
{
    @autoreleasepool {
        NSString *nsPath = [NSString stringWithUTF8String:path];
        NSURL    *url    = [NSURL fileURLWithPath:nsPath];
        NSError  *error  = nil;

        BOOL ok = [[NSFileManager defaultManager]
                   trashItemAtURL:url resultingItemURL:nil error:&error];
        if (!ok && err_out && error) {
            const char *msg = [[error localizedDescription] UTF8String];
            strncpy(err_out, msg ? msg : "unknown error", err_len - 1);
            err_out[err_len - 1] = '\0';
        }
        return ok == YES;
    }
}

bool macos_open_file(const char *path)
{
    @autoreleasepool {
        NSString *nsPath = [NSString stringWithUTF8String:path];
        NSURL    *url    = [NSURL fileURLWithPath:nsPath];
        return [[NSWorkspace sharedWorkspace] openURL:url] == YES;
    }
}

int macos_is_dark_mode(void)
{
    @autoreleasepool {
        NSAppearance *app = [NSApp effectiveAppearance];
        if (!app) {
            /* fallback: read from user defaults */
            NSString *style = [[NSUserDefaults standardUserDefaults]
                               stringForKey:@"AppleInterfaceStyle"];
            return ([style isEqualToString:@"Dark"]) ? 1 : 0;
        }
        NSAppearanceName best =
            [app bestMatchFromAppearancesWithNames:@[
                NSAppearanceNameDarkAqua,
                NSAppearanceNameAqua
            ]];
        return [best isEqualToString:NSAppearanceNameDarkAqua] ? 1 : 0;
    }
}
