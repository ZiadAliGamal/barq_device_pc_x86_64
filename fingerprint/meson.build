# Android's service for fingerprint readers, as one program with everything in it. README.md; scripts/image/fingerprint.sh of the main
# repository calls this.
project('barq-fingerprint', 'c', 'cpp', meson_version: '>=1.3', version: '1.0', license: 'Apache-2.0',
    default_options: ['default_library=static', 'buildtype=release', 'b_ndebug=if-release', 'cpp_std=c++20', 'cpp_rtti=false', 'wrap_mode=nofallback'])
cc = meson.get_compiler('c')

subproject('libffi')
subproject('pcre2')
subproject('libusb')
subproject('proxy-libintl')
subproject('glib', default_options: ['tests=false', 'introspection=disabled', 'nls=disabled', 'libmount=disabled', 'selinux=disabled', 'xattr=false',
    'glib_debug=disabled', 'man-pages=disabled', 'documentation=false', 'dtrace=disabled', 'systemtap=disabled', 'sysprof=disabled', 'libelf=disabled'])
subproject('json-glib', default_options: ['introspection=disabled', 'documentation=disabled', 'tests=false', 'conformance=false', 'installed_tests=false',
    'nls=disabled', 'man=false'])
subproject('gusb')
subproject('pixman', default_options: ['tests=disabled', 'demos=disabled', 'gtk=disabled', 'libpng=disabled', 'openmp=disabled'])
# The system's own, for the readers that encrypt what they send.
meson.override_dependency('openssl', declare_dependency(version: '3.0', link_args: get_option('system') / 'libcrypto.so',
    compile_args: '-I' + get_option('boringssl')))
libfprint = subproject('libfprint', default_options: ['drivers=' + get_option('drivers'), 'introspection=false', 'doc=false', 'installed-tests=false',
    'udev_rules=disabled', 'udev_hwdb=disabled'])

interface = get_option('interface')
sources = run_command('find', interface, '-name', '*.cpp', check: true).stdout().strip().split('\n')
executable('android.hardware.biometrics.fingerprint-service.barq', 'service.cpp', 'drivers.c', sources, include_directories: libfprint.get_variable('root_inc'),
    cpp_args: ['-I' + interface / 'include', '-fvisibility=hidden', '-Wall', '-Wextra', '-Wno-unused-parameter', '-Wno-missing-field-initializers'],
    dependencies: [libfprint.get_variable('libfprint_private_dep'), cc.find_library('binder_ndk'), cc.find_library('log')],
    link_with: libfprint.get_variable('libfprint_drivers'), link_args: ['-static-libstdc++', '-Wl,--gc-sections', '-Wl,-z,now', '-Wl,--exclude-libs,ALL'], install: true)
