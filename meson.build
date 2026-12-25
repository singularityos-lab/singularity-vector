project('singularity-vector', 'c', version: '0.2.0', meson_version: '>= 0.59.0')

i18n = import('i18n')
add_project_arguments('-DGETTEXT_PACKAGE="singularity-vector"', language: 'c')
subdir('po')

foundation_binary = get_option('foundation_binary')
star_burst_dir = get_option('libdir') / 'singularity-vector' / 'plugins' / 'star-burst'

if get_option('legacy_vala')
  add_languages('vala', native: false)
  gnome = import('gnome')
  add_project_arguments('-w', language: 'c')

  cc = meson.get_compiler('c')
  gtk_dep = dependency('sit-1')
  gee_dep = dependency('gee-0.8')
  json_dep = dependency('json-glib-1.0')
  xml_dep = dependency('libxml-2.0')
  zlib_dep = dependency('zlib')
  lcms_dep = dependency('lcms2')
  pango_dep = dependency('pangocairo')
  peas_dep = dependency('libpeas-2')
  math_dep = cc.find_library('m')
  libsingularity_dep = dependency('singularity-1.0', fallback: ['libsingularity', 'libsingularity_dep'])
  libsingularity_proj = subproject('libsingularity')
  pdf_dep = libsingularity_proj.get_variable('libsingularity_pdf_dep')
  tiff_pc = dependency('libtiff-4')
  tiff_dep = declare_dependency(compile_args: ['-I' + tiff_pc.get_variable(pkgconfig: 'includedir')], link_args: ['-L' + tiff_pc.get_variable(pkgconfig: 'libdir'), '-ltiff'])
  draw = subproject('singularity-draw')
  draw_engine_dep = draw.get_variable('vector_engine_dep')

  plugin_lib = shared_library('singularity-vector-plugin',
    files('legacy/plugin/vector_plugin.vala'),
    dependencies: [dependency('gio-2.0')],
    vala_header: 'singularity-vector-plugin.h',
    vala_vapi: 'singularity-vector-plugin.vapi',
    install: true,
    install_dir: [get_option('libdir'), false, false],
  )
  plugin_dep = declare_dependency(link_with: plugin_lib, include_directories: include_directories('.'))


  core_sources = files(
    'legacy/model/paint.vala',
    'legacy/model/color_manager.vala',
    'legacy/model/vector_cms.c',
    'legacy/model/nodes.vala',
    'legacy/model/transforms.vala',
    'legacy/model/live_nodes.vala',
    'legacy/model/generated_nodes.vala',
    'legacy/model/document.vala',
    'legacy/render/raster.vala',
    'legacy/render/text_layout.vala',
    'legacy/render/renderer.vala',
    'legacy/render/brushes.vala',
    'legacy/io/native.vala',
    'legacy/io/svg_writer.vala',
    'legacy/io/svg_reader.vala',
  )

  io_sources = files(
    'legacy/io/formats.vala',
    'legacy/io/pdf_import.vala',
    'legacy/io/dxf.vala',
    'legacy/io/export.vala',
    'legacy/io/draw_exchange.vala',
    'legacy/io/palettes.vala',
  )

  ui_sources = files(
    'legacy/ui/canvas.vala',
    'legacy/ui/canvas_rulers.vala',
    'legacy/ui/inspector_panel.vala',
    'legacy/ui/commands.vala',
    'legacy/ui/forms.vala',
    'legacy/ui/paint_editor.vala',
    'legacy/ui/properties_panel.vala',
    'legacy/ui/appearance_panel.vala',
    'legacy/ui/libraries_panel.vala',
    'legacy/ui/layers_panel.vala',
    'legacy/ui/text_editor.vala',
    'legacy/ui/dialogs.vala',
    'legacy/ui/export_dialogs.vala',
    'legacy/ui/actions.vala',
    'legacy/ui/plugins.vala',
    'legacy/ui/test_script.vala',
    'legacy/ui/ribbon.vala',
    'legacy/ui/window.vala',
    'legacy/ui/agent_intents.vala',
    'legacy/ui/app.vala',
    'legacy/tools/base.vala',
    'legacy/tools/path_edit.vala',
    'legacy/tools/drawing.vala',
    'legacy/tools/edit_tools.vala',
  )

  core_inc = include_directories('legacy/model')
  core_args = ['--pkg', 'zlib', '--pkg', 'posix', '--vapidir=' + meson.current_source_dir() / 'legacy' / 'vapi']
  core_deps = [gtk_dep, gee_dep, json_dep, xml_dep, zlib_dep, lcms_dep, pango_dep, peas_dep, math_dep, libsingularity_dep, tiff_dep]
  app_deps = core_deps + [pdf_dep, draw_engine_dep, plugin_dep]

  resources = gnome.compile_resources('singularity-vector-resources', 'data/dev.sinty.vector.gresource.xml', source_dir: 'data', c_name: 'singularity_vector')

  executable('singularity-vector',
    files('legacy/src/main.vala') + core_sources + io_sources + ui_sources + [resources],
    include_directories: core_inc,
    dependencies: app_deps,
    vala_args: core_args,
    install: true,
  )

  engine_test = executable('vector-engine-test', core_sources + files('legacy/tests/engine_test.vala'),
    include_directories: core_inc,
    dependencies: core_deps,
    vala_args: core_args,
  )
  test('vector-engine', engine_test, env: ['TMPDIR=' + meson.current_build_dir()])

  io_test = executable('vector-io-test', core_sources + io_sources + ui_sources + [resources] + files('legacy/tests/io_test.vala'),
    include_directories: core_inc,
    dependencies: app_deps,
    vala_args: core_args,
  )

  star_burst = shared_module('star-burst',
    files('legacy/plugin/examples/star_burst.vala'),
    dependencies: [dependency('gio-2.0'), json_dep, peas_dep, plugin_dep, math_dep],
    install: true,
    install_dir: get_option('libdir') / 'singularity-vector' / 'plugins' / 'star-burst',
  )
  configure_file(input: 'legacy/plugin/examples/star-burst.plugin', output: 'star-burst.plugin', copy: true)
  test('vector-io', io_test, env: ['TMPDIR=' + meson.current_build_dir(), 'SINGULARITY_VECTOR_PLUGIN_PATH=' + meson.current_build_dir()], timeout: 180, depends: [star_burst])

  executable('vector-showcase', core_sources + files('legacy/tests/showcase.vala'), include_directories: core_inc, dependencies: core_deps, vala_args: core_args, build_by_default: false)
  executable('vector-iconsgen', core_sources + files('legacy/tests/iconsgen.vala'), include_directories: core_inc, dependencies: core_deps, vala_args: core_args, build_by_default: false)
