# Windows でのネイティブのビルド (未サポート)

| 項目 | 内容 |
|---|---|
| 対象 | Windows でのネイティブのビルドを試す人や、それに対応しようとする、rcssmonitor の開発者とメンテナ |
| 作成日 | 2026-12-14 |
| 最終更新日 | 2026-12-14 |
| 英語版 | [windows-native.md](windows-native.md) (内容は同じ) |
| 配布 | この文書は配布物 (tarball) に含めない (`.gitattributes` の `docs/dev`) |

rcssmonitor が対応するのは Ubuntu。Windows では、`docs/windows.md` (下の計画の Phase 6 で書く) のとおり、WSL2 の Ubuntu でビルドして動かす。Windows でのネイティブのビルドには対応しない: CI ではビルドせず、いくつかのテストは Linux を前提にしている。この文書は、試行 (計画 [2026-12-12-00_windows-wsl2_ja.md](../plan/2026-12-12-00_windows-wsl2_ja.md) の Phase 5、https://github.com/rcsoccersim/rcssmonitor/issues/97 ) でどうビルドして動かしたかを、後で試す人や対応しようとする人のために記録する。

## 1. 試行

- 2026-12-14、Windows 11 26H2 (OS ビルド 26300.10253)、MSYS2 UCRT64: GCC 16.2.0、CMake 4.5.1、Qt 6.12.1。
- 最初はビルドできなかった: `M_PI` が宣言されていない (§4)。試行では `-DCMAKE_CXX_FLAGS=-D_USE_MATH_DEFINES` でビルドした。その後、このフラグなしでビルドできるように、ソースを C++20 の `std::numbers` に変えた (計画の D15)。
- 動く: 2D と 3D の表示、ゲームログの再生、File > Open、審判のホイッスル。試行では `PATH` に `build/rcss/rcg` を足して動かした。その後、librcssrcg の DLL を `rcssmonitor.exe` の隣に置くようにした (§2)。
- WSL の rcssserver に TCP でつながる (§3)。
- `ctest`: 71 件が通過、7 件がスキップ、5 件が失敗 (§4)。

## 2. ビルドと実行

1. https://www.msys2.org/ から MSYS2 を入れ、スタートメニューから「MSYS2 UCRT64」を開き、`pacman -Syu` で更新する (ウィンドウが閉じたら、もう一度実行する)。
2. パッケージを入れる:

   ```
   pacman -S --needed git mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-websockets \
     mingw-w64-ucrt-x86_64-qt6-multimedia mingw-w64-ucrt-x86_64-zlib mingw-w64-ucrt-x86_64-libdeflate
   ```

3. MSYS2 UCRT64 のシェルでビルドする:

   ```
   git clone https://github.com/rcsoccersim/rcssmonitor.git
   cd rcssmonitor
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. `./build/rcssmonitor.exe` を、たとえばゲームログを指定して動かす。Windows には RPATH がないので、librcssrcg の DLL は `rcssmonitor.exe` の隣に置く (`rcss/rcg/CMakeLists.txt`)。Qt と MinGW の DLL は、`PATH` にある MSYS2 UCRT64 のディレクトリから見つかるので、MSYS2 UCRT64 のシェルから起動する。

## 3. WSL の rcssserver への接続

rcssserver は WSL2 の Ubuntu で動かす (Windows でネイティブにはビルドできない)。

- TCP で: Ubuntu で `rcssserver server::tcp_port=6000`、Windows で `./build/rcssmonitor.exe --connect --server-host localhost --server-transport tcp --server-port 6000`。
- Windows では `localhost` は `::1`。rcssserver は TCP を IPv6 のデュアルスタックのソケット (`*:6000`) で待ち受け、WSL 2.6.3 の既定の NAT モードでは、Windows から `::1` と WSL のアドレス (Ubuntu の `hostname -I`) でつながり、`127.0.0.1` ではつながらなかった。WSL 3.0.5 では `127.0.0.1` でもつながった (rcssserver の SRV-05 で確かめた)。
- NAT モードでは、Windows のプログラムから WSL の rcssserver に UDP は届かない (SRV-05)。

## 4. 分かっている問題

- `math.h` の `M_PI` などの定数ではなく、C++20 の `std::numbers` を使う: GNU 拡張なし (`-std=c++20`) では、MinGW の `math.h` は `_USE_MATH_DEFINES` があるときだけそれらを定義する。Linux の g++ は C++ で常に `_GNU_SOURCE` を定義するので、Linux の CI では見つからない。
- テストは `build/test/` にあるので、`build/` (librcssrcg の DLL) を `PATH` に足して、`ctest --test-dir build --output-on-failure` で動かす。
- 7 件は予想どおりスキップされる: `export_batch`、`export_dialog`、`ffmpeg_sink` はシェルスクリプトの偽の ffmpeg のケースを飛ばす。`check_desktop_entry` (Linux のデスクトップエントリ) は desktop-file-utils がないと飛ばされる。`scene_3d`、`view_3d_renderer`、`offscreen_view_3d` はオフスクリーンのプラットフォームに OpenGL がないので飛ばされる。
- 5 件は Linux を前提にしているので失敗する: テストは `HOME` と `XDG_*` を変えてユーザの設定から切り離すが、Windows の Qt はそれらを使わない (キャッシュとデータは `AppData/Local` の下)。Windows の設定ファイルは `~/.rcssmonitor.conf` ではなく、カレントディレクトリの `rcssmonitor.ini` (`src/options.cpp` の `Q_OS_WIN`):
  - `config_dialog` (`trashFigurePacks`) と `figure_pack`: ユーザのフィギュアパックのフォルダ。
  - `log_cache`: キャッシュのフォルダと、ドライブのないパス (`/cache/logs`)。
  - `ui_color_scheme` と `whistle` (`commandLine`): `HOME` の設定ファイル。
- `rcssmonitor.exe` にはアイコンがない: `src/rcssmonitor.rc` はビルドに入っていない。

## 5. 対応するには

要るものは [todo_ja.md](todo_ja.md) にある: T24 (Windows の CI ジョブ、上のテスト、アイコン) と T25 (Windows 向けのバイナリのリリース)。
