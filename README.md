# nbfc-tray

**nbfc-tray** is a system tray applet for controlling notebook fans on Linux.
It is the standalone companion of nbfc-xfce4-tray:
the same fan controls, but as a regular status icon (XEmbed) instead of an XFCE
panel plugin, so it works in any desktop that provides a tray host.

It is written in C.

Clicking the tray icon pops up one slider per fan (0-100) plus an Auto toggle,
exactly like nbfc-xfce4-tray. Fan state is read from the nbfc service over its
unix socket (`nbfc show-variable socket_file`): moving a slider sets that fan's
speed, toggling Auto hands the fan back to nbfc control. There is no Quit
entry; stop the app with `pkill nbfc-tray`.

Installation
------------

### Packages

| Operating System      | Download                       | Command                                        |
|-----------------------|--------------------------------|-------------------------------------------------
| Arch Linux            | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/arch-linux-nbfc-tray-git-0.1.0-1-x86_64.pkg.tar.zst)       | `sudo pacman -U ./arch-linux-nbfc-tray-git-0.1.0-1-x86_64.pkg.tar.zst`         |
| Debian Trixie         | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/debian-trixie-nbfc-tray_0.1.0_amd64.deb)   | `sudo apt install ./debian-trixie-nbfc-tray_0.1.0_amd64.deb`   |
| Debian Bookworm       | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/debian-bookworm-nbfc-tray_0.1.0_amd64.deb) | `sudo apt install ./debian-bookworm-nbfc-tray_0.1.0_amd64.deb` |
| Ubuntu Resolute       | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/ubuntu-resolute-nbfc-tray_0.1.0_amd64.deb) | `sudo apt install ./ubuntu-resolute-nbfc-tray_0.1.0_amd64.deb` |
| Ubuntu Noble          | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/ubuntu-noble-nbfc-tray_0.1.0_amd64.deb)    | `sudo apt install ./ubuntu-noble-nbfc-tray_0.1.0_amd64.deb`    |
| Ubuntu Jammy          | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/ubuntu-jammy-nbfc-tray_0.1.0_amd64.deb)    | `sudo apt install ./ubuntu-jammy-nbfc-tray_0.1.0_amd64.deb`    |
| Linux Mint 22         | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/linux-mint-22-nbfc-tray_0.1.0_amd64.deb)   | `sudo apt install ./linux-mint-22-nbfc-tray_0.1.0_amd64.deb`   |
| Linux Mint 21         | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/linux-mint-21-nbfc-tray_0.1.0_amd64.deb)   | `sudo apt install ./linux-mint-21-nbfc-tray_0.1.0_amd64.deb`   |
| Fedora 45             | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/fedora-45-nbfc-tray-0.1.0-1.x86_64.rpm)       | `sudo dnf install ./fedora-45-nbfc-tray-0.1.0-1.x86_64.rpm`       |
| Fedora 44             | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/fedora-44-nbfc-tray-0.1.0-1.x86_64.rpm)       | `sudo dnf install ./fedora-44-nbfc-tray-0.1.0-1.x86_64.rpm`       |
| Fedora 43             | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/fedora-43-nbfc-tray-0.1.0-1.x86_64.rpm)       | `sudo dnf install ./fedora-43-nbfc-tray-0.1.0-1.x86_64.rpm`       |
| OpenSuse (Tumbleweed) | [0.1.0](https://github.com/nbfc-linux/nbfc-tray/releases/download/0.1.0/opensuse-nbfc-tray-0.1.0-1.x86_64.rpm)        | `sudo zypper install ./opensuse-nbfc-tray-0.1.0-1.x86_64.rpm`     |

Usage
-----

The nbfc service must be running; the tray queries it for the fan list on every
click. The tray icon appears once a tray host is available: XFCE (Status Tray
Plugin), MATE/Cinnamon (built-in), GNOME (needs an AppIndicator/KStatusNotifierItem
extension).
