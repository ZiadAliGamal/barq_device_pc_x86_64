# Where its headers look for it: <gusb/gusb-version.h>.
header = configure_file(input: 'gusb-version.h.in', output: 'gusb-version.h',
    configuration: {'G_USB_MAJOR_VERSION': version[0], 'G_USB_MINOR_VERSION': version[1], 'G_USB_MICRO_VERSION': version[2]})
