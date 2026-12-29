# Audio Switcher for Stream Deck

Choose an input or output device with a Stream Deck key. On Windows, select **Default**, **Communications** or **All** to change both roles together.

- **Set Audio Device** selects one device. With All selected, the key shows active only when both roles match.
- **Toggle Audio Device** switches between two devices based on the current system default.
- **Cycle Audio Devices** steps through an ordered list and skips unavailable devices. Select a device and click **Add**. Use **↑** to reorder the list, **×** to remove a device and **Icon** to assign a PNG, JPEG or WebP image. The key shows the current device's position when it has no icon. Give each entry a title or pair an output with a microphone. A missing paired microphone stops the switch and shows an alert. Input and output lists are saved separately.
- **Audio Device Volume** on Stream Deck+ follows the current device. Turn to adjust volume by 1–10% per step. Press to mute or unmute. Tap the screen to browse connected devices, turn to select one, and tap or press to switch. Hardware without a master volume control can still be selected.
- **Shared device icons** on Windows and macOS apply across keys and dials. A Cycle entry's own icon takes priority.

## Installation

Choose your installer from the [latest release](https://github.com/idontwantfame/StreamDeck-AudioSwitcher/releases/latest) and double-click it with Stream Deck 6.4 or later.

- **Windows 10+ x64** uses `AudioSwitcher-Windows-x64.streamDeckPlugin`.
- **macOS 13.3+** uses `AudioSwitcher-macOS-Universal.streamDeckPlugin` on Intel and Apple silicon. It may appear later if GitHub is waiting for a Mac runner.

These community builds lack publisher signing and Apple notarization. **Back up your Stream Deck profiles before installing.** This fork retains the original plugin and action UUIDs, so it upgrades an existing Audio Switcher installation in place.

### Linux with OpenDeck

Download **AudioSwitcher-OpenDeck-Linux.streamDeckPlugin** from [Releases](https://github.com/idontwantfame/StreamDeck-AudioSwitcher/releases). This build uses Python 3 and `pactl` with PipeWire's PulseAudio compatibility service or PulseAudio. Close OpenDeck before installing.

```sh
unzip AudioSwitcher-OpenDeck-Linux.streamDeckPlugin
sh com.fredemmott.audiooutputswitch.sdPlugin/install-linux.sh
```

The installer detects existing OpenDeck and Flatpak plugin directories. Pass a custom plugins directory as the first argument if needed. If installed via OpenDeck's file picker, run the script in the installed plugin folder to restore execute permissions.

Set, Toggle and Cycle support inputs and outputs. On a Set key, enable **Cycle ports when already active** to step through available ports on a sound card. Switching also moves streams from the previous default. The Linux build omits the Stream Deck+ dial and shared icons. Cycle entries can still have individual icons and titles.

## Device recovery

After a reconnect, reboot or wake, Audio Switcher checks the saved endpoint ID and then the physical device's Windows container ID. When hardware identity is unavailable, a unique full name match can update the saved ID. **Fuzzy** also tries names without Windows numbering prefixes. These looser matches are temporary. Disabled or unplugged endpoints stay assigned. If multiple devices match equally well, select the intended one in the inspector.

By default a switch completes once the system reports the new default. **Wait for audio activity** additionally checks Windows audio levels. While confirmation is pending, the key ignores further presses for up to ten seconds.

The diagnostic log is `com.fredemmott.audiooutputswitch.log` in `%APPDATA%\Elgato\StreamDeck\logs` on Windows and the temporary directory on macOS. It records device IDs and switch timings and keeps one rotated copy at approximately 1 MiB. See [troubleshooting](TROUBLESHOOTING.md).

## GitHub builds and releases

The [build workflow](.github/workflows/ci.yml) runs on pushes, pull requests and manual runs. Enable Actions in your fork and use **Actions → Build Audio Switcher → Run workflow** for a test build. Extract the ZIP from **Windows**, **macOS** or **OpenDeck**.

For a public release, set the three-part version in `CMakeLists.txt`, then push a matching tag such as `v3.4.0`. GitHub supplies the fourth version component from the workflow run number. Each platform publishes its installer as soon as its own checks pass. Tags containing a hyphen produce prereleases.

If GitHub cancels a tagged build because no Mac runner picked up the job, [the retry workflow](.github/workflows/retry-macos.yml) requests another attempt for macOS and its publication job, up to 20 attempts in total. For a manual retry, open the original run and re-run the macOS job.

Local CMake packages contain only the host platform. Build the separate OpenDeck archive with `python3 scripts/package-opendeck.py` and run its tests with `python3 -B tests/test_opendeck.py`.

# Build From Source

## Prerequisites

- Build host OS: Windows or macOS (`Linux/WSL` is not supported for this plugin build)
- CMake 3.24+
- A C++20 compiler/toolchain
- `git`

AudioDeviceLib is included in `third_party/`. CMake downloads the Stream Deck C++ SDK and its dependencies on the first build.

## Supported Toolchains

- Windows: MSVC (Visual Studio 2022 Build Tools or newer) + CMake + Ninja
- macOS: Apple Clang + CMake (+ `make` for the provided Makefile)

MinGW/MSYS2 is currently not supported for this project due to dependency/toolchain incompatibilities.

## Windows (PowerShell, No Visual Studio IDE)

Install required tools:

```powershell
winget install --id Git.Git -e
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--wait --quiet --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.Windows11SDK.22621 --includeRecommended"
```

Build and package (from a regular PowerShell):

```powershell
cd <repo>
powershell -ExecutionPolicy Bypass -File scripts\build-windows-msvc.ps1 -Configuration Release
```

The script auto-initializes MSVC build tools and prefers native Windows `cmake.exe` (not MSYS2 CMake) if both are installed.

If Stream Deck says the plugin is already installed, build with a higher `VersionBuild` value:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-windows-msvc.ps1 -Configuration Release -VersionBuild 42
```

Package output:

- `dist\com.fredemmott.audiooutputswitch.streamDeckPlugin`

Install by double-clicking the generated `.streamDeckPlugin` file.

## macOS Quick Start (Makefile)

```bash
make test package
```

This will:

- configure CMake in `build/`
- build the plugin binary
- stage install files under `build/stage/com.fredemmott.audiooutputswitch.sdPlugin`
- create `dist/com.fredemmott.audiooutputswitch.streamDeckPlugin`

## Common Build Commands

```bash
# configure + build only
make build

# create install tree only (no zip package)
make install

# debug build
make package BUILD_TYPE=Debug

# choose generator explicitly
make package GENERATOR=Ninja
```

If CMake reports a path mismatch in `build/_deps/*` (for example after copying the repo between machines/OSes), delete the build tree and reconfigure:

```bash
make clean
make test package
```

## Manual CMake Flow (without Makefile)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/build/stage/com.fredemmott.audiooutputswitch.sdPlugin"
cmake --build build --config Release
cmake --install build --config Release
cmake -E make_directory dist
cmake -E chdir build/stage cmake -E tar cf "$PWD/dist/com.fredemmott.audiooutputswitch.streamDeckPlugin" --format=zip com.fredemmott.audiooutputswitch.sdPlugin
```

## Credits

The OpenDeck backend and installer are adapted from [Beciu's Linux PR](https://github.com/Medivis/StreamDeck-AudioSwitcher/pull/1). Port cycling is inspired by [djismgaming](https://github.com/djismgaming/Linux-StreamDeck-AudioSwitcherPlus), device titles by [DannAberHardt](https://github.com/DannAberHardt/StreamDeck-Audio_Switcher_Plus), and paired switching, dial event handling and shared icons by [Morgan Scruggs](https://github.com/morganscruggs/StreamDeck-Audio_Switcher_Plus). The SDK patch includes Morgan Scruggs' MIT-licensed dial event changes.

Based on [Fred Emmott's Audio Switcher](https://github.com/fredemmott/StreamDeck-AudioSwitcher) and [Medivis 3.3.0](https://github.com/Medivis/StreamDeck-AudioSwitcher/commit/b57a23e). Windows enumeration checks draw on [gomeng-dev's reliability fixes](https://github.com/gomeng-dev/StreamDeck-AudioSwitcher/commit/656e69e). Thanks to EreTIk for documenting the COM interface and LordValgor for the original plugin idea.

Windows switching relies on undocumented APIs and may be affected by OS changes.

# License

This project is [MIT-licensed](LICENSE), except for the icons.

The icons in `sdPlugin/` are generated from [Font Awesome Free](https://fontawesome.com) 6.5.2 icons (`headphones-simple`, `display`, `volume-high`, `sliders`) by Fonticons, Inc., licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) - see [art/fontawesome/LICENSE.txt](art/fontawesome/LICENSE.txt). They were recolored and composed onto key backgrounds by [art/build_icons.py](art/build_icons.py):

```
python -I art/build_icons.py "C:\Program Files\Google\Chrome\Application\chrome.exe" sdPlugin
```

The property inspector's layout and styling are adapted from Morgan Scruggs' [Audio Switcher Plus](https://github.com/morganscruggs/StreamDeck-Audio_Switcher_Plus) (MIT).
