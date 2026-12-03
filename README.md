# Remote-UI

Frontend application for Remote Two/3 written in [Qt 5](https://doc.qt.io/qt-5/qt5-intro.html) and [QML](https://doc.qt.io/qt-5/qtqml-index.html).

This application is part of the official Remote Two/3 firmware. Custom versions can be built and installed on the device.

It also runs on desktops for local development and testing.
When run on a desktop, the app becomes a device simulator: the input buttons of the Remote Two are shown in a separate window to control the app as on a real device.

![Remote Two Simulator](docs/app_screenshot.png)

## Requirements

- Mac or Linux computer / virtual machine. (A Windows build exists as an experiment, cross-compiled on Linux and
  unsupported, see [docs/static-compile-windows.md](docs/static-compile-windows.md).)
- Qt 5.15 (5.15.19 recommended, 5.15.2 is what the CI uses) and Qt Creator.
- [Remote-Core Simulator](https://github.com/unfoldedcircle/core-simulator) for local development.
- Docker for Remote-Core Simulator and cross-compilation.


## Build

Use the Qt Creator IDE and open the `remote-ui.pro` project file.

A properly configured build kit for Qt 5.15.x is required. Please see our following setup guides and the official Qt documentation for more information:

- See [installation instructions](docs/install.md) on how to set up Qt on Linux (Debian 13, Ubuntu 22.04).
- See [compile a static desktop remote-ui app](docs/static-compile.md) on how to build a static Qt and a
  self-contained UI app binary on macOS or Linux.

The [GitHub build action](.github/workflows/build.yml) is also reference on how our automatic build works.

### Command line build on Linux

With Qt installed as described in the guides above, the `Makefile` in the repository root builds the app without
Qt Creator. `make` without a target lists all targets:

```bash
make linux          # dynamic Qt  -> binaries/Linux-x64/remote-ui
make linux-static   # static Qt   -> binaries/Linux-x64-static/remote-ui
make macos          # macOS, dynamic Qt -> binaries/macOS-<arch>/Remote UI.app   (also macos-static, see docs/static-compile-macos.md)
make linux-x64      # static Qt in the Docker toolchain image, no Qt installation needed -> binaries/linux-x64/release/remote-ui
make ucr2           # Remote Two/3 aarch64 static binary via the Docker toolchain -> binaries/linux-arm64/release/remote-ui
make windows-x64    # experimental Windows x64 static binary via the Docker toolchain -> binaries/windows-x64/release/remote-ui.exe
make test           # unit tests
make run-linux      # start the UI app (also run-linux-static)
```

All cores are used. The newest Qt in `~/Qt/<version>/` is used (`make` without a target shows which); pass
`QT_VERSION=5.15.2` to pick another one, or `QTDIR=<path>` for the dynamic and `QTDIR_STATIC=<path>` for the static Qt
if it lives elsewhere. A Qt of the wrong link type is refused. `. scripts/env/qt-version.sh [version]` selects a Qt
for the whole shell, see [docs/install.md](docs/install.md). The Makefile is only a task runner that calls qmake in a build
directory: never run qmake in the repository root, it would overwrite the Makefile.

## Run

For local development, start the Remote-Core Simulator and run the remote-ui app from Qt Creator.

1. Start Core Simulator docker-compose runtime
2. The application requires environment variables to pass configuration parameters:
  - `UC_TOKEN_PATH`: path to the token file containing the WebSocket Core-API access token for the Core / Simulator.
  - Add `UC_TOKEN_PATH=$CORE_SIMULATOR_PATH/docker/ui-env/ws-token` in the run environment settings.

To run a command line build from a shell, source the environment file of the target and start the binary. The files
set sensible defaults for every variable; set a variable before sourcing to override it:

```bash
. scripts/env/linux.sh        && binaries/Linux-x64/remote-ui          # Linux, dynamic Qt  (= make run-linux)
. scripts/env/linux-static.sh && binaries/Linux-x64-static/remote-ui   # Linux, static Qt   (= make run-linux-static)
. scripts/env/macos.sh && "binaries/macOS-x64/Remote UI.app/Contents/MacOS/Remote UI"   # macOS (= make run-macos, run-macos-static)
. scripts/env/linux-static.sh && binaries/linux-x64/release/remote-ui  # Linux, Docker-built static Qt (= make run-linux-x64)
scripts\env\windows.cmd                                                # Windows, experimental (docs/static-compile-windows.md)
. scripts/env/macos.sh        # macOS: app settings only, e.g. for the Qt Creator run settings
```


### Environment Variables

| Variable              | Description                              | Default                |
| --------------------- | ---------------------------------------- | ---------------------- |
| UC_MODEL              | The model of the hardware: `DEV` (desktop simulator), `UCR2` or `UCR3`; any other value starts `DEV`. On a desktop use `DEV`: `UCR2`/`UCR3` there open an unsupported full-screen window | DEV |
| UC_DISPLAY_WIDTH      | Width of the display (other values for testing only, the layout is not responsive) | 480 |
| UC_DISPLAY_HEIGHT     | Height of the display (other values for testing only, the layout is not responsive) | 850 |
| UC_DISPLAY_SCALE      | Scale factor for the display             | 0.5 on macOS (2x Retina displays), 1 on Linux and Windows |
| UC_SOCKET_URL         | Websocket url of the core                | ws://127.0.0.1:8080/ws |
| UC_TOKEN_PATH         | Location of the token file from the core | None                   |
| UC_RESOURCE_PATH      | Location of the resources directory      | None                   |
| UC_SOUND_EFFECTS_PATH | Location of the sound effects directory  | None                   |
| UC_ICON_FONT_PATH     | Icon font file to load instead of the built-in Font Awesome Free edition, e.g. the licensed font installed by the firmware (docs/icon-font.md) | None |

To test a text fallback font in the desktop UI, set `UC_TEXT_FALLBACK_FONT_PATH` to the absolute
path of a static font file. For a custom UI on a Remote, put the font at `./data/text-fallback.otf`
in the installation archive. On startup, the UI looks for this file in `UC_DATA_HOME` unless an
explicit path is set. Use a font that covers the required characters, such as Noto Sans CJK SC
for Simplified Chinese. The normal text families keep priority and the icon font is unaffected.

## Remote Two/3 Cross-Compilation and Custom Installation

A custom version of the remote-ui app can be installed on the Remote-Two/3 devices.

This requires a static Qt build, since the device doesn't contain any Qt libraries. See [Cross-Compile & Installation](docs/cross-compile.md) documentation.
`make ucr2` runs the cross-compile toolchain container (Docker required).

**Please note:** we can't support a Remote running a custom remote-ui build, and faults caused by a modified
build aren't covered by the warranty, for example a haptic motor worn out by running it around the clock. Your
statutory rights on the hardware are unaffected. Read
[Install a custom version](docs/cross-compile.md#install-custom-version-on-remote-two3) before installing one.

## Security

Please don't report security vulnerabilities in public issues. [SECURITY.md](SECURITY.md) describes how to report
them privately and what to expect from us.

## Contributing

Please read [CONTRIBUTING.md](CONTRIBUTING.md) for details on how to contribute and submit pull requests to us.

## License

The Remote-UI is published under the [GPL v3](LICENSE) open source license.
