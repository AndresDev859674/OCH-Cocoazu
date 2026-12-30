mbedtls_srcs = []
mbedtls_list = run_command(py, '-c', '''
import os,sys
root=sys.argv[1]
for n in sorted(os.listdir(os.path.join(root,'library'))):
  if n.endswith('.c'):
    print('library/'+n)
''', meson.current_source_dir(), check: true).stdout().strip().split('\n')
foreach line : mbedtls_list
  line = line.strip()
  if line != ''
    mbedtls_srcs += files(line)
  endif
endforeach

mbedtls_inc = include_directories('include')
mbedtls_lib = static_library('mbedtls', mbedtls_srcs,
  include_directories: mbedtls_inc,
  c_args: ['-D_FILE_OFFSET_BITS=64'],
  pic: false,
)
mbedtls_dep = declare_dependency(
  link_with: mbedtls_lib,
  include_directories: mbedtls_inc,
)
