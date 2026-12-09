# Genma Onimusha — Linux x86-64 experimental

This package includes no game data or recompiled game code. Supply your own supported copy.

The published v0.7.0 Linux release contains a tarball with a terminal launcher. AppImage and the
graphical setup described below are additions for the next release and current source builds.

## AppImage

Download `GenmaOnimusha-<version>-linux-x86_64.AppImage`, make it executable in your file manager
(or run `chmod +x GenmaOnimusha-*.AppImage`), and open it. The setup window lets you browse for your
ISO, `default.xbe`, or extracted game folder. It shows build progress, supports cancellation and
reports errors in a window. Later starts reuse your selected copy and prepared game.
Keyboard navigation and SDL gamepad navigation are enabled; Steam Input can also provide mouse input.
Native Steam Deck Game Mode behavior still needs device testing.

The AppImage contains the same complete SDK, private compiler/sysroot, shader compiler and native
launcher as the tarball. No Zenity, browser, Wine, Proton or development packages are required for setup.
Saves/settings/builds remain in the XDG directories below, outside the read-only image.

If FUSE mounting is unavailable, run:

```sh
./GenmaOnimusha-<version>-linux-x86_64.AppImage --appimage-extract-and-run
```

Diagnostic arguments are forwarded unchanged: `--check-install`, `--print-paths`, `--version`,
`--no-gui`, and `--game '/path/to/game.iso'`. Use `--choose-game` to select another copy,
or `--gui --game '/path/to/game.iso'` to show preparation progress for an explicit path.

Do not edit `sdk/config/game.toml`: its development defaults (`assets/default.xbe`, `generated/game`)
are overridden by the launcher's XDG work paths. Those game-derived files are created from your copy
on first start and intentionally are not distributed inside the AppImage.

## Tarball and terminal

Extract the entire folder, then run:

```sh
./GenmaOnimusha --check-install
./GenmaOnimusha --game '/path/to/Genma Onimusha.iso'
```

An extracted folder containing `default.xbe` and the game's directories is also accepted.
The supported XBE SHA-1 is `08bfe432eb55877b5af2dd401b713743c5b751cd`.
The first start recompiles and builds your copy locally using the bundled compiler.
In the next release and current source builds, opening the launcher without arguments on a graphical
desktop also opens setup; `--no-gui` keeps terminal-only behavior.
Later starts can use `./GenmaOnimusha` directly. `--jobs N` limits parallel compilation;
Ctrl+C cancels a build, preserving completed objects. `--build-only` prepares the game without opening it.

Requires x86-64-v2 and glibc 2.35 or newer, a Vulkan-capable GPU/driver, X11 (or XWayland),
and PulseAudio-compatible output. The package includes a Vulkan loader, compiler/sysroot and DXC;
it does not include GPU drivers. No development packages, CMake, Python, Wine or Proton are needed to play.

Settings use `$XDG_CONFIG_HOME/genma-onimusha` (default `~/.config/genma-onimusha`).
Saves use `$XDG_DATA_HOME/genma-onimusha` (default `~/.local/share/genma-onimusha`).
Generated code, compiled game and shader caches use `$XDG_CACHE_HOME/genma-onimusha`
(default `~/.cache/genma-onimusha`). `--print-paths` prints the exact directories.
The extracted package may be read-only. Cache identity changes with the runtime/toolchain;
saves and configuration remain independent of the release folder.

Keyboard/mouse now use the same Warlords-style defaults as Windows: WASD = left stick;
arrows = D-pad; left/right mouse = attack/ready weapon; Space = guard; C = magic;
V = souls; B = check; Enter/Backspace = confirm/cancel; P or Enter = Start; I/M = inventory/map;
3/G = quick turn/Ogre power. SDL gamepads are supported.
Enter also sends Start at the title screen; B/V confirm without sending Start.
Bindings can be edited in the `[keyboard_bindings]` table in `settings.toml`;
see [keyboard and mouse configuration](keyboard-mouse.md). The F1 binding editor is Windows-only.
F11 toggles fullscreen, F3 captures when `XBE_CAPTURE_DIR` is set, Esc exits.

This native Vulkan port is experimental. Menu/F1, HD texture replacements and render scaling
are not available yet, and full visual/audio parity and Steam Deck behavior are still being validated.
WSL/Dozen and the Windows controller test bridge are not needed on native Linux.

Updates are manual: replace the AppImage with the new download and make it executable, or download
the new Linux tarball and extract it into a new folder.
Do not use Windows update scripts. Your XDG saves/settings remain in place; the launcher
rebuilds the game for a changed runtime. See `manifest.json`, `dependencies.lock.json`,
`LICENSE`, `THIRD_PARTY.txt`, `toolchain/usr/share/doc/` and the shader-tools licenses for provenance.

## Release build dependencies

`config/linux-dependencies.lock.json` pins exact Ubuntu package versions and SHA-256 hashes.
Ubuntu mirrors can remove superseded packages; a 404 during dependency preparation happens
before the runtime is compiled. Refresh unavailable entries from the official Ubuntu 22.04
package index, verify their hashes, and rebuild the package before tagging a release.
The v0.7.0 preparation updates glibc 2.35, Linux userspace headers and ncurses patch revisions;
the minimum host requirement remains glibc 2.35.

AppImage generation uses exact versions and SHA-256 hashes from `config/appimage-tools.lock.json`.
The packager rejects incomplete/modified payloads and escaping symlinks, embeds an explicitly pinned
runtime, and validates the produced image by extracting it, checking every payload hash, exercising
the private tools and full synthetic runtime link, and running without FUSE from a different directory.
