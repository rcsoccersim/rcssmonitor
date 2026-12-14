# Tutorial: rcssmonitor on Windows with WSL2

This tutorial shows, step by step, how to build rcssmonitor and run it on Windows.
It is written for those who have not used WSL or Ubuntu before.

On Windows, rcssmonitor is built and run in Ubuntu on WSL2 (Windows Subsystem for Linux 2), as rcssserver is.
You build it in Ubuntu in the same way as on a computer with Ubuntu.
Its window opens on your Windows desktop, like the window of any other application.

These steps were checked on Windows 11 26H2 (build 26300), WSL 3.0.5 and Ubuntu 26.04.1 LTS in December 2026.
They are for rcssmonitor 20.0.0 or later, on Ubuntu 24.04 or 26.04.
The names of the menus and the buttons are those of Windows in English.

1. [Before you start](#1-before-you-start)
2. [Installing the packages](#2-installing-the-packages)
3. [Building and installing rcssmonitor](#3-building-and-installing-rcssmonitor)
4. [Running rcssmonitor](#4-running-rcssmonitor)
5. [The mirrored mode of WSL](#5-the-mirrored-mode-of-wsl)
6. [Updating and uninstalling](#6-updating-and-uninstalling)
7. [Troubleshooting](#7-troubleshooting)

## 1. Before you start

First, follow sections 1 to 4 of [the tutorial of rcssserver](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md):

1. [Checking your Windows](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#1-checking-your-windows): the version of Windows, the virtualization of the CPU, and the driver of the GPU.
2. [Installing WSL and Ubuntu](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#2-installing-wsl-and-ubuntu).
3. [Using the terminal of Ubuntu](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#3-using-the-terminal-of-ubuntu): opening it, typing commands, `sudo`, and where to keep your files.
4. [Building and installing rcssserver](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#4-building-and-installing-rcssserver).

rcssserver is needed to watch the games as they are played.
To play game logs back only, sections 1 to 3 are enough: then also install git, which downloads the source code, by `sudo apt install git`.

Type the commands below in the terminal of Ubuntu.

## 2. Installing the packages

1. See the release of your Ubuntu:

   ```
   lsb_release -rs
   ```

   It shows e.g. `24.04`.
   If it shows an older release, install Ubuntu 24.04 or later, as section 2 of the tutorial of rcssserver tells (`wsl --install -d Ubuntu-24.04`).

2. Install the tools and the libraries that rcssmonitor needs:

   ```
   sudo apt install build-essential cmake zlib1g-dev libdeflate-dev
   ```

3. Install Qt 6, the library that makes the window of rcssmonitor.
   Its packages differ between the releases of Ubuntu: type the command for yours.

   On Ubuntu 26.04:

   ```
   sudo apt install qt6-base-dev libqt6opengl6-dev qt6-websockets-dev qt6-multimedia-dev
   ```

   On Ubuntu 24.04:

   ```
   sudo apt install qt6-base-dev qt6-websockets-dev qt6-multimedia-dev
   ```

When apt asks "Do you want to continue? [Y/n]", press Enter, which means yes.

## 3. Building and installing rcssmonitor

1. Download the source code of rcssmonitor into your home directory.
   This makes the directory `rcssmonitor` there:

   ```
   cd
   git clone https://github.com/rcsoccersim/rcssmonitor.git
   cd rcssmonitor
   ```

   Keep it in your home directory of Ubuntu, not in a folder of Windows under `/mnt/c/`, where building is much slower.

2. Build and install rcssmonitor.
   This takes some minutes:

   ```
   ./cmake-helper.sh install
   ```

   `cmake-helper.sh` prints each command of CMake that it runs.
   This installs `rcssmonitor` into `~/.local/bin`, the directory `.local/bin` in your home directory.
   It needs no `sudo`.

3. Type `which rcssmonitor`: it shows e.g. `/home/taro/.local/bin/rcssmonitor`.
   If it shows nothing, close the terminal, open Ubuntu again, and type it again.

[docs/build.md](build.md) has the details, e.g. the options of CMake and the tests.

## 4. Running rcssmonitor

**Watching a game.**
Type:

```
cd
rcsoccersim
```

`rcsoccersim`, installed with rcssserver, starts the server, and then rcssmonitor.
The window of rcssmonitor opens on your Windows desktop, connects to the server, and shows the field.
If it shows no game, and the connection ends after 5 seconds, the network of WSL may be in the mirrored mode: see [section 5](#5-the-mirrored-mode-of-wsl).
[Section 6 of the tutorial of rcssserver](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#6-running-the-server-and-the-monitor) tells how to try a player by hand.
To stop the server and the monitor, close the window of rcssmonitor, or press Ctrl and C together in the terminal.

To start them separately, type `rcssserver` in one terminal, and `rcssmonitor` in another.
rcssmonitor connects to the server on the same computer when it starts.

**Playing a game log back.**
The server writes the game log of each game (a file `.rcg`) in the directory where it started, in the steps above your home directory.
Give the file to rcssmonitor:

```
rcssmonitor <file>.rcg
```

Type the first letters of the name of the file, and press Tab: the terminal completes the name.

- A game log in a folder of Windows, e.g. one downloaded by a browser, is seen in Ubuntu under `/mnt/c/`, e.g. `rcssmonitor /mnt/c/Users/<your user name of Windows>/Downloads/<file>.rcg.gz`.
- `explorer.exe .` (with the dot) opens the current directory of Ubuntu in the File Explorer of Windows.
- In the window, `File` -> `Open Game Log` opens a game log, and `File` -> `Open Game Log from URL...` and `File` -> `Browse Game Logs...` open game logs on the Internet.

[README.md](../README.md#play_or_pause_button-using-the-monitor) tells more: the 3D view (`D`), the images and the videos, the referee's whistle and others.

## 5. The mirrored mode of WSL

The network of WSL has two modes: NAT, the default, and the mirrored mode, set by `networkingMode=mirrored` in the file `.wslconfig` of Windows.
A change of `.wslconfig` takes effect only after you type `wsl --shutdown` in PowerShell and open Ubuntu again: until then, WSL stays in the mode it started in.
To see the mode now, type `wslinfo --networking-mode` in Ubuntu: it shows `nat` or `mirrored`.
[Section 7 of the tutorial of rcssserver](https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md#7-connecting-from-programs-on-windows) uses the mirrored mode to connect programs on Windows to the server by UDP.

In the mirrored mode, rcssmonitor in Ubuntu does not receive the messages of the server by UDP, which it uses by default.
`rcsoccersim` shows no game, and the connection ends after 5 seconds.
In that mode, WSL loses the messages of UDP to `127.0.0.1` that are longer than 1472 bytes, and most messages of the server are longer.

Connect rcssmonitor in one of these ways:

- **By TCP.**
  Start the server with its port of TCP in one terminal:

  ```
  rcssserver server::tcp_port=6000
  ```

  and rcssmonitor in another:

  ```
  rcssmonitor --connect --server-transport tcp --server-port 6000
  ```

- **By UDP to the address of Ubuntu in your network.**
  `hostname -I` shows the addresses of Ubuntu.
  Start the server by `rcssserver`, and give the first address to rcssmonitor, e.g.:

  ```
  rcssmonitor --connect --server-host 192.168.1.10
  ```

  It may take about 10 seconds before the game is shown.

- **In the default mode.**
  Remove the line `networkingMode=mirrored` from `.wslconfig`, and type `wsl --shutdown` in PowerShell.
  Then open Ubuntu again.
  `wslinfo --networking-mode` then shows `nat`.

## 6. Updating and uninstalling

To update rcssmonitor to the latest source code:

```
cd ~/rcssmonitor
git pull
./cmake-helper.sh install
```

To uninstall it:

```
cd ~/rcssmonitor
./cmake-helper.sh uninstall
```

This removes the files that were installed.
The source code stays in `~/rcssmonitor`.

## 7. Troubleshooting

- **The window of rcssmonitor does not open.** In PowerShell, update WSL by `wsl --update`, and stop it by `wsl --shutdown`. Update the driver of your GPU. Then open Ubuntu again. The windows of Linux programs need Windows 11, or Windows 10 build 19044 or later ([Run Linux GUI apps on WSL](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps)).
- **`rcssmonitor: command not found`.** Close the terminal and open Ubuntu again after installing ([section 3](#3-building-and-installing-rcssmonitor)), or start the monitor by its path: `~/.local/bin/rcssmonitor`.
- **CMake stops with an error that it cannot find Qt.** Install the packages of Qt 6 for your release of Ubuntu ([section 2](#2-installing-the-packages)). Then type `./cmake-helper.sh clean` and `./cmake-helper.sh install` in `~/rcssmonitor`.
- **Building is very slow.** The source code may be in a folder of Windows (`/mnt/c/...`). Download it into your home directory of Ubuntu ([section 3](#3-building-and-installing-rcssmonitor)).
- **`rcsoccersim` shows no game, and the connection ends after 5 seconds.** The network of WSL may be in the mirrored mode, also after the line is removed from `.wslconfig` if `wsl --shutdown` has not been typed: see [section 5](#5-the-mirrored-mode-of-wsl).
- **The text of rcssmonitor is too small.** On a display of high resolution, give a scale factor to Qt, e.g. `QT_SCALE_FACTOR=2 rcsoccersim` or `QT_SCALE_FACTOR=2 rcssmonitor`. The right value depends on your display: try e.g. 1.5 or 2.
- **rcssmonitor is slow, e.g. in the 3D view or in full screen.** It may be drawn by the CPU, not by the GPU. Install `mesa-utils` by `sudo apt install mesa-utils`, and type `glxinfo -B | grep -i renderer`: it shows `llvmpipe` in that case. Then start the monitor with `GALLIUM_DRIVER=d3d12`, e.g. `GALLIUM_DRIVER=d3d12 rcsoccersim`, which lets it draw by the GPU through Direct3D 12; `GALLIUM_DRIVER=d3d12 glxinfo -B | grep -i renderer` shows e.g. `D3D12 (AMD Radeon TM Graphics)`.
- **No 3D view.** It needs the packages of Qt 6 of [section 2](#2-installing-the-packages) when rcssmonitor is built, and OpenGL 3.3 when it runs. Without them, rcssmonitor runs with the 2D view only.

To set `QT_SCALE_FACTOR` or `GALLIUM_DRIVER` in every terminal, add it to `~/.bashrc`, e.g. `echo 'export GALLIUM_DRIVER=d3d12' >> ~/.bashrc`, and open Ubuntu again.
