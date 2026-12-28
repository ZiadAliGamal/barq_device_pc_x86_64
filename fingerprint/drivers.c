#include "drivers.h"

#include <config.h>

#include "drivers_api.h"

GArray *fpi_get_driver_types(void);

const char *drivers_version(void) { return LIBFPRINT_VERSION; }

const char *drivers_find(bool (*is_there)(unsigned vendor, unsigned product, void *data), void *data) {
    g_autoptr(GArray) drivers = fpi_get_driver_types();
    for (guint i = 0; i < drivers->len; i++) {
        // Never given back, as its name goes to the caller.
        FpDeviceClass *driver = g_type_class_ref(g_array_index(drivers, GType, i));
        // Those of tests, which are no USB devices, are there when their variable is set.
        if (driver->type == FP_DEVICE_TYPE_VIRTUAL && g_getenv(driver->id_table[0].virtual_envvar)) return driver->full_name;
        if (driver->type != FP_DEVICE_TYPE_USB) continue;
        for (const FpIdEntry *entry = driver->id_table; entry->vid; entry++) {
            if (is_there(entry->vid, entry->pid, data)) return driver->full_name;
        }
    }
    return NULL;
}
