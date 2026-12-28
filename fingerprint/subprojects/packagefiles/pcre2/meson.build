project('pcre2', 'c', version: '10.47', license: 'BSD-3-Clause')
# What GLib's regular expressions need of it: the library for 8 bits, as its own NON-AUTOTOOLS-BUILD describes.
fs = import('fs')
configure_file(input: 'src/config.h.generic', output: 'config.h', copy: true)
header = configure_file(input: 'src/pcre2.h.generic', output: 'pcre2.h', copy: true)
tables = configure_file(input: 'src/pcre2_chartables.c.dist', output: 'pcre2_chartables.c', copy: true)
sources = [tables]
foreach name : ['auto_possess', 'chkdint', 'compile', 'compile_cgroup', 'compile_class', 'config', 'context', 'convert', 'dfa_match', 'error', 'extuni', 'find_bracket',
        'jit_compile', 'maketables', 'match', 'match_data', 'match_next', 'newline', 'ord2utf', 'pattern_info', 'script_run', 'serialize', 'string_utils', 'study', 'substitute',
        'substring', 'tables', 'ucd', 'valid_utf', 'xclass']
    sources += files(f'src/pcre2_@name@.c')
endforeach
library8 = static_library('pcre2-8', sources, include_directories: include_directories('.', 'src'),
    c_args: ['-DHAVE_CONFIG_H', '-DPCRE2_CODE_UNIT_WIDTH=8', '-DPCRE2_STATIC', '-DSUPPORT_PCRE2_8', '-DSUPPORT_UNICODE', '-DHAVE_MEMMOVE'])
meson.override_dependency('libpcre2-8', declare_dependency(link_with: library8, include_directories: include_directories('.'), compile_args: '-DPCRE2_STATIC', sources: header))
