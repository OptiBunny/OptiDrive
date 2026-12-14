// version.h -- the launcher's version, shared by app.rc and the About box.
#pragma once

#define APP_VERSION_MAJOR 1
#define APP_VERSION_MINOR 2
#define APP_VERSION_PATCH 0
// Advance only when publishing another OptiDrive release.
#define APP_VERSION_REVISION 1
#define APP_STRINGIFY_INNER(n) #n
#define APP_STRINGIFY(n) APP_STRINGIFY_INNER(n)
#define APP_VERSION_TEXT "v" APP_STRINGIFY(APP_VERSION_MAJOR) "." APP_STRINGIFY(APP_VERSION_MINOR) \
                         "." APP_STRINGIFY(APP_VERSION_PATCH) "-r" APP_STRINGIFY(APP_VERSION_REVISION)
