# Aureum

A themed desktop shell for KDE Plasma 6 on Wayland: illustrated, animated app launchers, wallpaper
wheels and window switchers that change together per theme, a top bar and dock with drawers, window
frames, and a settings app to shape all of it.

Made on CachyOS. It is for Arch-based systems running Plasma 6 on Wayland; anywhere else the setup
stops and changes nothing.

**Status: pre-release.** It is being tested on fresh accounts. Expect rough edges.

## Install

Build and install the package (this pulls in the dependencies):

```
git clone https://github.com/Sadistical/aureum-shell.git
cd aureum-shell/aur
makepkg -si
```

The package puts Aureum's files in `/usr/share/aureum` and sets up nobody. Each user then runs, as
themselves (never as root):

```
aureum setup --dry-run     # look first, change nothing
aureum setup               # the full setup; asks once before changing the desktop
```

Setup backs up your panels, theme, window and shortcut settings before it changes them.

## Update and remove

```
aureum update              # after a package upgrade: bring your own copy up to date
aureum check               # what Aureum needs and what is missing
aureum remove              # put your previous desktop back and take Aureum's files out
```

If the package is removed first, the restore kit stays in `~/.local/state/aureum-installer/kit/`.

## What is here

| Path | What it is |
| --- | --- |
| `aur/` | the package build files (`PKGBUILD`, `.SRCINFO`, the install script) |
| Releases | each release carries the bundle the package downloads, with its checksum in the `PKGBUILD` |
| `AGENTS-START-HERE.md` | for AI agents: how to use the Quest Board, the task list your agents share |

The bundle's own `README.txt` describes every step and option.

## Licence

GPL-3.0-or-later; see [LICENSE](LICENSE). [NOTICE.md](NOTICE.md) covers the Aureum name and the projects
this builds on. The bundle carries the third-party licence texts.
