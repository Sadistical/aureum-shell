# Aureum

Copyright (c) 2026 The Aureum authors.

The code of Aureum is free software under the GNU General Public License, version 3 or (at your option)
any later version. See `LICENSE` (the GPL version 3 text).

Some widget folders of Aureum's own (`plasma/plasmoids/local.afterglow.*` other than the Oracle menu, and
the `local.aureum.video` wallpaper) say "MIT" in their `metadata.json`. MIT is compatible with the GPL;
the whole package is distributed under GPL-3.0-or-later as stated above.

Aureum's own splash screen (`plasma/look-and-feel/local.aureum.splash/`) says "GPL-2.0-or-later" in its
`metadata.json`. That allows the GPL version 3, under which the whole package is distributed.

## Name and mark

"Aureum" and the stepped-pyramid mark identify this project. The licence covers the code; it does not grant
the right to present a modified version under the Aureum name or mark as if it were this project. Forks are
welcome under the licence: please give yours its own name and say that it is based on Aureum.

## Where the licence texts are

The package installs every licence text below in `/usr/share/licenses/aureum-shell/`: `LICENSE` and this
file at the top, the shared texts under `LICENSES/`, and every licence file that sits beside third-party
work in the tree under `third-party/<its path in the tree>`. After `aureum setup` the same files are in
your home folder, beside the work they cover. In the paths below, `LICENSES/<file>` is
`/usr/share/licenses/aureum-shell/LICENSES/<file>` (and `~/.local/share/aureum-settings/LICENSES/<file>`
after setup); every other path is inside `~/.local/share/`.

## Third-party work included in this package

Each entry: what it is, where it is, its licence, the licence text, and what Aureum changed.
Trademarks and logos named or shown belong to their owners; showing them does not mean those owners
endorse Aureum.

### Fonts

