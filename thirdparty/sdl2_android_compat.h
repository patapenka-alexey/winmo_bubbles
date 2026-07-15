/* SDL2 2.0.16 + NDK r27+ compatibility.
 * android/versioning.h unconditionally #defines __REMOVED_IN via
 * __BIONIC_AVAILABILITY, which emits a hard compile error for
 * functions like ALooper_pollAll. We include versioning.h first
 * (triggering its #pragma once), then nullify the macro so SDL2's
 * call to ALooper_pollAll compiles without the obsoletion attribute. */
#if defined(__ANDROID__)
#include <android/versioning.h>
#undef __REMOVED_IN
#define __REMOVED_IN(api_level, ...)
#endif
