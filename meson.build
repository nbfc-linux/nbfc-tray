project(
    'nbfc-tray',
    'c',
    version: '1.2.0',
    meson_version: '>=0.60',
    default_options: ['buildtype=release']
)

gnome = import('gnome')
nbfc_tray_resources = gnome.compile_resources(
    'nbfc-tray',
    'nbfc-tray.gresource.xml',
    c_name: 'nbfc_tray_resources',
    install: false,
)

subdir('src')

install_data(
    'nbfc-tray.desktop',
    install_dir: join_paths(
        get_option('sysconfdir'),
        'xdg',
        'autostart',
    ),
)

install_data(
    'tray.png',
    install_dir: join_paths(
        get_option('datadir'),
        meson.project_name(),
    ),
)