- **JetBrains Mono, Nerd Font build** (`JetBrainsMonoNerdFont-*.ttf` in `aureum-settings/fonts/` and
  `aureum-settings/clock/fonts/`). Copyright 2020 The JetBrains Mono Project Authors
  (https://github.com/JetBrains/JetBrainsMono), patched by the Nerd Fonts project
  (https://github.com/ryanoasis/nerd-fonts). SIL Open Font License 1.1, no Reserved Font Name:
  `aureum-settings/fonts/OFL.txt` and `aureum-settings/clock/fonts/OFL.txt`. Unchanged.
- **Icon sets inside that Nerd Font** (Nerd Fonts 3.5.1; glyph sources:
  https://github.com/ryanoasis/nerd-fonts/blob/master/src/glyphs/README.md). Each set keeps its own licence;
  the upstream copyright and licence notice of each is shipped in `LICENSES/`. Aureum does not change
  them. Glyph counts are those in `JetBrainsMonoNerdFont-Regular.ttf`.

  | Set (glyphs) | Copyright / upstream | Licence | Notice shipped |
  |---|---|---|---|
  | Material Design Icons (6896) | Pictogrammers, https://github.com/Templarian/MaterialDesign-Font | Apache 2.0 | `LICENSES/MaterialDesignIcons-LICENSE.txt`, `LICENSES/Apache-2.0.txt` |
  | Font Awesome Free 6.5.1 (1476) | Fonticons, Inc., https://fontawesome.com | CC BY 4.0 (icons); SIL OFL 1.1, Reserved Font Name "Font Awesome" (font files) | `LICENSES/FontAwesome-6.5.1-LICENSE.txt`, `LICENSES/CC-BY-4.0.txt` |
  | Devicon 2.17.0 and a few vorillaz Devicons (601) | konpa, https://github.com/devicons/devicon; https://github.com/vorillaz/devicons | MIT | `LICENSES/Devicon-MIT.txt`, `LICENSES/Devicons-vorillaz-MIT.txt` |
  | Codicons 0.0.45 (540) | Microsoft, https://github.com/microsoft/vscode-codicons | CC BY 4.0 | `LICENSES/Codicons-CC-BY-4.0.txt` |
  | Octicons 18.3.0 (310) | GitHub Inc., https://github.com/primer/octicons | MIT | `LICENSES/Octicons-MIT.txt` |
  | Weather Icons 2.0.10 (228) | Erik Flowers, https://github.com/erikflowers/weather-icons | SIL OFL 1.1 | `LICENSES/WeatherIcons-OFL-1.1.txt` |
  | Font Awesome Extension 0.0.3 (170) | André Luiz Gava, https://github.com/AndreLZGava/font-awesome-extension | MIT | `LICENSES/FontAwesomeExtension-MIT.txt` |
  | Seti-UI 0.8.1 (160) | Jesse Weed, https://github.com/jesseweed/seti-ui | MIT | `LICENSES/SetiUI-MIT.txt` |
  | Font Logos 1.3.0 (134) | lukas-w, https://github.com/lukas-w/font-logos | Unlicense | `LICENSES/FontLogos-Unlicense.txt` |
  | Nerd Fonts original glyphs (34) | Ryan L McIntyre, https://github.com/ryanoasis/nerd-fonts | MIT (patched fonts: OFL 1.1) | `LICENSES/NerdFonts-LICENSE.txt` |
  | Powerline Extra Symbols (34) | Ryan L McIntyre, https://github.com/ryanoasis/powerline-extra-symbols | MIT | `LICENSES/PowerlineExtra-MIT.txt` |
  | Nerd Fonts extraglyphs: heavy angle brackets, progress indicators (18) | from Hack, Source Foundry Authors, https://github.com/source-foundry/Hack | MIT | `LICENSES/Hack-MIT.txt` |
  | Pomicons 1.001 (11) | Gabriele Lana, https://github.com/gabrielelana/pomicons | SIL OFL 1.1, Reserved Font Name "Pomicons" | `LICENSES/Pomicons-OFL-1.1.txt` |
  | Powerline Symbols (7) | Kim Silkebækken and contributors, https://github.com/powerline/powerline | MIT | `LICENSES/PowerlineSymbols-MIT.txt` |
  | IEC Power Symbols (5) | Joe Loughry, https://github.com/jloughry/Unicode | MIT | `LICENSES/IEC-PowerSymbols-MIT.txt` |
- **Material Symbols Rounded**, a subset (`aureum-settings/clock/fonts/MaterialSymbolsRounded-subset.ttf`),
  by Google (https://github.com/google/material-design-icons). Apache 2.0:
  `aureum-settings/clock/fonts/Material-LICENSE.txt`. Changed: cut down to the glyphs the clock uses.
- Noto fonts are not bundled: the package depends on Arch's `noto-fonts`. The file
  `aureum-settings/NOTO-CJK-LICENSE.txt` (SIL OFL 1.1) is kept from an earlier layout.

### Launcher symbols

- **Glyphs from the Nerd Font above, saved as SVG** (`aureum-settings/symbols/`). 116 of the 136 files are
  single glyphs or letters taken from the bundled JetBrains Mono Nerd Font, recoloured gold. The file
  `aureum-settings/symbols/SOURCES.txt` lists, for each file, the icon set, the glyph, the licence and
  the licence text (Font Awesome: CC BY 4.0; Material Design Icons: Apache 2.0; Devicon and Seti-UI:
  MIT; Font Logos: Unlicense; JetBrains Mono letters: OFL 1.1), using the notices in the table above. Changed: extracted from the font,
  scaled, recoloured. Several of these are logos of other projects and companies (operating systems,
  languages, game consoles, film franchises): trademarks of their owners.

### Web libraries

- **CesiumJS 1.147.0** (`aureum-settings/observatory/web/vendor/cesium/`), Copyright 2011-2026 CesiumJS
  Contributors, https://github.com/CesiumGS/cesium. Apache 2.0, with the licences and notices of the
  third-party code and data it carries (zip.js, Autolinker, tween.js, Knockout, topojson-client,
  mersenne-twister, NVIDIA FXAA, NoSleep, jsep, earcut, kdbush, rbush, basis_universal, KTX-Parse,
  meshoptimizer, pako, protobuf, gltf-WebGL-PBR, ShaderFastLibs, Draco, DOMPurify, LERC,
  GraphemeSplitter, bitmap-sdf, s2geometry, URI.js; Natural Earth imagery, NASA sky box, Mapbox Maki
  icons, moon texture from JHT's Planetary Pixel Emporium): all in
  `aureum-settings/observatory/web/vendor/cesium/LICENSE.md`. Unchanged (the built release).
- **satellite.js 5.0.0** (`aureum-settings/observatory/web/vendor/satellite.min.js`), Copyright (C) 2013
  Shashwat Kandadai, UCSC Jack Baskin School of Engineering. MIT:
  `aureum-settings/observatory/web/vendor/satellite.LICENSE`. Unchanged.
- **TradingView Lightweight Charts™ 4.2.2**
  (`aureum-settings/arena/web/vendor/lightweight-charts.standalone.production.js`), Copyright TradingView,
  Inc., https://www.tradingview.com/. Apache 2.0: `aureum-settings/arena/web/vendor/LICENSE.lightweight-charts`;
  its NOTICE: `LICENSES/NOTICE-lightweight-charts.txt`. Unchanged; the chart keeps its TradingView
  attribution logo (the library's default).

### Plasma widgets, wallpaper plugin and style adapted from others

- **Application Group** widget by Keyaruga (`plasma/plasmoids/com.keyaruga.applicationgroup/`),
  https://github.com/keyaruga33/application-group-widget. GPL-3.0 (upstream does not say "or later"):
  `LICENSES/GPL-3.0.txt`. Changed by Aureum (it is the dock drawer): see `AUREUM-CHANGES.txt` in its folder.
- **Kickoff**, KDE Plasma's menu (`plasma/plasmoids/local.afterglow.oracle-menu/`), by the KDE contributors
  named in each file's SPDX header. GPL-2.0-or-later and LGPL-2.0-or-later: `LICENSES/GPL-2.0-or-later.txt`,
  `LICENSES/LGPL-2.0-or-later.txt`. Changed: see `AUREUM-CHANGES.txt` in its folder.
- **KDE Image wallpaper** (`plasma/wallpapers/local.afterglow.interactive/`), by the KDE contributors named
  in each file's SPDX header. GPL-2.0-or-later: `LICENSES/GPL-2.0-or-later.txt`. Changed: see
  `AUREUM-CHANGES.txt` in its folder.
- **Breeze Plasma style** by the KDE Visual Design Group (`plasma/desktoptheme/aureum-onyx/`,
  `plasma/desktoptheme/aureum-charcoal/`, `plasma/desktoptheme/afterglow-bar-moon/`),
  https://invent.kde.org/plasma/libplasma. Its metadata says "LGPL" without a version:
  `LICENSES/LGPL-2.0-or-later.txt`. Changed (recoloured; Moon Glass: its panel background and tab bar):
  see `AUREUM-CHANGES.txt` in each folder.

### Code and artwork from other projects

- **Ryoku** by HANCORE-linux, MIT: parts of the Settings app and the clock dashboard began from Ryoku.
  Notices: `aureum-settings/RYOKU-LICENSE.txt` and `aureum-settings/clock/DASHBOARD-LICENSE`.
- **Papirus folder icons**, via the Ryoku folder theme (`icons/AureumGoldFolders/`), GPL-3.0:
  `icons/AureumGoldFolders/LICENSE-GPL-3.0.txt`. Changed: recoloured gold (see the README there).
- **pocket-dots** wallpaper transitions (`aureum-settings/rail/wallfx/`),
  https://github.com/diegoMalagrida/pocket-dots, GPL-3.0: `aureum-settings/rail/wallfx/LICENSE-GPL-3.0`.
  The copied functions are marked in `maps.py`.
- **Fastfetch looks** (`aureum-settings/fastfetch-looks/*/`): 13 presets by aethctl from RyoStore and 26
  ports of the awesome-fastfetch-collection by Chintan Patel
  (https://github.com/Chintanpatel24/awesome-fastfetch-collection), all MIT. Each folder carries its own
  `LICENSE` and `PROVENANCE.txt` saying what was changed.

## Not covered here

Pictures, artwork and sounds that are not named above are not described by this file. The maintainer
is still reviewing where some of them come from, so this file makes no statement about how they are
licensed.
