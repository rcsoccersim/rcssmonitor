# TODO of rcssmonitor (future work)

| Item | Content |
|---|---|
| For | The developers and the maintainers of rcssmonitor |
| Created | 2026-11-25 |
| Last updated | 2026-12-15 |
| Japanese version | [todo_ja.md](todo_ja.md) (same content) |
| Distribution | This document is not in the distribution (tarball) (`docs/dev` in `.gitattributes`) |

The list of the work not done yet in the whole of rcssmonitor, gathered from what the plans (`docs/plan`) left out and what they put off. §2 tells where the porting to the web version (rcssmonitor-web) is tracked.

## How to use it

- An item a row. The numbers (T1, T2, ...) are not renumbered. Items are not removed: their state changes. The numbers W1 to W29, for the web version, are kept in rcssmonitor-web (§2).
- States:
  - Not started: to be done some day.
  - In progress: with a link to its plan.
  - Done: with the number of its PR.
  - Put off: decided not to do, with the reason (so as not to consider it again).
  - Undecided: not decided whether to do, with what to decide.
- Sizes: small (about a day), medium (a few days), large (a week or more; a plan is written).
- When an item starts, a plan is written in `docs/plan`, and linked from here.
- What a plan leaves out or puts off is added here too (its plan and section as the origin).

## 1. rcssmonitor (the desktop version)

