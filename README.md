# Dock

![Dock on RenkuOS](img/screenshot.png)

A macOS-style dock for RenkuOS: a floating shelf of application icons along
the bottom, left, right or top edge of the screen.

- **Magnification**: icons swell as the pointer passes over them, with a
  label above the one under the pointer.
- **Pinned and running apps**: pinned apps come first; apps you run that aren't
  pinned appear after a separator while they're running. A dot marks running
  apps. Trash sits at the end.
- **Click** opens an app (it bounces until it's up) or brings its windows to the
  front. Clicking Tracker with no windows open opens your home folder.
- **Right-click** an app for its window list, *Keep in Dock*, *Show in
  Tracker*, *Hide* and *Quit*. Right-click Trash to open or empty it.
  Right-click a separator for magnification, auto-hide, the position on
  screen, the settings window and quit.
- **Drag** apps along the dock to reorder them, or up and away to remove them.
  Drop an app from Tracker onto the dock to pin it, drop files on an app to open
  them with it, or drop them on Trash.
- **Frosted shelf**: the dock captures the desktop behind itself and draws a
  blurred, tinted copy.
- **See-through shelf**: or let what's really behind the dock show, as clear
  as you like.
- **Pictures of minimized windows**: a minimized window can get its own tile,
  showing what was in it.
- **Animated windows**: windows shrink into the dock when you minimize them,
  and grow out of it when you open them again.

**The compositor must be on** for the live view behind a see-through shelf, the
pictures of minimized windows and the window animations: turn on
*Compositor* in the Appearance preferences and restart. It's off by default,
and needs a recent RenkuOS. Everything else works without it; a see-through
Dock then shows a blurred copy of the desktop, and the slider sets how much.

## Preferences

![Dock in the Preferences menu](img/screenshot-preferences-menu.png)
![Dock preferences](img/screenshot-settings.png)

Dock has its own preference panel, listed as *Dock* under Preferences in the
Deskbar menu, laid out like the Dock panel in macOS. It also opens from
*Dock settings…* in the separator's menu, or by opening Dock again from
Tracker. It sets:

- **Size** of the icons
- **Magnification**, from *Off* up to *Large*, where the icon under the
  pointer grows to 192 pixels
- **See-through Dock**: shows what is behind the shelf, live but not blurred,
  with a **Transparency** slider from *Solid* to *Clear* (live with the
  compositor on)
- **Dock position on screen**: bottom, left, right or top
- **Minimized window animation**: *None* or *Lava lamp*. This is RenkuOS's own
  setting, also in Appearance, for all windows; they pour into the Deskbar.
  Needs the compositor
- **Minimize windows into application icon**, on by default: when off, each
  minimized window gets its own tile next to the Trash, between two lines;
  click it to bring the window back
- **Show pictures of minimized windows**: what was in the window, on its tile.
  Turning it on gives each minimized window its own tile. Needs the
  compositor. When off, and for windows minimized before Dock started, the
  tile shows the application's icon on a small window
- **Animate windows to and from the Dock**: a window you minimize with the
  mouse shrinks into its tile, or its application's icon, and grows out of it
  again. Needs the compositor and a RenkuOS from 2027 or later, and is off
  while the lava lamp is on. Windows minimized with the keyboard don't shrink
- **Start Dock at login**, on unless you turn it off
- **Automatically hide and show the Dock**
- **Animate opening applications**: the bounce while an application starts
- **Show indicators for open applications**: green dots under running ones
- **Show recent applications in Dock**: up to three recently used
  applications that aren't already in the dock, after their own separator
- **Dock icon**: *Rising dots* or *App tiles*, the icon of Dock and its
  preference panel

![Two minimized windows, with their pictures](img/screenshot-minimized-window.png)

*Window title bar double-click action* is on the panel but grayed out, as a
future enhancement: on RenkuOS it belongs to the window server (app_server),
which always minimizes on a title bar double-click.

![Magnification at Max](img/screenshot-magnification.png)

Changes apply straight away, and *Defaults* puts everything back. The panel
works whether or not the dock is running. Settings are saved in
`~/config/settings/Dock settings`.

## Icons

![The two Dock icons](img/icons.png)

Both icons are in the RenkuOS colors and stand on a frosted dock shelf, seen
in the three-quarter view of the other RenkuOS icons:
*Rising dots* puts the three dots of the RenkuOS logo on it, *App tiles*
three application tiles; their rising sizes read as magnification. They're
drawn in code by `resources/icons/make_icons.py` (with the small HVIF writer
`hvif.py`), which writes the `.hvif` files, openable in Icon-O-Matic, and
the icon resources in the `.rdef` files:

    python3 resources/icons/make_icons.py
    python3 resources/icons/make_icons.py --preview /tmp/icons

`--preview` renders PNGs with the RenkuOS tree's `hvif2png`
(`jam -q '<build>hvif2png'` builds it).

Choosing an icon in the preferences writes it into both programs, as their
icon attribute and resource, so it survives RenkuOS re-reading a program's
resources. Dock puts the chosen icon back when it starts, after a
reinstall. A read-only copy, from a package, keeps the default icon.

## Installing

### From a package

Download the `.hpkg` from the newest release on the
[Releases page](https://github.com/Drake3d/RenkuOS-Dock/releases) and install it
in Terminal:

    pkgman install renku_dock-*.hpkg

To install it in your home folder instead of the system, add `--home`.

Once it's installed, a message offers to start Dock right away; after that it
starts every time you log in, unless you turn off *Start Dock at login* in
its preferences.
Its preference panel is *Dock* under Preferences in the Deskbar menu. To
remove it: `pkgman uninstall renku_dock`.

Files in a package can't be changed, so with a packaged Dock the icon picked
in the preferences shows in the dock itself, while Tracker and Deskbar keep
the default *Rising dots*.

### From source, on RenkuOS

On RenkuOS, from this folder:

    ./install.sh

This builds both programs. It puts Dock in `~/config/non-packaged/apps`, set
to start at login (unless *Start Dock at login* is off), and the preference
panel in
`~/config/non-packaged/preferences`, linked into the Preferences menu. To
install binaries built elsewhere instead, run
`./install.sh path/to/Dock path/to/DockPreferences`.
Use either the package or `install.sh`, not both: each starts Dock at
login.

## Building

Cross-compiling from a host with a RenkuOS build tree (x86_64):

    RENKU_SOURCE=/path/to/Source ./build.sh

This makes `objects/Dock` and `objects/DockPreferences`;
`./build.sh package` also makes the package,
`objects/renku_dock-<version>-x86_64.hpkg`, with the version from
`packaging/VERSION`. On RenkuOS itself,
run `make` for Dock and `make -f Makefile.preferences` for the preference
panel; this needs the headers of a RenkuOS recent enough to have the
compositor. To build them in the tree, copy this folder to `src/apps/dock` and add
it to `src/apps/Jamfile`.

## Translating

Dock and its preference panel each have their own catalog. The English
catkeys, made from the sources, are `locales/Dock/en.catkeys` and
`locales/DockPreferences/en.catkeys`. To add a language, copy each to
`<language>.catkeys` in the same folder (`de.catkeys`, for example), change
`english` in the first line to the language's name, and replace the last
column of each line with the translation.

`./build.sh` builds the catalogs into `objects/catalogs`, the package carries
them in `data/locale/catalogs`, and `./install.sh` installs them. After
changing text in the sources, run `./build.sh catkeys` to update the English
catkeys.

## Source layout

    src/              the application and its window
    src/model/        dock items and settings
    src/preferences/  the settings window and the preference panel app
    src/views/        the dock view: layout, drawing, animation and input
    resources/        Dock.rdef and DockPreferences.rdef, icons/ for the icons
    packaging/        the package recipe, its version and login job
    locales/          the catkeys of Dock and DockPreferences, for translating
    img/              screenshots

## Known limits

Planned work and these limits are tracked in [TODO.md](TODO.md) and the
[issues](https://github.com/Drake3d/RenkuOS-Dock/issues).

- On the right or top, the dock can overlap Deskbar while it's magnified.
- A see-through Dock isn't blurred: RenkuOS has no blur for windows without a
  border yet.
- The frosted background is captured when the dock grows or when you switch
  workspace, so a window moved behind the shelf shows through slightly stale
  until then.
- Maximized windows go underneath the dock. RenkuOS has no API for reserving
  screen space, so turn on auto-hide if that gets in the way.