elif foundation_binary == ''
  foundationc = find_program('foundationc')
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'singularity-vector', check: true)
  custom_target('singularity-vector',
    output: 'singularity-vector',
    command: [foundationc, 'build', meson.current_source_dir() / 'singularity-vector', '-o', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: get_option('bindir')
  )
  custom_target('star-burst',
    output: 'libstar-burst.so',
    command: ['sh', '-c', '"$1" build-library "$2" --kind shared -o "$3" && cp -L "$3"/lib/libstar-burst.so "$4"', 'star-burst',
      foundationc, meson.current_source_dir() / 'star-burst', '@PRIVATE_DIR@' / 'bundle', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: star_burst_dir
  )
else
  install_data(foundation_binary,
    rename: 'singularity-vector',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('bindir')
  )
  if get_option('star_burst_library') != ''
    install_data(get_option('star_burst_library'),
      rename: 'libstar-burst.so',
      install_mode: 'rwxr-xr-x',
      install_dir: star_burst_dir
    )
  endif
endif

install_data('star-burst/star-burst.plugin', install_dir: star_burst_dir)
install_headers('singularity-vector/native/vector_plugin.h', subdir: 'singularity-vector')
install_subdir('data/icons/actions',
  install_dir: get_option('datadir') / 'singularity-vector' / 'icons',
  strip_directory: true
)
install_data('data/dev.sinty.vector.desktop', install_dir: get_option('datadir') / 'applications')
install_data('data/dev.sinty.vector.gschema.xml', install_dir: get_option('datadir') / 'glib-2.0' / 'schemas')
install_data('data/dev.sinty.vector.json', install_dir: get_option('datadir') / 'singularity' / 'app-settings')
install_data('data/capabilities/dev.sinty.Collab.Artwork1.ini', install_dir: get_option('datadir') / 'singularity' / 'capabilities')
vector_service_conf = configuration_data()
vector_service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'data/dev.sinty.vector.service.in',
  output: 'dev.sinty.vector.service',
  configuration: vector_service_conf,
  install: true,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)
install_data('data/icons/dev.sinty.vector.svg', install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps')

iride = find_program('iride', required: get_option('iride'))
if iride.found()
  custom_target('iride-icon',
    input: 'data/icons/iride/iride.json',
    output: 'dev.sinty.vector.iride',
    depend_files: files(
      'data/icons/iride/layers/000.svg',
      'data/icons/iride/layers/001.svg',
      'data/icons/iride/layers/002.svg',
      'data/icons/iride/layers/003.svg',
      'data/icons/iride/layers/004.svg',
      'data/icons/iride/layers/005.svg',
      'data/icons/iride/layers/006.svg',
      'data/icons/iride/layers/007.svg',
      'data/icons/iride/layers/008.svg',
      'data/icons/iride/layers/009.svg',
      'data/icons/iride/layers/010.svg',
      'data/icons/iride/layers/011.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

install_subdir('guide/C',
  install_dir: get_option('datadir') / 'singularity' / 'help'
)