### 1.1 Exporting images and videos

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T1 | Videos by Qt Multimedia: made without ffmpeg by `QMediaRecorder` and `QVideoFrameInput` of Qt 6.8 or later. A prototype behind a CMake option (OFF by default), its measurements, and the decision whether to keep it | [F6 §4.8](../plan/2026-11-22-03_frame-export.md), D20 of F6 (stage 9 put off) | Large | Not started. First decide the environment of the prototype (aqtinstall into `~/Qt`, an ubuntu:26.04 container, or a CI job with `continue-on-error`) |
| T2 | Sound in the videos (the referee's whistle and so on) | F6 §8, out of scope of the [overall plan](../plan/2026-11-22-00_v20-features.md) | Medium | Not started |
| T3 | An export that skips the stopped frames | F6 §8 | Medium | Not started. The 3D interpolation expects adjacent indices |
| T4 | Saving the list of the ranges to export to a file, and reading it | F6 §8 | Small | Not started |
| T5 | Recording the screen while playing | F6 §8 | — | Put off: left to OBS and the like |
| T6 | Transitions in a video of joined ranges (fades, captions) | F6 §8 | — | Put off: edited afterwards with ffmpeg ([the Tips of export.md](../export.md#tips)) |

### 1.2 Logs and networks

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T7 | Authentication by a GitHub token: the API's limit raised from 60 to 5000 an hour, and private repositories read | [out of scope of F5](../plan/2026-11-22-02_remote-logs.md) | Medium | Not started. Decide how to keep the token |
| T8 | Playing while downloading (streaming) | out of scope of F5 | Medium | Not started |
| T9 | Downloading rcl (the logs of the commands) | out of scope of F5 | Medium | Not started |
| T10 | wss:// (TLS) connections (through a reverse proxy) | [out of scope of TCP / WebSocket](../plan/2026-11-06_transport.md) | Medium | Not started. The server has no TLS |
| T22 | Report to WSL (microsoft/WSL) that in the mirrored mode of its network, the UDP datagrams larger than 1472 bytes to `127.0.0.1` are lost: `127.0.0.1` is routed through `loopback0` (MTU 1500). rcssmonitor does not receive the messages of rcssserver by UDP there | [out of scope of the plan of Windows and WSL2](../plan/2026-12-12-00_windows-wsl2.md) (D10, §8) | — | Put off: Hidehisa decided not to report it (2026-12-14). The workarounds (TCP, the address of eth0, the NAT mode) are told in `docs/windows.md` (Phase 6 of the plan) |
| T23 | The delay of nearly 10 seconds before rcssmonitor shows a game when it connects by UDP to the address of eth0 in the mirrored mode of WSL (it starts at once in the NAT mode and by TCP) | out of scope of the plan of Windows and WSL2 (4.4.2, §8) | Small | Not started. The cause is not known. Seen with WSL 2.6.3 (4.4.2) and WSL 3.0.5 (4.6.2) |

### 1.3 The 3D view

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T11 | Better handling of the binary rcg (v1 to v3) in 3D | [out of scope of the 3D view](../plan/2026-11-11_3d-view.md) | Small | Not started. Now only read as in 2D |
| T12 | Following the format of the server of the 2.5D simulator | out of scope of the 3D view | Medium | Undecided: after the format is decided |
| T13 | Reviewing drawing features of little value (the realistic grass; having both the detailed and the simple shadows), to have less drawing code of our own | out of scope of the 3D view (the conclusion of the study of Qt Quick 3D) | Medium | Undecided: decide what to drop |
| T14 | Motion matching of the human figures | out of scope of the 3D view | — | Put off: it relies on the poses before, against the principle that a pose is decided from the frames of the log only (§5.2 of the 3D plan) |
| T15 | Porting to Qt Quick 3D | out of scope of the 3D view | — | Put off: the code saved is small, and the port needs work and gives up either the look or the speed. To check it, a small prototype on 2 points (22 figures moved without a shader of our own; the colors of the uniforms) |
| T18 | Larger steps, seats and people of the stands: the web version made them twice as large as rcssmonitor's, in 8 rows instead of 16 (rcssmonitor's crowd is drawn within steps 0.42 m high, about half the real size, too small beside the figures drawn 1.85 m tall). The scale for rcssmonitor is decided by comparing screenshots too | [out of scope of the focus line plan](../plan/2026-12-02-00_focus-line-head.md) (D2), U28 of [the web version's plan](https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/plan/2026-12-02-00_desktop-port.md) | Medium | Not started. A plan is written after the focus line plan is merged |

### 1.4 Tidying the code

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T16 | Tidying the 2D implementation: (1) `src/` into subdirectories by role (e.g. `model`, `geom`, `view`, `view2d`, `view3d`, `app`), with the direction of the dependencies kept by a test; (2) `Options` divided, separating the model and the view | out of scope of the 3D view (2026-11-17, the user) | Large | Not started. A plan is written |
| T19 | `std::byteswap` (C++23) in place of the swaps of `rcss/rcg/detail/byteorder.h` | [out of scope of the plan of Windows and WSL2](../plan/2026-12-12-00_windows-wsl2.md) (§8) | Small | Not started. After rcssmonitor moves to C++23 |
| T20 | `UInt32` of `rcss/rcg/types.h` is `std::int32_t`, not unsigned. Making it `std::uint32_t` changes an installed header and the values of the fields of that type (e.g. `ShowInfoT::time_`) | out of scope of the plan of Windows and WSL2 (§2.3, §8) | Small | Undecided: whether to change it, with the users of librcssrcg in mind |
| T21 | Move `rcss/rcg/line_parser.h`, which is not installed, into `rcss/rcg/detail/`, as `rcss/rcg/detail/byteorder.h`, so that the headers not installed are told from the installed ones by the directory | out of scope of the plan of Windows and WSL2 (§8) | Small | Not started |

### 1.5 Sound

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T17 | Sound effects besides the whistle (cheers and so on) | out of scope of the overall plan | Medium | Not started |

### 1.6 Windows

| # | Item | Origin | Size | State |
|---|---|---|---|---|
| T24 | Supporting the native build on Windows (MSYS2 UCRT64; [windows-native.md](windows-native.md)): a CI job on Windows; the 5 tests that assume Linux (`config_dialog`, `ui_color_scheme`, `whistle`, `log_cache`, `figure_pack`: `HOME`, `XDG_*`, `~/.rcssmonitor.conf`, a path without a drive); the DLL of librcssrcg for the tests in `build/test/`; the icon of `rcssmonitor.exe` (`src/rcssmonitor.rc` in the build) | [out of scope of the plan of Windows and WSL2](../plan/2026-12-12-00_windows-wsl2.md) (D12, §8) | Large | Not started. Not supported now (D12) |
| T25 | Releasing binaries for Windows: the DLLs of Qt and MinGW and the plugins of Qt (e.g. by `windeployqt6`), a zip, the texts of the licenses (Qt under the LGPL and the others), a check on a Windows without MSYS2, the steps in `docs/dev/release.md`, and the warning of Windows on an executable not signed. It needs T24 first (the support reconsidered, a CI job on Windows, the tests). Like the AppImage, which 20.0.0 stopped providing, binaries are a burden to maintain | out of scope of the plan of Windows and WSL2 (D14, §8) | Large | Undecided: a plan is written if it is started |
| T26 | Trying the native build on Windows with the official packages of Qt (the Qt installer), without MSYS2. With MinGW of the Qt installer: zlib built from its source (the packages of Qt do not have it), and the DLLs of Qt, MinGW and zlib in `PATH` or beside `rcssmonitor.exe` (`windeployqt`), which T25 also needs. With MSVC, besides: the symbols of the DLL of librcssrcg exported (e.g. `WINDOWS_EXPORT_ALL_SYMBOLS`; its headers have no global variables), the options of the warnings for MSVC in place of `-W -Wall`, `/utf-8` (70 files have characters other than ASCII), and the errors found only by building it | out of scope of the plan of Windows and WSL2 (D16, §8) | Small (MinGW), large (MSVC) | Not started. Hidehisa tries it soon, apart from the plan |

## 2. Porting to the web version (rcssmonitor-web)

The web version is Hidehisa's own project for now. The porting of the features of the desktop version to it (U21 of the [overall plan](../plan/2026-11-22-00_v20-features.md)) is tracked in §4 of [`docs/todo.md` of rcssmonitor-web](https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/todo.md), which has had the same numbers W1 to W29 since 2026-12-02, and keeps their states up to date. The W numbers are not used again here (U22 of the overall plan, 2026-12-15).

Until 2026-12-15, this section listed the items themselves: see [this file at 8643e3b](https://github.com/rcsoccersim/rcssmonitor/blob/8643e3bc233daf8b26a087078ea656dad9871988/docs/dev/todo.md#2-porting-to-the-web-version-rcssmonitor-web).
