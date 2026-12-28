project('libgusb', 'c', version: '0.4.9', license: 'LGPL-2.1-or-later')
version = meson.project_version().split('.')
configure_file(output: 'config.h', configuration: {'VERSION': '"' + meson.project_version() + '"', 'HAVE_LIBUSB_CAP_HAS_HOTPLUG': 1, 'HAVE_LIBUSB_HAS_CAPABILITY': 1,
    'HAVE_LIBUSB_SET_OPTION': 1, 'HAVE_LIBUSB_GET_PARENT': 1, 'HAVE_LIBUSB_GET_PORT_NUMBER': 1})
subdir('gusb')
needs = [dependency('gio-2.0'), dependency('libusb-1.0'), dependency('json-glib-1.0')]
sources = []
foreach name : ['context', 'device', 'device-event', 'device-list', 'interface', 'bos-descriptor', 'endpoint', 'source', 'util', 'version', 'json-common']
    sources += files(f'gusb/gusb-@name@.c')
endforeach
# In the folder gusb the headers call each other <gusb/...>.
place = include_directories('.', 'gusb')
library = static_library('gusb', sources, header, include_directories: place, dependencies: needs,
    c_args: ['-DG_LOG_DOMAIN="libgusb"', '-DUSB_IDS=""', '-DGUSB_COMPILATION'])
meson.override_dependency('gusb', declare_dependency(link_with: library, include_directories: place, dependencies: needs))
