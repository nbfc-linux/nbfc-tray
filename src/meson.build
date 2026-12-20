gtk = dependency('gtk+-3.0')

conf = configuration_data()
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
        'sni.c',
        'nbfc.c',
        'nxjson.c',
    ] + nbfc_tray_resources,

    dependencies: [gtk],

    # GtkStatusIcon is deprecated but still the portable XEmbed tray API.
    c_args: ['-Wno-deprecated-declarations'],

    install: true,
)
