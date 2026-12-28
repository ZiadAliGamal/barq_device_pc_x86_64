project('libusb', 'c', version: '1.0.30', license: 'LGPL-2.1-or-later')
# As android/jni/libusb.mk builds it.
library = static_library('usb-1.0', files('libusb/core.c', 'libusb/descriptor.c', 'libusb/hotplug.c', 'libusb/io.c', 'libusb/sync.c', 'libusb/strerror.c',
        'libusb/os/linux_usbfs.c', 'libusb/os/events_posix.c', 'libusb/os/threads_posix.c', 'libusb/os/linux_netlink.c'),
    include_directories: include_directories('android', 'libusb', 'libusb/os'), c_args: ['-fvisibility=hidden', '-pthread'])
meson.override_dependency('libusb-1.0', declare_dependency(link_with: library, include_directories: include_directories('libusb')))
