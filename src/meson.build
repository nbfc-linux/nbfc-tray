gtk = dependency('gtk+-3.0')

conf = configuration_data()
conf.set_quoted('DATA_DIR',
  join_paths(
    get_option('prefix'),
    get_option('datadir'),
    meson.project_name()))
conf.set_quoted('VERSION', meson.project_version())

configure_file(
  input: 'config.h.in',
  output: 'config.h',
  configuration: conf,
)

executable(
    'nbfc-tray',

    [
        'tray.c',
        'fan_popup.c',
    ],

    dependencies: [
        gtk,
    ],

    # GtkStatusIcon is deprecated but still the portable XEmbed tray API.
    c_args: ['-Wno-deprecated-declarations'],

    install: true,
)