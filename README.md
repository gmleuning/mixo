# mixo

A multi-track audio editor and recorder for Windows, macOS and Linux, in the style of the AutoCAD tablet templates: drafting lettering, flat square keys with line pictograms and captions, panels with title tabs, no blue.

mixo is a modified version of [Audacity](https://www.audacityteam.org) 4.1, changed from December 2026 on. It is not made, supported or endorsed by the Audacity Team or by Muse Group.

## What is different

- **Lettering, icons and colors.** AVHershey Duplex, line pictograms drawn for this program, flat square controls, and a light and a dark theme in ink, tan, white and vermilion.
- **Settings.** Everything is in one window: colors, shortcuts, menus and toolbars, archive, and an advanced part.
- **Shortcuts.** Every command can have one.
- **Menus and toolbars.** Every menu and toolbar can be rearranged, renamed, emptied and filled with any command.
- **Archive.** What you don't use can be put away. It leaves the menus, toolbars and windows, but is not deleted.
- **Advanced.** Every value the program keeps, all settings as one text, the source of the interface with an editor, and a JavaScript console.
- **Offline.** No cloud, accounts, usage information, update checks or crash reports.

## When something goes wrong

Start the program with one of these:

| Option | What it does |
| --- | --- |
| `--safe-mode` | starts without your changes to the interface source, and with the archive open |
| `--reset-colors` | puts the original colors back |
| `--reset-menus` | puts the original menus and toolbars back |

## Where things are

| Folder | What is in it |
| --- | --- |
| `src` | the program |
| `muse` | the framework the interface is built on (a changed copy of [muse_framework](https://github.com/musescore/muse_framework)) |
| `au3` | the audio engine and effects |
| `share/fonts`, `share/icons` | the lettering and icons |
| `src/app/configs` | the themes and the built-in lists of colors, menus and archive items |

[BUILDING.md](BUILDING.md) says how to build it.

## License

GNU General Public License, version 3; see [LICENSE.txt](LICENSE.txt). Most source files are GPLv2 or later, except the third-party libraries in `au3/lib-src` and the code for VST3. The copyright of the original remains with its authors.
