// What the service asks about the drivers themselves. In C, since their own headers are no C++.
#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
// The version of libfprint.
const char *drivers_version(void);
// The name of the first reader that a driver knows and IS_THERE says is there; NULL when there is none. Opens nothing.
const char *drivers_find(bool (*is_there)(unsigned vendor, unsigned product, void *data), void *data);
#ifdef __cplusplus
}
#endif
