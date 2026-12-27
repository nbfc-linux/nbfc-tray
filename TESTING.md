# Testing

## Distributions

Test on every distribution nbfc-linux ships packages for:

- Arch Linux
- Debian Bookworm
- Debian Trixie
- Ubuntu Jammy
- Ubuntu Noble
- Ubuntu Resolute
- Linux Mint 21
- Linux Mint 22
- Fedora 43
- Fedora 44
- Fedora 45
- openSUSE Tumbleweed
- Void Linux
- Alpine Linux

## Fake NBFC

If no "real" nbfc is installed (or the machine has no supported hardware),
use the fake client/server stack from the
[nbfc-lib](https://github.com/nbfc-linux/nbfc-lib) repository (`fake/`).
Its Makefile installs it into PATH under the real names:

    git clone https://github.com/nbfc-linux/nbfc-lib.git
    make -C nbfc-lib install-fake   # installs `nbfc` + `nbfc_service`; honors PREFIX/DESTDIR

Afterwards `nbfc start`, `nbfc status` and `nbfc set ...` work without
hardware or root, and this frontend finds them exactly like the real
package. Usage and deliberate deviations: docstring of `fake/nbfc.py`.

## Fan control

Run `nbfc-tray`: the icon appears once a tray host is available. Clicking the tray icon pops up one
slider per fan plus an Auto toggle. Dragging a fan slider makes the daemon
receive `set-fan-speed`; toggling Auto sends "auto". Verify both with the fake
daemon.

## Tray backends: XEmbed and StatusNotifierItem

nbfc-tray has two tray backends and both need testing:

- **XEmbed** (default on X11, via GtkStatusIcon): test on an X11 session with
  a tray host that speaks the classic system tray protocol, e.g. the XFCE4
  Panel System Tray Plugin or the MATE Panel notification area applet.
- **StatusNotifierItem**: test on a session whose tray host speaks SNI, e.g.
  the KDE Plasma systray (native), or GNOME with an AppIndicator /
  KStatusNotifierItem extension. On X11 force SNI with `nbfc-tray --indicator`;
  on Wayland the app exports StatusNotifierItem over D-Bus automatically
  (GtkStatusIcon has no tray on Wayland).

## X11 and Wayland

Test an X11 session and a Wayland session. On X11 the default backend is
XEmbed; under Wayland the app uses StatusNotifierItem. Confirm the backend
chosen matches the session (the app logs "Tray backend: ..." on stderr).