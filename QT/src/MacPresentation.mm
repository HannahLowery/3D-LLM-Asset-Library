#include "MacPresentation.h"

#import <AppKit/AppKit.h>

void setMacFullScreenPresentation(bool fullScreen)
{
    NSApplicationPresentationOptions options = fullScreen
        ? (NSApplicationPresentationAutoHideMenuBar | NSApplicationPresentationAutoHideDock)
        : NSApplicationPresentationDefault;
    [NSApp setPresentationOptions:options];
}
