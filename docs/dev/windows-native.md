# The native build on Windows (not supported)

| Item | Content |
|---|---|
| For | The developers and the maintainers of rcssmonitor who try or support the native build on Windows |
| Created | 2026-12-14 |
| Last updated | 2026-12-14 |
| Japanese version | [windows-native_ja.md](windows-native_ja.md) (same content) |
| Distribution | This document is not in the distribution (tarball) (`docs/dev` in `.gitattributes`) |

rcssmonitor is supported on Ubuntu. On Windows, it is built and run in Ubuntu on WSL2, as `docs/windows.md` tells (written in Phase 6 of the plan below). The native build on Windows is not supported: no CI builds it, and some tests assume Linux. This document records how it was built and run in a trial (Phase 5 of the plan [2026-12-12-00_windows-wsl2.md](../plan/2026-12-12-00_windows-wsl2.md), https://github.com/rcsoccersim/rcssmonitor/issues/97 ), for those who try it or support it later.

## 1. The trial

- 2026-12-14, Windows 11 26H2 (OS build 26300.10253), with MSYS2 UCRT64: GCC 16.2.0, CMake 4.5.1 and Qt 6.12.1.
- It did not build at first: `M_PI` was not declared (§4). The trial built it with `-DCMAKE_CXX_FLAGS=-D_USE_MATH_DEFINES`. Then the sources were changed to `std::numbers` of C++20 (D15 of the plan), so that it builds without the flag.
- It runs: the 2D and 3D views, the replay of game logs, File > Open, and the referee's whistle work. The trial ran it with `build/rcss/rcg` in `PATH`. Then the DLL of librcssrcg was put beside `rcssmonitor.exe` (§2).
- It connects to rcssserver in WSL by TCP (§3).
- `ctest`: 71 tests passed, 7 skipped and 5 failed (§4).

## 2. Building and running

1. Install MSYS2 from https://www.msys2.org/ , open "MSYS2 UCRT64" from the Start menu, and update it by `pacman -Syu` (run it again if the window closes).
2. Install the packages:

   ```
   pacman -S --needed git mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-websockets \
     mingw-w64-ucrt-x86_64-qt6-multimedia mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-libdeflate
   ```

3. Build, in the shell of MSYS2 UCRT64:

   ```
   git clone https://github.com/rcsoccersim/rcssmonitor.git
   cd rcssmonitor
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. Run `./build/rcssmonitor.exe`, e.g. with a game log. Windows has no RPATH, so the DLL of librcssrcg is put beside `rcssmonitor.exe` (`rcss/rcg/CMakeLists.txt`). The DLLs of Qt and of MinGW are found in the directory of MSYS2 UCRT64 in `PATH`, so it starts from the shell of MSYS2 UCRT64.

## 3. Connecting to rcssserver in WSL

rcssserver runs in Ubuntu on WSL2 (it does not build natively on Windows).

- By TCP: `rcssserver server::tcp_port=6000` in Ubuntu, and `./build/rcssmonitor.exe --connect --server-host localhost --server-transport tcp --server-port 6000` on Windows.
- `localhost` is `::1` on Windows. rcssserver listens to TCP on a dual-stack socket of IPv6 (`*:6000`), and with WSL 2.6.3 in the default NAT mode, Windows reached it at `::1` and at the address of WSL (`hostname -I` in Ubuntu), but not at `127.0.0.1`. With WSL 3.0.5, `127.0.0.1` worked too (checked for rcssserver, SRV-05).
- By UDP, a program on Windows does not reach rcssserver in WSL in the NAT mode (SRV-05).

## 4. Known issues

- Use `std::numbers` of C++20, not `M_PI` and the other constants of `math.h`: without the GNU extensions (`-std=c++20`), the `math.h` of MinGW defines them only with `_USE_MATH_DEFINES`. The CI on Linux does not find it, as g++ on Linux always defines `_GNU_SOURCE` for C++.
- The tests run with `ctest --test-dir build --output-on-failure`, with `build/` (the DLL of librcssrcg) added to `PATH`, as the tests are in `build/test/`.
- 7 tests are skipped, as expected: `export_batch`, `export_dialog` and `ffmpeg_sink` skip the cases of a fake ffmpeg written as a shell script; `check_desktop_entry` (the desktop entry of Linux) without desktop-file-utils; `scene_3d`, `view_3d_renderer` and `offscreen_view_3d` without OpenGL in the offscreen platform.
- 5 tests fail, as they assume Linux: the tests move `HOME` and `XDG_*` away from the settings of the user, but Qt on Windows does not use them (the cache and the data are under `AppData/Local`), and the configuration file on Windows is `rcssmonitor.ini` in the current directory (`Q_OS_WIN` of `src/options.cpp`), not `~/.rcssmonitor.conf`:
  - `config_dialog` (`trashFigurePacks`) and `figure_pack`: the folder of the figure packs of the user.
  - `log_cache`: the folder of the cache, and a path without a drive (`/cache/logs`).
  - `ui_color_scheme` and `whistle` (`commandLine`): the configuration file in `HOME`.
- `rcssmonitor.exe` has no icon: `src/rcssmonitor.rc` is not in the build.

## 5. To support it

What it needs is in [todo.md](todo.md): T24 (a CI job on Windows, the tests above, the icon) and T25 (the release of Windows binaries).
