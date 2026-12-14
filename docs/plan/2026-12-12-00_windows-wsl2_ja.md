# Windows と WSL2、C++20 と std::endian によるバイトオーダー、ビルドの使われていない検査 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-12-12 |
| 最終更新日 | 2026-12-15 |
| 対象 | rcssmonitor develop (7fbe140) |
| ブランチ | `feature/windows-wsl2` (develop の 7fbe140 から。秋山が GitHub で作る) |
| 計画 ID | MON-03 |
| 計画 Issue | https://github.com/rcsoccersim/rcssmonitor/issues/92 |
| 英語版 | [2026-12-12-00_windows-wsl2.md](2026-12-12-00_windows-wsl2.md) (内容は同じ) |
| 関連 | この計画で解決する Issue: https://github.com/rcsoccersim/rcssmonitor/issues/91 (rcssserver の SRV-05 の追従)。rcssserver の計画: WSL2 のチュートリアルと追従 Issue を作った SRV-05 https://github.com/rcsoccersim/rcssserver/blob/develop/docs/plan/2026-12-12-00_windows-wsl2.md (§4.4、S12、S13)、バイトオーダーを `std::endian` に移した SRV-04 https://github.com/rcsoccersim/rcssserver/blob/develop/docs/plan/2026-12-11-00_cxx20-byte-order.md (D1、D3、D8、S8〜S16)。rcssserver のチュートリアル: https://github.com/rcsoccersim/rcssserver/blob/develop/docs/windows.md 。rcssserver の追従 Issue (S20): https://github.com/rcsoccersim/rcssserver/issues/186 |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | C++20 (§4.1。D1、D5、S1〜S3) | 4.1.2 (2026-12-12) | https://github.com/rcsoccersim/rcssmonitor/issues/93 |
| 2 | std::endian によるバイトオーダー (§4.2。D1、D6、D7、S4〜S9) | 4.2.2 (2026-12-13) | https://github.com/rcsoccersim/rcssmonitor/issues/94 |
| 3 | ビルドの使われていない検査 (§4.3。D4、D8、D9、S10、S11) | 4.3.2 (2026-12-13) | https://github.com/rcsoccersim/rcssmonitor/issues/95 |
| 4 | WSL のミラーモードでの UDP (§4.4。D1、D10、S12〜S14) | 4.4.2 (2026-12-14) | https://github.com/rcsoccersim/rcssmonitor/issues/96 |
| 5 | Windows でのネイティブのビルドの試行 (§4.5。D2、D11〜D15、S15) | 4.5.2 (2026-12-14) | https://github.com/rcsoccersim/rcssmonitor/issues/97 |
| 6 | WSL2 での rcssmonitor のチュートリアル (§4.6。D3、D17、S17〜S19、S21) | 4.6.2 (2026-12-14) | https://github.com/rcsoccersim/rcssmonitor/issues/98 |

## 1. 目的と方針

- https://github.com/rcsoccersim/rcssmonitor/issues/91 の 6 つの項目 (§2.1) を解決する: Windows 向けのコードについての決定、`src/disp_holder.cpp` の条件、rcssserver のチュートリアルへのリンク、WSL 向けの注意を含む WSL2 での初心者向けの手順、WSL のミラーモードでの UDP の受信。
- ntohs、htons、ntohl、htonl は、プラットフォームごとのネットワークのヘッダ (`<arpa/inet.h>`、`<windows.h>`) を要する。rcssserver (SRV-04) と同じく、これらを `std::endian` に基づくこのリポジトリの関数に置き換える。コンパイラに C++20 を求めることになる。
- rcssserver (SRV-04 の Phase 4) と同じく、ビルド (CMake と autotools) の検査のうち、結果をどのソースも使わないものを消す。
- Windows では、rcssserver と同じく、WSL2 の上の Ubuntu で rcssmonitor をビルドして動かす。そのチュートリアルを書く。秋山は Windows でのネイティブのビルドも試す。Windows 向けのコードは消さない (D2)。
- rcssmonitor がゲームログとサーバから読む値は変わらない。ただし、途中で見つけた選手の角度の不具合は直す (S7)。

## 2. 現状

断りがなければ develop 7fbe140 での状態。

### 2.1 Issue

https://github.com/rcsoccersim/rcssmonitor/issues/91 は rcssserver の SRV-05 が作った (SRV-05 の D6)。6 つの項目があり、そのうち 4 つはコメントで足された:

1. rcssmonitor もネイティブの Windows でのビルドをやめて WSL2 を使うか、Windows 向けのコードを残すかを決める。
2. `src/disp_holder.cpp` の条件 (`HAVE_WINDOS_H`、`HAVE_NETINET_IN_H`) を直すか消す。
3. Windows で WSL2 を使うなら、rcssmonitor の文書から rcssserver の `docs/windows.md` にリンクする。
4. Windows (WSL2) での初心者向けの手順を、https://github.com/rcsoccersim/rcssmonitor/issues/91#issuecomment-7645201296 の草稿に基づいて用意し、WSL と Ubuntu の導入と端末の使い方については rcssserver の `docs/windows.md` にリンクする。
5. WSL のミラーモードで rcssmonitor がサーバのメッセージを UDP で受け取らない原因を調べて直す。
6. 項目 4 の手順に WSL 向けの注意を書く: 小さい文字には `QT_SCALE_FACTOR`、遅い描画には `GALLIUM_DRIVER=d3d12` (描画器は `glxinfo -B` で見る)。

秋山の Windows 11 での確認 (https://github.com/rcsoccersim/rcssmonitor/issues/91#issuecomment-7649669083): Windows 11 26H2 (OS ビルド 26300.9974)、WSL 3.0.5.0、WSLg 1.0.79、Ubuntu 26.04.1 LTS、CPU 内蔵の GPU (AMD Radeon)。develop の README はそのまま通った。高解像度のディスプレイでは文字が小さく、`QT_SCALE_FACTOR=2` で読みやすくなった。描画は CPU (`llvmpipe`) で行われ、`GALLIUM_DRIVER=d3d12` で GPU で描けた。ミラーモード (`networkingMode=mirrored`) では、サーバはモニタの接続を表示したが、rcssmonitor は何も表示せず、5 秒後に接続が切れた。TCP では rcssmonitor は接続でき、rcssserver の `rcssclient` は UDP で返事を受け取った。

rcssserver の `docs/windows.md` は rcssserver の develop にある (https://github.com/rcsoccersim/rcssserver/pull/185)。その 5 節は rcssmonitor の README にリンクし、7 節はミラーモードでは rcssmonitor を TCP で接続するよう書き、9 節は WSL での rcssmonitor の注意を書いている。https://github.com/rcsoccersim/rcssmonitor/issues/91 をブロックしていた https://github.com/rcsoccersim/rcssserver/issues/184 は閉じている。

### 2.2 Windows 向けのコード

- `src/rcssmonitor.rc` (1 行: Windows の実行ファイルのアイコン `../icons/rcss.ico`) と `icons/rcss.ico`。どのビルドも使わない。`icons/rcss.ico` は `Makefile.am` の `EXTRA_DIST` にあり、`docs/icons.md` と `docs/icons_ja.md` が作り方を書いている。古いアイコン `icons/legacy/rcss.ico` は記録として残している (`export-ignore`)。
- `HAVE_WINDOWS_H`: `CMakeLists.txt` は Windows でだけ `windows.h` を検査し (`if(WIN32)`、45〜47 行)、7 つのソースがその下で `<windows.h>` を読み込む。目的は ntohs などだけ (§2.3)。この検査は `check_include_file()` を呼ぶが、そのモジュール `CheckIncludeFile` は読み込まれていない (読み込むのは `CheckIncludeFileCXX` だけ)。そのため、Windows では CMake の構成がここで止まると見られる (読んで見つけた。実行はしていない)。
- `Q_OS_WIN`: Windows では設定ファイルはカレントディレクトリの `rcssmonitor.ini`、それ以外では `~/.rcssmonitor.conf` (`src/options.cpp`、69〜73 行)。`test/test_export_batch.cpp`、`test/test_export_dialog.cpp` (4 か所)、`test/test_ffmpeg_sink.cpp` は、シェルスクリプトで書いた偽の ffmpeg を動かすケースを飛ばす。
- §2.3 のヘッダがなくなれば、rcssmonitor のソース (`src`、`rcss`、`test`。Windows を自前で扱うサードパーティの simdjson と ufbx は除く) は POSIX のヘッダも Windows のヘッダも読み込まない。rcssmonitor が Windows でネイティブにビルドできるかは確かめていない。CI に Windows のジョブはない。

### 2.3 バイトオーダー

- 7 つのファイルに 77 の呼び出し: `rcss/rcg/util.cpp` (58)、`rcss/rcg/handler.cpp` (6)、`rcss/rcg/parser_v2.cpp` (4)、`rcss/rcg/parser_v3.cpp` (4)、`rcss/rcg/types.cpp` (2)、`src/rcg_handler.cpp` (2)、`src/disp_holder.cpp` (1)。関数ごとでは ntohs 41、htons 30、ntohl 4、htonl 2。ほかに 3 行のコメントにある (`rcss/rcg/parser_v3.cpp:120`、`rcss/rcg/util.cpp:197` と `209`)。
- バイナリ形式 (ゲームログ v1〜v3、モニタプロトコル v1 と v2) を読むほか、新しい構造体から古い構造体を書く (`rcss/rcg/util.cpp` の `convert()`)。
- ヘッダ: 7 つのファイルで、`HAVE_ARPA_INET_H` の下で `<arpa/inet.h>` (`CMakeLists.txt` の `check_include_file_cxx`。`configure.ac` の `AC_CHECK_HEADERS` はなければ `configure` を止める) を、`HAVE_WINDOWS_H` の下で `<windows.h>` を読み込む。
- `src/disp_holder.cpp`: `my_ntohs()` は、`HAVE_NETINET_IN_H` か `HAVE_WINDOS_H` (綴りの誤り) が定義されていれば ntohs を、そうでなければ `<QtEndian>` の `qFromBigEndian()` を使う。どのビルドもどちらのマクロも定義しない。`my_ntohs()` を呼ぶところはない: 条件に効果がないうえ、関数そのものが使われていない。
- 構造体のフィールドは `Int16` と `Int32` (`std::int16_t` と `std::int32_t`。`rcss/rcg/types.h`)。ntohs は `std::uint16_t` を返し、結果が符号なしであることに頼る呼び出し元がある:
  - `state_ = static_cast< Int32 >( ntohs( from.enable ) )`: フラグ `FREE_KICK_FAULT` (0x8000) は 0x00008000 のまま。
  - コマンドの回数は `UInt16` のフィールドに入り、0xFFFF は「設定されていない」を表す。
  - `time_ = static_cast< UInt32 >( ntohs( from.time ) )`: 32767 を超える時刻も正のまま。`UInt32` は `std::int32_t` で (`rcss/rcg/types.h:183`)、符号なしではない。
  - ほかの呼び出し元は結果を `Int16` にキャストする (`nstohi()`、`nstohd()` など)。
- 読んで見つけた不具合: `convert( const pos_t &, PlayerT & )` (`rcss/rcg/util.cpp:329`) は `to.body_ = static_cast< float >( ntohs( from.angle ) )` とするので、度で表した負の角度は 65536 足した値になる。たとえば −90 は 65446 になり、360 を法として 286、つまり −74 で、16 度ずれる。これは `showinfo_t`、つまりゲームログ v1 と v2、モニタプロトコル v1 で使われる。ゲームログ v3 とモニタプロトコル v2 は、角度をラジアンで `Int32` に持ち (`player_t`。`nltohf()` で読む)、影響しない。画面では確かめていない。
- librcssrcg がインストールするヘッダ (`rcss/rcg/*.h`。`rcss/rcg/CMakeLists.txt` の `install(FILES)` と `rcss/rcg/Makefile.am` の `librcssrcginclude_HEADERS`) は、ネットワークのヘッダを読み込まない。
- バイナリ形式を読むテストはない: `test/data` には v5 と JSON のゲームログしかない。

### 2.4 C++20

- `CMakeLists.txt` は `CMAKE_CXX_STANDARD 17` と `CMAKE_CXX_STANDARD_REQUIRED ON` を設定する。`configure.ac` は `m4/ax_cxx_compile_stdcxx_17.m4` の `AX_CXX_COMPILE_STDCXX_17(noext)` を使う。`m4/ax_cxx_compile_stdcxx.m4` は rcssserver と同じ serial 18 で、`m4/ax_cxx_compile_stdcxx_14.m4` は使われていない。`README.md` は「C++17 で書かれている」とし、`docs/build.md` は C++17 を求める。
- 対応する環境と CI: Ubuntu 24.04 (GCC 13.3。コンテナのジョブ `cmake-qt6-oldest`。対応する最も古い Qt 6 である Qt 6.4) と Ubuntu 26.04 (Qt5 と Qt6 の `cmake`、`cmake-distcheck`、`autotools-qt5` のジョブ)。手元の環境は Ubuntu 24.04 (GCC 13.3)。
- `std::endian` と `std::bit_cast` は GCC 13 の C++20 にある。`std::byteswap` は C++23。
- 2026-12-12 の試行: Qt6 と Qt5 の CMake のビルド (Release) を scratchpad に構成し、AUTOMOC のファイルを生成して、`compile_commands.json` の C++ のソース 367 個 (テストも含む) を、ビルドのフラグと `-fsyntax-only` でコンパイルした。ファイルは書いていない:
  - Qt6: `-std=gnu++17` でも `-std=gnu++20` でも、エラーも警告もない。
  - Qt5: `-std=gnu++17` では何も出ない。`-std=gnu++20` ではエラーはなく、警告 `-Wdeprecated-enum-enum-conversion` が 19 件出る。すべて修飾キーとキーを `|` で組み合わせたもの (Qt 5 の 2 つの列挙型。たとえば `Qt::CTRL | Qt::Key_O`) で、`src/main_window.cpp` に 18 件、`test/test_view_switch.cpp` に 1 件。修飾キー 2 つとキー (`Qt::CTRL | Qt::SHIFT | Qt::Key_O`) では出ない。
  - 確かめていないもの: Ubuntu 26.04 の GCC (CI)、autotools のビルド (Qt5。`src/main_window.cpp` もコンパイルする)、Clang。

### 2.5 ビルドの検査

- ソース (`src`、`rcss`、`test`。サードパーティのコードは除く) が使うビルドのマクロ: `HAVE_CONFIG_H`、`PACKAGE_NAME`、`VERSION`、`HAVE_LIBZ`、`HAVE_LIBDEFLATE`、`HAVE_3D_VIEW`、`HAVE_QT_WEBSOCKETS`、`HAVE_QT_MULTIMEDIA`、および §2.3 を変えるまでは `HAVE_ARPA_INET_H` と `HAVE_WINDOWS_H`。`HAVE_NETINET_IN_H`、`HAVE_WINDOS_H`、`HAVE_BOOST_PROGRAM_OPTIONS` は使われているが、どのビルドも定義しない。
- `configure.ac` の検査のうち、マクロをどのソースも使わないもの: `AC_HEADER_STDBOOL`、`AC_C_INLINE`、`AC_C_CONST`、`AC_TYPE_INT16_T`、`AC_TYPE_INT32_T`、`AC_TYPE_SIZE_T`、`AC_HEADER_TIME`、`AC_TYPE_UINT16_T`、`AC_TYPE_UINT32_T`、`AC_FUNC_ERROR_AT_LINE`、`AC_CHECK_FUNCS([memset rint strtol pow sqrt])`、および §2.3 を変えた後の `AC_CHECK_HEADERS([arpa/inet.h])`。このうちいくつかは、検査に落ちたシステムで代わりの定義 (`inline`、`const`、型) を置き、C++ では助けになるより壊す (SRV-04 の §2.4 と同じ)。
- `configure.ac` は、ライブラリとプログラムも検査する: `AC_CHECK_LIB([m], [cos])` (`-lm` を足す)、`AX_CHECK_ZLIB` (`HAVE_LIBZ`)、libdeflate、`AX_HAVE_QT`、`AX_CXX_COMPILE_STDCXX_17`、Qt WebSockets と Qt Multimedia、libtool、コンパイラ。
- コメントにした検査: `configure.ac` の `LT_PREREQ`、古い `AM_INIT_AUTOMAKE`、`AC_CHECK_LIB([z], [deflate])`、Boost のフラグとともに `AX_BOOST_BASE`、`AX_BOOST_SYSTEM`、`AX_BOOST_PROGRAM_OPTIONS`。`CMakeLists.txt` の `find_package(Boost ...)`。
- Git にある m4 のファイル: `ax_boost_base.m4`、`ax_boost_program_options.m4`、`ax_boost_system.m4` (そのマクロはコメントにされている)、`qt.m4` (`AX_QT`。使われていない: `configure.ac` は `ax_have_qt.m4` の `AX_HAVE_QT` を使う)、`ax_cxx_compile_stdcxx_14.m4` (使われていない)、`ax_cxx_compile_stdcxx_17.m4`、`ax_cxx_compile_stdcxx.m4`、`ax_check_zlib.m4`、`ax_have_qt.m4`。
- `CMakeLists.txt`: `include(CheckIncludeFileCXX)` と、`windows.h` (§2.2) と `arpa/inet.h` の検査。`cmake-config.h.in` には、使われるマクロのほかに `HAVE_WINDOWS_H` と `HAVE_ARPA_INET_H` がある。
- `src/options.cpp` は `USE_Q_COMMAND_LINE_PARSER` を常に定義するので、Boost.ProgramOptions によるコマンドラインの解析 (`#elif defined(HAVE_BOOST_PROGRAM_OPTIONS)`、2112〜2350 行と、その include) はコンパイルされることがない。
- `Makefile.am` のファイルは、検査の置換を使わない。

### 2.6 UDP

- `UdpMonitorTransport::open()` (`src/udp_monitor_transport.cpp`) は、ホストを `QHostInfo::fromName()` で引いて最初のアドレスを取り、ソケットを `bind( 0 )` でバインドする (コメントは「INADDR_ANY」)。つまり `QHostAddress::Any` にバインドし、IPv6 が使えれば IPv6 のデュアルスタックのソケットになる。サーバの返事の送信元のポート (このモニタ専用のポート) に、サーバのポートを更新する。
- rcssserver (develop 6539025) は、UDP のソケットを IPv4 だけで開く (`src/transport/udpacceptor.cpp` と `src/transport/udpconnection.cpp` の `ip::udp::v4()`)。`rcssclient` は IPv4 のソケットをバインドする (`src/client.cpp`)。
- rcssmonitor の既定のホストは `127.0.0.1` (`src/options.cpp`)。`localhost` に対して `QHostInfo` が最初にどちらのアドレス (`::1` か `127.0.0.1`) を返すかは確かめていない。
- Issue での秋山の推測: ミラーモードでは、デュアルスタックのソケットは受け取らないが、IPv4 のソケットは受け取る。確かめられてはいない。
- `test/test_monitor_transport.cpp` は TCP と WebSocket をテストし、UDP はテストしない。

### 2.7 文書

- `README.md` (Quick Start: Ubuntu 24.04 と 26.04 での apt のパッケージとビルド) と `docs/build.md` は、Windows にも WSL にも触れていない。利用者向けの文書は英語で書かれている (`docs/icons.md` には日本語版もある)。
- `Makefile.am` の `EXTRA_DIST` には `README.md`、`docs/build.md`、`docs/icons*.md` がある (autotools の tarball)。CMake の tarball は `git archive` で作る (`docs/plan` と `docs/dev` は `export-ignore`)。
- rcssmonitor を `git clone` すると master が取れ、master は 19.0.1。Issue の手順 (`./cmake-helper.sh install`) は 20.0.0 (develop) のもの。
- `docs/dev/release.md` は、リリースのときに `README.md` と `docs/` の文書が今の状態に合っているかを確かめるよう求める。

## 3. 決定事項

### 3.1 メンテナの決定

| # | 内容 | 日付 | いつ |
|---|---|---|---|
| D1 | https://github.com/rcsoccersim/rcssmonitor/issues/91 のすべての項目をこの計画で解決する。あわせて、rcssserver (SRV-04) と同じく、ntohs、htons、ntohl、htonl を `std::endian` に基づく関数に置き換える。C++20 が要る | 2026-12-12 | 計画の前 |
| D2 | Issue の項目 1: 秋山がこの計画の中で Windows でのネイティブのビルドを試す。難しそうなら、Windows 向けのコードは未サポートのまま残す。Windows 向けのコードは消さない | 2026-12-12 | 計画の草案を作っているとき |
| D3 | Issue の項目 4 と 6: WSL2 での初心者向けの手順は、新しい `docs/windows.md` に書く | 2026-12-12 | 計画の草案を作っているとき |
| D4 | SRV-04 の Phase 4 と同じく、ビルドの検査のうち、結果をどのソースも使わないものをすべて消す | 2026-12-12 | 計画の草案を作っているとき |
| D5 | CMake も、autotools のビルド (`noext`) と同じく、GNU 拡張なしでコンパイルする (`CMAKE_CXX_EXTENSIONS OFF`、`-std=c++20`)。以前は、CMake は既定により `-std=gnu++17`、autotools は `-std=c++17` だった | 2026-12-12 | Phase 1 の中。2 つのビルドが違う理由を秋山が尋ねた後 |
| D6 | S5 の名前を名前空間 `rcss::rcg` で使う: `net_to_host16`、`host_to_net16`、`net_to_host32`、`host_to_net32` と、入れ替えの `byteswap16`、`byteswap32`。ヘッダは S4 の `rcss/rcg/byteorder.h` ではなく `rcss/rcg/detail/byteorder.h` とする: インストールしないヘッダを、インストールするヘッダとディレクトリで見分けられるよう、サブディレクトリに置く。同じくインストールしない `rcss/rcg/line_parser.h` は後でそこに移す (§8、`docs/dev/todo.md` の T21) | 2026-12-13 | Phase 2 の初め |
| D7 | コメントにある ntohs、htons、htonl (§2.3) は、その行ごと消す: デバッグ出力と、`nstonl()` と `nltons()` の以前の実装 | 2026-12-13 | Phase 2 の初め |
| D8 | Phase 3 では、コメントにした検査 (§2.5: `configure.ac` の `LT_PREREQ`、古い `AM_INIT_AUTOMAKE`、`AC_CHECK_LIB([z], [deflate])`、Boost の節。`CMakeLists.txt` の Boost の節) と、そのコメントの中でだけマクロが使われていた `m4/ax_boost_base.m4`、`m4/ax_boost_program_options.m4`、`m4/ax_boost_system.m4` も消す | 2026-12-13 | Phase 3 の初め |
| D9 | Phase 3 では、`src/options.cpp` の、コンパイルされることのない Boost.ProgramOptions によるコマンドラインの解析 (§2.5) も、`USE_Q_COMMAND_LINE_PARSER` とともに消し、QCommandLineParser を条件なしで使う。QCommandLineParser を常に使えると想定してよいかを秋山が尋ねた: Qt 5.2 から Qt Core にあり、rcssmonitor は Qt 5.15 か Qt 6.4 を求める。これまでのどのビルドもすでに使っており、`src/export_batch.cpp` は条件なしで使う。Ubuntu の Qt 5 と Qt 6 にはある (`QT_FEATURE_commandlineparser`)。Boost による解析には、オプションのおよそ半分 (書き出し、Live Delay、3D 表示など) がなかった | 2026-12-13 | Phase 3 の初め |
| D10 | Phase 4 では、WSL のミラーモードで rcssmonitor が UDP で受け取れるようにはしない: S14 の確認 (4.4.2) で、そのモードでは WSL が `127.0.0.1` を `loopback0` (MTU 1500) に通し、そこで 1472 バイトを超える UDP のデータグラムが落ちることが分かった。rcssserver のメッセージの多くはそれより大きい (たとえばプロトコル v5 の `show` は 2104 バイト) ので、rcssmonitor では直せない。IPv4 のソケットの変更は残す: UDP を IPv4 だけで受ける rcssserver に合い、`localhost` で `::1` を先に返す環境でも `127.0.0.1` を使う。その NEWS の項目では WSL に触れない。`docs/windows.md` (Phase 6) で、ミラーモードでは TCP を使うか、UDP なら eth0 のアドレスにつなぐよう案内する。rcssserver の追従 Issue (S20) では、7 節の注意を消すのではなく、理由と回避策を書き足す。WSL には報告しない (T22) | 2026-12-14 | Phase 4 の中。S14 の確認の後 |
| D11 | Phase 5: Windows でのツールチェインは MSYS2 UCRT64 とする (S15) | 2026-12-14 | Phase 5 の初め |
| D12 | 試行 (4.5.2) の後: Windows でのネイティブのビルドは未サポートのままとする。ビルドと起動だけを直す: `math.h` の定数 (D15) と、librcssrcg の DLL を `rcssmonitor.exe` の隣に置くこと。Windows の CI ジョブ、Linux を前提にしたテスト、テストのための DLL、アイコン (`src/rcssmonitor.rc`) は `docs/dev/todo.md` に記録する (T24)。Windows 向けのコードはそのまま残す (D2) | 2026-12-14 | Phase 5 の中。試行の後 |
| D13 | `docs/windows.md` (Phase 6) ではネイティブのビルドに触れない。開発者向けの文書 `docs/dev/windows-native.md` (と `windows-native_ja.md`) に、試行とその手順を記録する | 2026-12-14 | Phase 5 の中。試行の後 |
| D14 | Windows 向けのバイナリのリリースはこの計画に含めず、その計画書も今は作らない: `docs/dev/todo.md` に、先に要るもの (対応の方針の見直し、Windows の CI ジョブ、テスト) とともに記録する (T25) | 2026-12-14 | Phase 5 の中。Windows 向けのバイナリのリリースの手順をこの計画で作れるかを秋山が尋ねた後 |
| D15 | Phase 5 で、ソースとテストのすべての `math.h` の `M_PI` と `M_SQRT1_2` を C++20 の `std::numbers` に置き換える。試行の後の最初の修正だった、`CMakeLists.txt` が Windows で `_USE_MATH_DEFINES` を定義することの代わりとする (4.5.2) | 2026-12-14 | Phase 5 の中。`std::numbers` への置き換えをこの計画で行えるかを秋山が尋ねた後 |
| D16 | Qt の公式パッケージ (Qt のインストーラ。MSYS2 を使わない) での Windows でのネイティブのビルドはこの計画に含めない: `docs/dev/todo.md` に、コンパイラ (Qt のインストーラの MinGW、または MSVC) ごとに要るものとともに記録する (T26)。秋山が近いうちに、この計画とは別に試す | 2026-12-14 | Phase 5 の後。作業の量を秋山が尋ねた後 |
| D17 | `docs/dev/release.md` (と `release_ja.md`) の §0 に覚え書きを足す: 20.0.0 のリリースの後、rcssserver のチュートリアルの 5 節から rcssmonitor の `docs/windows.md` にリンクできることを、https://github.com/rcsoccersim/rcssserver/issues/186 に知らせる | 2026-12-14 | Phase 6 の中。Claude が提案した後 |

### 3.2 設計上の判断 (Claude)

| # | 内容 | 理由 |
|---|---|---|
| S1 | 6 つの Phase をこの順にする: C++20 (Phase 1)、バイトオーダー (Phase 2)、使われていない検査 (Phase 3)、ミラーモードでの UDP (Phase 4)、Windows でのネイティブのビルドの試行 (Phase 5)、チュートリアル (Phase 6) | SRV-04 (S1、D4) と同じく、C++20 の失敗とバイトオーダーの失敗を見分けられ、Phase 2 はコードだけを変える。Phase 3 は、Phase 2 で使われなくなる検査も消す。Windows での試行は、ネットワークのヘッダと `windows.h` の検査 (§2.2) がなくなった後に行う。チュートリアルは、Phase 4 と 5 の結果を書けるよう最後にする |
| S2 | `CMakeLists.txt`: `CMAKE_CXX_STANDARD 20`。`configure.ac`: `AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])`。`m4/ax_cxx_compile_stdcxx_17.m4` と `m4/ax_cxx_compile_stdcxx_14.m4` を消す。`m4/ax_cxx_compile_stdcxx.m4` は serial 18 のまま | rcssserver と同じ (SRV-04 の S4、S5、D7)。最小の変更 |
| S3 | Qt5 の 19 件の警告 (§2.4) は、抑えずにコードで直す: Qt 5 で 2 つの列挙型を `|` で組み合わせずにキーシーケンスを作る (たとえば修飾キーを `int` に変える、あるいはキーシーケンスを作る関数を 1 つ置く)。ショートカットは変えない | Qt5 のビルド (CI の Qt5 のジョブと autotools) で警告が出てしまう。CI は非推奨の API の使用をエラーにするので、直し方でも使わない |
| S4 | 変換は新しいヘッダ `rcss/rcg/byteorder.h` に、名前空間 `rcss::rcg` で置き、インストールしない (`rcss/rcg/Makefile.am` の `noinst_HEADERS` に入れ、`install(FILES)` には入れない)。`src/` からは `<rcss/rcg/byteorder.h>` として読み込む。Phase 2 の初めに D6 で変えた (2026-12-13): `rcss/rcg/detail/byteorder.h` | 変換はゲームログのライブラリに属する。インストールするヘッダは変わらないので、librcssrcg を使うプログラムは C++20 に移らなくてよい |
| S5 | 関数は ntohs、htons、ntohl、htonl と同じ型にする: `std::uint16_t net_to_host16( std::uint16_t )`、`std::uint16_t host_to_net16( std::uint16_t )`、`std::uint32_t net_to_host32( std::uint32_t )`、`std::uint32_t host_to_net32( std::uint32_t )`。すべて `constexpr`。rcssserver と違い、`Int16` と `Int32` を受け取って返すのではない | 結果が符号なしであることに頼る呼び出し元がある (§2.3)。型が同じなら、どの呼び出しも値を保ち、変更は名前だけになる。rcssserver は書くだけで、呼び出し元は `int` の値や列挙型を渡す (SRV-04 の S8) |
| S6 | SRV-04 の S9、S10 と同じ: `if constexpr ( std::endian::native == std::endian::big )` ならそのまま返し、そうでなければシフトによる `byteswap16()` と `byteswap32()` で入れ替える。`static_assert` でホストがビッグエンディアンかリトルエンディアンであることを求める。`static_assert` で、変換した値のバイトを `std::bit_cast` で両方向に確かめる | ミックスエンディアンのホストは、誤って変換するのではなく、対応しない。確認はどのコンパイラのどのビルドでも行われる |
| S7 | Phase 2 で `pos_t` の角度 (§2.3) を直す: 符号つきの 16 ビットの値として読む。テストで負の角度を確かめ、NEWS で修正を伝える | サーバは角度を符号つきの値で書く。修正する行は Phase 2 でどのみち変え、Phase 2 のテストも同じフィールドを読む |
| S8 | `src/disp_holder.cpp` から `my_ntohs()`、その条件、`<QtEndian>` を消す (Issue の項目 2)。`<windows.h>` の include と `HAVE_WINDOWS_H` は、バイトオーダーとともになくなる (Phase 2 と 3)。これらは D2 の Windows 向けのコードではない。D2 のコードは `src/rcssmonitor.rc`、`icons/rcss.ico`、`Q_OS_WIN` の分岐 | `my_ntohs()` を呼ぶところはない。`<windows.h>` は ntohs などのためだけに読み込まれている |
| S9 | Phase 2 は 2 つの方法で確かめる。(1) 新しいテスト `test_rcg_byteorder`: 関数そのものと、テストの中で手でビッグエンディアンに書いたバイトから `rcss/rcg/util.h` の関数と `convert()` が読む値。負の位置、状態 0x8000、32767 を超える時刻、回数 0xFFFF、32 ビットの値。古い構造体への変換の往復も確かめる。変更の前に書き、負の角度 (S7) を除いて、変更の前のコードでも通る。(2) rcssserver (develop 6539025) が書いたゲームログ v1、v2、v3 から librcssrcg が読む値を、`.tmp/` のプログラムで変更の前と後に出力して比べる。v1 と v2 の負の角度を除いて同じになる | (1) はテストする関数を使わずにバイトを書く。(2) は、SRV-04 の S12、S19 と同じく、読む呼び出しのすべてを実際の試合で動かす |
| S10 | Phase 3 では、§2.5 の検査のうち、Phase の初めに改めて探してマクロをどのファイルも使わないものを消す: `configure.ac` の `AC_CHECK_HEADERS([arpa/inet.h])` と、型、コンパイラの特性、関数の検査。`CMakeLists.txt` の `include(CheckIncludeFileCXX)` と、`windows.h` と `arpa/inet.h` の検査。`cmake-config.h.in` の `HAVE_WINDOWS_H` と `HAVE_ARPA_INET_H`。`m4/qt.m4`。ライブラリとプログラムの検査は残す | SRV-04 の S13、S14 と同じ: 結果がコードに届くのは `config.h` だけ (§2.5)。ライブラリの検査は、ビルドにライブラリやオプションを足す |
| S11 | Phase 3 は、両方のビルドの `config.h` を変更の前と後で比べて確かめる: 消した検査のマクロだけが違う。`./bootstrap` は新しい警告を出さない | SRV-04 の S16 と同じ: 消した検査が変えるのは `config.h` だけ |
| S12 | `UdpMonitorTransport::open()` は、ホストに IPv4 のアドレスがあれば最初の IPv4 のアドレスを、なければ最初のアドレスを取る。ソケットは、サーバのアドレスが IPv4 なら `QHostAddress::AnyIPv4` に、IPv6 なら `QHostAddress::AnyIPv6` にバインドする | rcssserver は UDP を IPv4 だけで受ける (§2.6)。`rcssclient` のような IPv4 のソケットは、ミラーモードで動いた (§2.1)。Ubuntu では、`127.0.0.1` への接続は前と同じ。原因は S14 の確認で確かめる。確認の結果、ソケットは原因ではなかった。変更は残す (D10、4.4.2) |
| S13 | `test/test_monitor_transport.cpp` に UDP のテストを足す。`127.0.0.1` の IPv4 の偽のサーバを使い、トランスポートがメッセージを送り、別のポート (専用のポート) からの返事を受け取り、次のメッセージをそのポートに送ること、トランスポートのソケットが IPv4 であることを確かめる。IPv4 のテストは、変更の前のコードでは失敗する | UDP のテストはない (§2.6)。サンドボックスにも CI にも WSL はない |
| S14 | 秋山が Phase 4 を、Issue の確認と同じ環境の Windows 11 と WSL2 で確かめる: ミラーモードで、Ubuntu の `rcsoccersim` が試合を表示する (UDP)。既定の NAT モードでも、前と同じく表示する。それでも受け取らなければ、さらに調べるよう計画を変える。2026-12-14 に行った: rcssmonitor はやはり受け取らず、さらに確かめて原因が分かった (4.4.2、D10) | Claude は Windows も WSL も動かせない |
| S15 | Phase 5: Claude が、Phase の初めに決めるツールチェイン (案: MSYS2 の UCRT64。GCC、CMake、Ninja、Qt 6、zlib、libdeflate をそのパッケージから入れる) で試行の手順を書く。秋山が、構成、ビルド、`ctest`、ゲームログを開いて 2D と 3D で表示、WSL の rcssserver に `127.0.0.1` の TCP で接続、を行う。見つかった小さな問題は、秋山の判断で Claude が直す。結果は版とともに記録する | MSYS2 はビルド済みの Qt 6 と zlib を持ち、コンパイラとビルドの道具が Ubuntu と同じ。MSVC では librcssrcg の DLL のシンボルを公開する必要もある。NAT モードでは、Windows から WSL のサーバに `127.0.0.1` の TCP と WebSocket で届く (SRV-05 の S12) |
| S16 | NEWS: 利用者に見える変更ごとに、先頭の節 (20.0.0) に項目を足す: C++20 (Phase 1)、角度の修正 (Phase 2)、UDP (Phase 4)、チュートリアル (Phase 6)、Phase 5 は決めたとおり。ChangeLog: コードかビルドを変える Phase ごとに、MON-01 と同じく先頭の 20.0.0 の項に項目を足す | NEWS は利用者のための変更を持つ。20.0.0 はまだリリースされていない |
| S17 | `docs/windows.md` は、WSL と Ubuntu に初めて触れる人のための英語のチュートリアルとし、Issue の草稿に基づく。前提として rcssserver のチュートリアルの 1〜4 節 (リンクし、写さない: Windows、WSL と Ubuntu、端末、rcssserver)。パッケージ (`README.md` と同じ apt のコマンド。Ubuntu のリリースごと)。ソースは `/mnt/c/` の下ではなく Ubuntu のホームディレクトリに置く。`./cmake-helper.sh install` と `which rcssmonitor`。実行 (`rcssmonitor`、`rcsoccersim`、ゲームログ、`explorer.exe .`)。更新。困ったとき (ウィンドウ、`QT_SCALE_FACTOR`、`mesa-utils` の `glxinfo -B` とともに `GALLIUM_DRIVER=d3d12`、それらを `~/.bashrc` に設定する方法、3D 表示) | SRV-05 の D9〜D11 と同じ。ほかの利用者向けの文書も英語。WSL と Ubuntu の手順は rcssserver に一度だけ書く |
| S18 | `README.md` (Quick Start) と `docs/build.md` (Requirements と Installing the dependencies) から `docs/windows.md` にリンクする。`docs/windows.md` を `EXTRA_DIST` に入れる。`docs/dev/release.md` と `release_ja.md`: apt のコマンドが `README.md`、`docs/build.md`、`docs/windows.md` で同じであることを確かめる | SRV-05 の S14、D9 と同じ。autotools の tarball には、そこにリンクする `README.md` と `docs/build.md` がある |
| S19 | 秋山は、この計画のブランチをクローンして (`git clone -b <ブランチ>`)、Windows 11 で `docs/windows.md` を確かめる | 20.0.0 がリリースされるまで、`git clone` では master (19.0.1) が取れる (§2.7) |
| S20 | rcssserver の追従 Issue を、計画の確定時に提案する: rcssmonitor 20.0.0 のリリースのとき、rcssserver の `docs/windows.md` の 5 節を rcssmonitor の `docs/windows.md` にリンクし、Phase 4 で直ったなら 7 節のミラーモードでの UDP についての注意を消す。この計画からは独立させる: Phase 4 と 6 の Issue で blocked by にし、計画 Issue のサブ Issue にはしない | `git clone` と GitHub の README は master を示す。rcssserver の `docs/dev/todo.md` に注意の項目がある (SRV-05 の S12)。変更は rcssserver で行う (§4.7)。D10 で変えた (2026-12-14): 7 節の注意は残し、理由と回避策を書き足す |
| S21 | `docs/windows.md` から、rcssserver のチュートリアルへは、その develop (`blob/develop/docs/windows.md`) に、節のアンカーつきでリンクする。rcssserver のチュートリアルにあるような、手順を確かめた環境の行は、S19 の確認の後に足す | rcssserver の master には、まだ `docs/` がない。確認の前に書く行は確定していない |

### 3.3 Phase の初めに決めること

- Phase 2: ヘッダと関数の名前 (案: S4、S5)。コメントにある ntohs、htons、htonl をどうするか (§2.3)。Phase 2 の初めに決めた (2026-12-13): D6 と D7。
- Phase 3: コメントにした検査 (§2.5) と `m4/ax_boost_*.m4` も消すか。`src/options.cpp` の、コンパイルされることのない Boost.ProgramOptions のコード (§2.5) を消すか。Phase 3 の初めに決めた (2026-12-13): D8 と D9。
- Phase 5: Windows でのツールチェイン (案: S15)。試行の後: rcssmonitor が Windows でのネイティブのビルドに対応するか、それに伴って何をするか (`src/rcssmonitor.rc` のアイコンをビルドに入れる、`Q_OS_WIN` の設定ファイル、文書、Windows の CI のジョブ)。難しそうなら、Windows 向けのコードは未サポートのまま残す (D2)。Phase 5 の初めに決めた (2026-12-14): D11。試行の後: D12〜D15。

## 4. 設計

### 4.1 Phase 1: C++20

#### 4.1.1 設計

- `CMakeLists.txt`: `CMAKE_CXX_STANDARD 20`。D1 を指すコメントをつける (S2)。
- `configure.ac`: `AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])`。`m4/ax_cxx_compile_stdcxx_17.m4` と `m4/ax_cxx_compile_stdcxx_14.m4` を消す (S2)。
- `src/main_window.cpp` と `test/test_view_switch.cpp`: 19 件の警告 (S3)。
- `README.md` (「C++20 で書かれている」) と `docs/build.md` (C++20。たとえば Ubuntu 24.04 の GCC 13)。NEWS と ChangeLog (S16)。
- CI は変えない: どのジョブも GCC 13 以降を使う。

#### 4.1.2 実装 (2026-12-12)

- `CMakeLists.txt`: `CMAKE_CXX_STANDARD 20` (S2) と `CMAKE_CXX_EXTENSIONS OFF` (D5)。D1 と D5 を指すコメントをつけた。
- `configure.ac`: `AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])`。D1 と S2 を指すコメントをつけた。`m4/ax_cxx_compile_stdcxx_17.m4` と `m4/ax_cxx_compile_stdcxx_14.m4` を消した。`m4/ax_cxx_compile_stdcxx.m4` は serial 18 のまま。
- `src/main_window.cpp`: 無名の名前空間に関数 `key_sequence( modifier, key )` を置いた。Qt 5 では `int` で、Qt 6 では `QKeyCombination` で組み合わせる (S3)。修飾キーとキーの 18 のショートカットはこれを使う。警告の出ない、修飾キー 2 つとキーのショートカットと、コメントにあるショートカットの 3 行はそのままにした。
- `test/test_view_switch.cpp`: テストは `src/main_window.cpp` の関数を使えないので、探すショートカット Ctrl+I を `QKeySequence::fromString( "Ctrl+I", QKeySequence::PortableText )` で作る。
- `README.md` (「C++20 で書かれている」) と `docs/build.md` (C++20。たとえば Ubuntu 24.04 の GCC 13)。NEWS: 「C++20 のコンパイラを求める」。ChangeLog: 20.0.0 の項に項目を足した (S16)。
- コミットの前に確かめたこと (Ubuntu 24.04、GCC 13.3):
  - Qt6 (`build`、Debug) と Qt5 (`build-qt5`、Release) の CMake のビルド: 367 個のソースすべてを `-std=c++20` (D5) でコンパイルし直し、警告はなかった。`ctest` は両方で 82 件が通った。OpenGL を使う 5 件はサンドボックスではスキップされた (CI で動く)。ショートカット Ctrl+I を探す `view_switch` は Qt5 でも Qt6 でも通った。D5 の前の `-std=gnu++20` での同じビルドも、警告がなく、82 件が通った。
  - D5 を決める前に、Qt6 と Qt5 の CMake のビルドの 367 個のソースを `-std=c++20 -fsyntax-only` でコンパイルした: エラーも警告もなかった。
  - 作業ツリーのコピーで、`./bootstrap` は HEAD と同じ警告 (`AC_HEADER_TIME` は古い) だけを出し、`./configure` (Qt5) は `-std=c++20` を加え (`HAVE_CXX20`)、`make` は警告なくビルドした。
  - 消した 2 つの m4 のファイルを参照するファイルは、ChangeLog のほかにない。

### 4.2 Phase 2: std::endian によるバイトオーダー

#### 4.2.1 設計

- `rcss/rcg/byteorder.h` (S4〜S6。名前は Phase の初めに決めたとおり): 入れ替え、4 つの関数、`static_assert`。コメントでこの計画を指す。
- §2.3 の 7 つのファイル: ntohs、htons、ntohl、htonl の代わりに、名前だけを変えて関数を使う (S5)。`<arpa/inet.h>` と `<windows.h>` の include を条件ごと消す。
- `src/disp_holder.cpp`: `my_ntohs()`、その条件、`<QtEndian>` を消す (S8)。
- `rcss/rcg/util.cpp`: `pos_t` の角度を符号つきの値として読む (S7)。
- `rcss/rcg/Makefile.am`: `make dist` の tarball に入るよう、ヘッダを `noinst_HEADERS` に入れる (S4)。
- ntohs などがあるコメント: Phase の初めに決めたとおり。
- `arpa/inet.h` と `windows.h` の検査は Phase 3 まで残す (S1)。
- `test/test_rcg_byteorder.cpp` と `test/CMakeLists.txt` (S9)。
- NEWS (角度の修正) と ChangeLog (S16)。

#### 4.2.2 実装 (2026-12-13)

- `rcss/rcg/detail/byteorder.h` (D6、S4〜S6): シフトによる `byteswap16()` と `byteswap32()`、ntohs、htons、ntohl、htonl と同じ型の `net_to_host16()`、`host_to_net16()`、`net_to_host32()`、`host_to_net32()`。`if constexpr ( std::endian::native == std::endian::big )` を使い、すべて `constexpr` で、名前空間は `rcss::rcg`。ホストのバイトオーダーの `static_assert` と、変換した値のバイトを `std::bit_cast` で両方向に確かめる 4 つの `static_assert`。コメントでこの計画と T19 を指す。`rcss/rcg/Makefile.am` の `noinst_HEADERS` に入れ、インストールしない。
- 呼び出しを名前だけで置き換えた (S5)。6 つのファイルで 76 か所: `rcss/rcg/util.cpp` (58)、`rcss/rcg/handler.cpp` (6)、`rcss/rcg/parser_v2.cpp` (4)、`rcss/rcg/parser_v3.cpp` (4)、`rcss/rcg/types.cpp` (2)、`src/rcg_handler.cpp` (2)。これらのファイルは `detail/byteorder.h` (`src/` では `rcss/rcg/detail/byteorder.h`) を読み込み、`<arpa/inet.h>` と `<windows.h>` を読み込まなくなった。一方の向きの関数を他方の向きに使っていたところは、値は同じまま、向きに合う名前にした: `convert( PlayerT, player_t )` で `player_t` を書く `ntohs()` は `host_to_net16()` に、パーサ v2 と v3 で読んだ未知のモードを表示する `htons()` は `net_to_host16()` にした。
- `src/disp_holder.cpp`: どこからも呼ばれない `my_ntohs()` を、`HAVE_NETINET_IN_H` と `HAVE_WINDOS_H` の条件、`<QtEndian>`、`<arpa/inet.h>`、`<windows.h>` とともに消した (S8、Issue の項目 2)。
- `rcss/rcg/util.cpp`: `convert( pos_t, PlayerT )` で、`pos_t` の角度を符号つきの 16 ビットの値として読む (S7)。
- コメントの 3 行を消した (D7)。
- `test/test_rcg_byteorder.cpp` (テスト `rcg_byteorder`。S9 (1)): ビッグエンディアンのバイトを手で書き (`be16()`、`be32()`)、書き出したバイトは 16 進で比べる。変更の前に書いた `scalars16` と `scalars32` (`rcss/rcg/util.h` の関数)、`posToPlayer`、`negativeAngle`、`playerToPlayer`、`playerToBytes`、`showTime`、`team`、`playerParams` (`convert()`、`TeamT`、`PlayerParamT`、`to_string()`)。変更の後に足した `functions` (新しいヘッダの関数)。
- NEWS: 角度の修正の項目。ChangeLog: 20.0.0 の項に項目を足した (S16)。
- コミットの前に確かめたこと (Ubuntu 24.04、GCC 13.3):
  - 変更の前のコードでのテスト `rcg_byteorder`: 10 件が通り、`negativeAngle` が失敗した (角度 −90 が 65446 と読まれた)。変更の後はすべて通る。
  - ヘッダの下書きを ntohs、htons、ntohl、htonl と比べた: 16 ビットのすべての値 (符号つきのフィールドとして渡す場合も) と、32 ビットの境界の値と 1,000 万個の乱数の値で同じ。結果の型も同じ。`-O2` では `rolw $8` と `bswap` になる。`-Wconversion -Wsign-conversion -Wpedantic` で警告がない。`-std=c++17` ではコンパイルできない (S4 のとおり)。
  - S9 (2) の比較: 手元でビルドした rcssserver (develop) に、rcssserver の `.tmp/s12_run.py` で試合をさせて書かせたゲームログ v1、v2、v3 (418,608、63,331、286,818 バイト) と、プロトコル v1 と v2 のモニタへのパケット (298 と 318 個) を、変更の前と後の librcssrcg で読み、`.tmp/` のプログラムですべての値を出力した。ゲームログ v3 とモニタプロトコル v2 は同じ。ゲームログ v1 と v2、モニタプロトコル v1 は、負になる選手の向きだけが違う (2,178、2,178、2,717 行。−176〜−1 度)。変更の前は 65536 足した値として読まれていた。
  - Qt6 (`build`、Debug) と Qt5 (`build-qt5`、Release) の CMake のビルド: 警告はない。`ctest` は両方で 83 件 (`rcg_byteorder` を含む) が通った。OpenGL を使う 5 件はサンドボックスではスキップされた。
  - 作業ツリーのコピーで、`./bootstrap` は前と同じ警告だけを出し、`make` は警告なくビルドした (Qt5)。`make dist` の tarball に `rcss/rcg/detail/byteorder.h` がある。
  - CMake のビルドは `rcss/rcg` の 9 つのヘッダをインストールし、`detail/` は入らない。それらは `-std=c++17` でコンパイルできる。
  - ソース (`src`、`rcss`、`test`。サードパーティのコードは除く) に、ntohs、htons、ntohl、htonl、`<arpa/inet.h>`、`<windows.h>`、`HAVE_ARPA_INET_H`、`HAVE_WINDOWS_H`、`HAVE_NETINET_IN_H`、`HAVE_WINDOS_H` はない。`arpa/inet.h` と `windows.h` の検査は Phase 3 までビルドに残る。

### 4.3 Phase 3: ビルドの使われていない検査

#### 4.3.1 設計

- Phase の初めに、§2.5 と同じようにマクロを改めて探す (S10)。
- `configure.ac`、`CMakeLists.txt`、`cmake-config.h.in`、`m4/qt.m4`: S10 のとおり。空になる節の見出しも消す。
- コメントにした検査、`m4/ax_boost_*.m4`、`src/options.cpp` の Boost.ProgramOptions のコード: Phase の初めに決めたとおり。
- ChangeLog (S16)。利用者に見える変更はないので、NEWS は変えない。

#### 4.3.2 実装 (2026-12-13)

- Phase の初めの S10 の検索: Phase 2 の後、`HAVE_ARPA_INET_H` と `HAVE_WINDOWS_H` は `CMakeLists.txt` と `cmake-config.h.in` にだけ、`HAVE_BOOST_PROGRAM_OPTIONS` は `src/options.cpp` (D9)、`CMakeLists.txt` のコメント、`m4/ax_boost_program_options.m4` にだけある。消す検査のほかのマクロは、§2.5 のとおり、どのファイルも使わない。
- `configure.ac` (D4、D8、S10): `AC_CHECK_HEADERS([arpa/inet.h])`、`AC_HEADER_STDBOOL`、`AC_C_INLINE`、`AC_C_CONST`、`AC_TYPE_INT16_T`、`AC_TYPE_INT32_T`、`AC_TYPE_SIZE_T`、`AC_HEADER_TIME`、`AC_TYPE_UINT16_T`、`AC_TYPE_UINT32_T`、`AC_FUNC_ERROR_AT_LINE`、`AC_CHECK_FUNCS([memset rint strtol pow sqrt])` を 3 つの節の見出しとともに消し、コメントにした検査 (`LT_PREREQ`、古い `AM_INIT_AUTOMAKE`、`AC_CHECK_LIB([z], [deflate])`、Boost の節) も消した。プログラム、libtool、ライブラリ (`AC_CHECK_LIB([m], [cos])`、`AX_CHECK_ZLIB`、libdeflate)、`AX_HAVE_QT`、`AX_CXX_COMPILE_STDCXX`、Qt WebSockets と Qt Multimedia の検査は残る。
- `CMakeLists.txt`: ヘッダの検査の節 (`include(CheckIncludeFileCXX)` と、`windows.h` と `arpa/inet.h` の検査) と、コメントにした Boost の節を消した。`cmake-config.h.in`: `HAVE_WINDOWS_H` と `HAVE_ARPA_INET_H` を消した。
- `m4/qt.m4` (S10) と、`m4/ax_boost_base.m4`、`m4/ax_boost_program_options.m4`、`m4/ax_boost_system.m4` (D8) を消した。`m4/` には `ax_check_zlib.m4`、`ax_cxx_compile_stdcxx.m4`、`ax_have_qt.m4` が残る。
- `src/options.cpp` (D9): `USE_Q_COMMAND_LINE_PARSER` とその条件、`<boost/program_options.hpp>` の include、Boost 用の補助関数 (`std::string` を返す `to_onoff()` と `to_string()`)、`Options::parseCmdLine()` の Boost による解析 (240 行) を消した: 272 行を消した。`<QCommandLineParser>` は Qt のほかのヘッダと並べて読み込む。これまでコンパイルされていたコードは変わらない。
- ChangeLog: 20.0.0 の項に項目を足した (S16)。NEWS は変えない。
- コミットの前に確かめたこと (Ubuntu 24.04、GCC 13.3) (S11):
  - Qt6 と Qt5 の CMake のビルドの `config.h` は、前と比べて `HAVE_ARPA_INET_H` と `HAVE_WINDOWS_H` だけが違う (定義されたマクロは前 8 個、後 7 個)。
  - 作業ツリーのコピーで、autotools の `config.h` は、前と比べて消した検査のマクロだけが違う: `HAVE_ARPA_INET_H`、`HAVE_MEMSET`、`HAVE_POW`、`HAVE_RINT`、`HAVE_SQRT`、`HAVE_STRTOL`、`HAVE_STDBOOL_H`、`HAVE__BOOL`、`HAVE_SYS_TIME_H`、`TIME_WITH_SYS_TIME` と、`_UINT32_T`、`const`、`inline`、`int16_t`、`int32_t`、`size_t`、`uint16_t`、`uint32_t` の未定義の行 (定義されたマクロは前 35 個、後 25 個)。`./bootstrap` は警告を出さない: `AC_HEADER_TIME` の警告が消えた。`make` は警告なくビルドし (Qt5)、`make dist` は tarball を作る。
  - Qt6 (`build`、Debug) と Qt5 (`build-qt5`、Release) の CMake のビルド: 警告はない。`ctest` は両方で 83 件が通った。OpenGL を使う 5 件はサンドボックスではスキップされた。
  - `rcssmonitor --version` と `--help` は前と同じく動く (ヘルプのオプションは 100 行)。
  - ビルドのファイルとソースに、`USE_Q_COMMAND_LINE_PARSER`、`HAVE_BOOST_PROGRAM_OPTIONS`、Boost はない。

### 4.4 Phase 4: WSL のミラーモードでの UDP

#### 4.4.1 設計

- `src/udp_monitor_transport.cpp`: アドレスとソケットを S12 のとおりにする。`bind( 0 )` のコメントは、ソケットが IPv4 である理由を書いてこの計画を指すコメントに置き換える。
- `test/test_monitor_transport.cpp`: S13 のテスト。
- NEWS と ChangeLog (S16)。
- 秋山の Windows での確認 (S14)。結果は計画書に記録する。

#### 4.4.2 実装 (2026-12-14)

- `src/udp_monitor_transport.cpp` (S12): `UdpMonitorTransport::open()` は、ホストに IPv4 のアドレスがあれば最初の IPv4 のアドレスを、なければ最初のアドレスを取り、サーバのアドレスが IPv4 ならソケットを `QHostAddress::AnyIPv4` に、IPv6 なら `QHostAddress::AnyIPv6` に、システムが選ぶポートでバインドする。`bind( 0 )` のコメントは、その理由を書いてこの計画を指すコメントに置き換えた。
- `test/test_monitor_transport.cpp` (S13): `udp` (IPv4 だけで受けるサーバのポートへの NUL つきのメッセージ、モニタ専用の別のポートからの返事、次のメッセージはそのポートへ)、`udpIPv4` (IPv4 のサーバに対してソケットが IPv4 で、`127.0.0.1` でも `localhost` でもサーバにメッセージが届く)、`udpIPv6` (`::1` のサーバに対してソケットが IPv6。IPv6 がなければスキップ)。関数 `describe()` は、失敗のメッセージにアドレスとそのプロトコルを書く。
- NEWS: UDP の項目。ChangeLog: 20.0.0 の項に項目を足した (S16)。
- コミットの前に確かめたこと (Ubuntu 24.04、GCC 13.3):
  - 変更の前のコードでのテスト (テストのコピーを、ソースのツリーに入れずにビルドした): `udp` は通り、`udpIPv4` と `udpIPv6` は、ソケットがデュアルスタックのアドレス (`0.0.0.0 (IPv4 and IPv6)`) にバインドされていたので失敗した。変更の後は、`monitor_transport` の 10 件が通る。
  - 手元でビルドした rcssserver (develop) と rcssmonitor (offscreen) を、`127.0.0.1` と `localhost` で UDP でつないだ: サーバはモニタの接続を表示し、モニタは専用のポートからサーバのメッセージを受け取る。この環境では `localhost` は `127.0.0.1` だけに解決される。
  - Qt6 (`build`、Debug) と Qt5 (`build-qt5`、Release) の CMake のビルド: 警告はない。`ctest` は両方で 83 件が通った。OpenGL を使う 5 件はサンドボックスではスキップされた。
  - 作業ツリーのコピーで、autotools の `make` は警告なくビルドする (Qt5)。
- Windows 11 での確認 (S14) は、プッシュの後にこのブランチで行う。
- 秋山による S14 の確認 (2026-12-14)。Issue のときとは別のマシンの Windows 11: Windows 10.0.26300.10253、WSL 2.6.3.0 (カーネル 6.6.87.2-1、WSLg 1.0.71)、Ubuntu 24.04.5 LTS と Ubuntu 26.04 で、`rcsoccersim` を使った:

  | Ubuntu | コード | NAT モード | ミラーモード |
  |---|---|---|---|
  | 24.04 | develop (7fbe140) | つながる | つながらない |
  | 24.04 | このブランチ (Phase 4) | つながる | つながらない |
  | 26.04 | develop (7fbe140) | つながる | つながらない |
  | 26.04 | このブランチ (Phase 4) | つながる | つながらない |

  - ミラーモードで、rcssmonitor は `updated server port number` を表示した: サーバの最初のメッセージは届いたが、その後は何も届かず、5 秒後に接続が切れた。
  - rcssserver がプロトコル v5 のモニタに送るメッセージを手元の環境で測った: 4106 バイトの `server_param`、865 バイトの `player_param`、約 790 バイトの `player_type` が 18 個、毎サイクル 2104 バイトの `show`。届いたのは小さいものだけ。
  - WSL の中で、あるソケットから別のソケットに、いくつかの大きさの UDP のデータグラムを `127.0.0.1` 宛てに送るスクリプト: NAT モードではすべて届く。ミラーモードでは、1472 バイト以下のものは届き、IP で分割される 1473 バイト以上のものは落ちる。`ip route get 127.0.0.1` は、NAT モードでは `local 127.0.0.1 dev lo`、ミラーモードでは `127.0.0.1 via 169.254.73.152 dev loopback0 table 127` を返す。`loopback0` の MTU は 1500。`.wslconfig` の `firewall=false` では何も変わらない。
  - ミラーモードで、`127.0.0.2` 宛てでは、すべての大きさが届くが、送信元のアドレスが `127.0.0.1` になり、サーバはそこに `loopback0` を通して返事をすることになる: `127.0.0.2` を指定した rcssmonitor はつながらない。eth0 のアドレス (`172.16.1.21`) 宛てでは、すべての大きさが、そのアドレスから `lo` を通って届く: eth0 のアドレスを指定した rcssmonitor は UDP でつながるが、試合を表示するまで 10 秒弱かかる。NAT モードと TCP ではすぐに始まる。遅れの原因は分からない (T23)。
  - したがって、ミラーモードでは、rcssmonitor はソケットがどうであれ、`127.0.0.1` で rcssserver のメッセージを UDP で受け取れない (D10)。

### 4.5 Phase 5: Windows でのネイティブのビルドの試行

#### 4.5.1 設計

- Phase の初めにツールチェインを決め (S15)、Claude が試行の手順を Phase の Issue に書く。
- 秋山が Windows 11 で試す (S15)。見つかった小さな問題は、秋山の判断で Claude が直す。どの修正も Ubuntu と CI でも確かめる。
- 試行の後、秋山が §3.3 のとおり決める。結果と決定を計画書に記録し、後に回すものは `docs/dev/todo.md` に入れる。

#### 4.5.2 実装 (2026-12-14)

- Phase の初めに: D11。試行の手順を https://github.com/rcsoccersim/rcssmonitor/issues/97 に書いた。
- 秋山の試行。Windows 11 26H2 (OS ビルド 26300.10253)、MSYS2 UCRT64 (GCC 16.2.0、CMake 4.5.1、Qt 6.12.1) で、Phase 4 の後のこのブランチを使った:
  - `cmake --build` が `src/sight.cpp` で止まった: `M_PI` が宣言されていない。GNU 拡張なし (D5) では、MinGW の `math.h` は `_USE_MATH_DEFINES` があるときだけ `M_PI` などの定数を定義する。Linux の g++ は C++ で常に `_GNU_SOURCE` を定義する。`-DCMAKE_CXX_FLAGS=-D_USE_MATH_DEFINES` でビルドできた。
  - `PATH` に `build/rcss/rcg` を足すと (Windows には RPATH がない)、ウィンドウ、ゲームログの再生、2D と 3D の表示、審判のホイッスルが動いた。
  - WSL の rcssserver への TCP (WSL 2.6.3、NAT モード) では、`localhost` (Windows では `::1`) と WSL のアドレスではつながり、`127.0.0.1` ではつながらなかった。PowerShell の `Test-NetConnection` でも同じだった。rcssserver は TCP を IPv6 のデュアルスタックのソケット (`*:6000`) で待ち受ける。WSL 3.0.5 では `127.0.0.1` でつながった (SRV-05)。
  - `ctest`: 71 件が通り、7 件がスキップされ (シェルスクリプトの偽の ffmpeg、desktop-file-utils がない、オフスクリーンのプラットフォームに OpenGL がない)、5 件が失敗した: `config_dialog`、`ui_color_scheme`、`whistle`、`log_cache`、`figure_pack`。これらは、Windows の Qt が使わない `HOME` と `XDG_*` を変えるか、`~/.rcssmonitor.conf` (Windows の設定ファイルはカレントディレクトリの `rcssmonitor.ini`) やドライブのないパスを前提にしている。
- 試行の後に決めた: D12〜D15。
- `std::numbers` (D15)。36 ファイル (`rcss/rcg/util.cpp`、`src/` の 5 ファイル、`src/view3d/` の 13 ファイル、17 のテスト) で、129 か所の `M_PI` を `std::numbers::pi` に、2 か所の `M_SQRT1_2` (`test/test_gait_table.cpp`) を `std::numbers::sqrt2 / 2` に置き換え、`#include <numbers>` を足し、`M_PI` の予備の定義を消した (`rcss/rcg/util.cpp`、`src/angle_deg.cpp`)。値は同じ: GCC 13.3 で、`std::numbers::pi == M_PI` と `std::numbers::sqrt2 / 2 == M_SQRT1_2` が `static_assert` で成り立つ。
- `rcss/rcg/CMakeLists.txt`: Windows では、librcssrcg の DLL を `rcssmonitor.exe` のディレクトリに置く (`RUNTIME_OUTPUT_DIRECTORY`。D12)。
- ChangeLog: Phase 5 の項目 (S16)。NEWS: ネイティブのビルドは未サポートのままで、ユーザから見える変更はないので、項目を足さない。
- `docs/dev/windows-native.md` と `windows-native_ja.md` (D13): 試行、ビルドと WSL の rcssserver への接続の手順、分かっている問題。
- `docs/dev/todo.md` と `todo_ja.md`: 新しい節「1.6 Windows」に T24 と T25。
- コミットの前に確かめたこと (Ubuntu 24.04、GCC 13.3): Qt6 の CMake のビルド (`build`、Debug) で警告はなく、`ctest` は 83 件が通った (OpenGL を使う 5 件はサンドボックスではスキップ)。`rcss/`、`src/`、`test/` に `M_PI`、`M_SQRT1_2`、`_USE_MATH_DEFINES` は残っていない。
- プッシュの後、`-DCMAKE_CXX_FLAGS` なしでビルドでき、`PATH` に `build/rcss/rcg` を足さずに `rcssmonitor.exe` が起動することを、秋山が Windows で確かめる。

### 4.6 Phase 6: WSL2 での rcssmonitor のチュートリアル

#### 4.6.1 設計

- `docs/windows.md` (S17)。Phase 5 の結果も、書くと決めたなら書く。D13 で決めた (2026-12-14): `docs/windows.md` ではネイティブのビルドに触れない。
- リンク、`EXTRA_DIST`、`docs/dev/release.md` (S18)。
- NEWS (S16)。
- 秋山が Windows 11 で手順を確かめる (S19)。Markdown のファイルのリンクは `.tmp/` のスクリプトで確かめる。

#### 4.6.2 実装 (2026-12-14)

- `docs/windows.md` (S17、S21)。7 つの節: 始める前に (rcssserver のチュートリアルの 1〜4 節。ゲームログだけなら 1〜3 節と git)、パッケージ (`README.md` と同じく Ubuntu のリリースごとに)、ビルドとインストール (ホームディレクトリで `./cmake-helper.sh install`、`which rcssmonitor`)、動かす (`rcsoccersim`、サーバとモニタを別々に、ゲームログ、`/mnt/c/`、`explorer.exe .`)、WSL のミラーモード (D10: TCP、`hostname -I` のアドレスへの UDP と T23 の遅れ、NAT モード)、更新とアンインストール、困ったとき (§2.1 のヒント)。ネイティブのビルドには触れない (D13)。
- `README.md` (Quick Start) と `docs/build.md` (Requirements、Installing the dependencies on Ubuntu): `docs/windows.md` へのリンク (S18)。`Makefile.am`: `EXTRA_DIST` に `docs/windows.md`。
- `docs/dev/release.md` と `release_ja.md`: §2 に、`README.md`、`docs/build.md`、`docs/windows.md` の apt のコマンドが同じかの確認 (S18)。§0 に、D17 の覚え書き。
- NEWS: `docs/windows.md` の項目。ChangeLog: Phase 6 の項目 (S16)。
- コミットの前に確かめたこと: `README.md`、`docs/build.md`、`docs/windows.md`、`docs/dev/release.md`、`release_ja.md` のリンクとアンカーを `.tmp/` のスクリプトで確かめた。rcssserver のチュートリアルのアンカーは、その develop (9029fb5) と照らした。apt のコマンドは 3 つの文書で同じ。作業ツリーの写しで、`./bootstrap`、`./configure`、`make` (警告なし)、`make dist` が通り、tarball に `docs/windows.md` が入る。
- プッシュの後、秋山がこのブランチで、Windows 11 で `docs/windows.md` をたどる (S19。3 節の手順 1 で `git clone -b feature/windows-wsl2`)。手順を確かめた環境の行は、その後に足す (S21)。
- 秋山の S19 の確認 (2026-12-15)。Windows 11 26H2 (OS ビルド 26300.9974)、WSL 3.0.5.0 (WSLg 1.0.79)、Ubuntu 26.04.1 LTS で、このブランチを使った: 2〜4 節、6 節、7 節は書いたとおりに動いた。`rcsoccersim` は最初は試合を映さなかった: `.wslconfig` から行を消したが `wsl --shutdown` をしていなかったので、WSL はミラーモードのままだった (`wslinfo --networking-mode` は `mirrored` を表示した)。ミラーモードでは、5 節の 2 つの方法でつながった。`hostname -I` のアドレスへの UDP は、やはり 10 秒弱かかった (T23)。
- 確認の後、秋山の指示で: 4 節に、試合が映らないときは 5 節を見ることを書いた。5 節に、`.wslconfig` の変更は `wsl --shutdown` の後に効くことと、モードの確かめ方 (`wslinfo --networking-mode`) を書いた。7 節に、`wsl --shutdown` をしていない場合を書いた。手順を確かめた環境の行を冒頭に足した (S21)。`docs/dev/todo.md` の T23: WSL 3.0.5 でも起きた。リンクとアンカーはスクリプトで確かめ直した。

### 4.7 ほかのリポジトリ

- この計画では rcssserver は変えない。rcssmonitor は rcssserver のバイナリ形式を自前のコードで読み、サーバの出力は変わらない。
- rcssserver の追従 Issue (S20): https://github.com/rcsoccersim/rcssserver/issues/186 。
- rcssmonitor に依存するリポジトリはない。librcssrcg がインストールするヘッダは変わらない (S4)。

## 5. Phase

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | §4.1: `CMakeLists.txt` と `configure.ac` の C++20、2 つの m4 のファイルの削除、19 件の警告、`README.md`、`docs/build.md`、NEWS、ChangeLog | 手元で、Qt6 と Qt5 の CMake のビルドと autotools のビルドが警告を出さず、テストが通る。CI のすべてのジョブが通る |
| 2 | §4.2: `rcss/rcg/detail/byteorder.h` (D6)、ntohs、htons、ntohl、htonl の代わりにそれを使うこと、include と `my_ntohs()` の削除、角度の修正、テスト、NEWS、ChangeLog | 新しいテストが通り、変更の前のコードでは負の角度だけで失敗した。ゲームログ v1〜v3 から読む値が、v1 と v2 の負の角度を除いて、変更の前と後で同じ (S9)。ビルドが新しい警告を出さず、テストが通る。CI のすべてのジョブが通る |
| 3 | §4.3: 使われていない検査の削除、ChangeLog | 両方のビルドの `config.h` が、消した検査のマクロだけで違い、`./bootstrap` が新しい警告を出さない (S11)。ビルドが新しい警告を出さず、テストが通る。CI のすべてのジョブが通る |
| 4 | §4.4: UDP のアドレスとソケット、テスト、NEWS、ChangeLog | テストが通り、IPv4 のテストは変更の前のコードでは失敗した。秋山が Windows 11 で、Ubuntu の rcssmonitor がミラーモードでも NAT モードでも UDP で受け取ることを見た (S14)。CI のすべてのジョブが通る。D10 で変えた (2026-12-14): ミラーモードでの受け取りの代わりに、秋山が Windows 11 で原因を突き止め、回避策を確かめた |
| 5 | §4.5: Windows でのネイティブのビルドの試行と、決めた修正 | 秋山がビルドを試し、§3.3 のとおり決めた。結果と決定が計画書にある。コードを変えたなら、ビルドが新しい警告を出さず、テストが通り、CI のすべてのジョブが通る |
| 6 | §4.6: `docs/windows.md`、そのリンク、`EXTRA_DIST`、`docs/dev/release.md`、NEWS | 秋山が Windows 11 で手順をたどり、そのとおりに動いた (S19)。文書のリンクが正しい。CI のすべてのジョブが通る |

## 6. テスト

- 手元で、コードを変える Phase ごとに: Qt6 (`build`) と Qt5 (`build-qt5`) の CMake のビルドと `ctest` (develop 7fbe140 で 82 件)、scratchpad の作業ツリーのコピーでの autotools (Qt5) のビルド。コンパイラが新しい警告を出さない。サンドボックスでは OpenGL を使う 5 件はスキップされる。必要なときは、秋山がサンドボックスの外ですべてのテストを動かす。
- Phase 1: §2.4 の試行をもう一度行う: Qt6 と Qt5 のビルドで、C++20 で警告が出ない。
- Phase 2 (S9): 新しいテスト (変更の前のコードでも動かす) と、ゲームログ v1〜v3 から読む値の比較。
- Phase 3 (S11): CMake の `config.h` と、作業ツリーのコピーでの `./bootstrap` と `./configure` の `config.h` を、変更の前と後で `diff` で比べる。`./bootstrap` の警告を前と後で比べる。
- Phase 4 (S13、S14): 新しいテスト (変更の前のコードでも動かす) と、秋山の Windows での確認。
- Phase 5 (S15): 秋山の Windows での試行。
- Phase 6 (S19): 秋山の Windows での確認と、スクリプトによるリンクの確認。
- CI: すべてのジョブ。CI に Windows のジョブはない (§3.3)。

## 7. 変更するファイル (見込み)

| ファイル | Phase | 変更 |
|---|---|---|
| `CMakeLists.txt` | 1、3 | `CMAKE_CXX_STANDARD` (1)。ヘッダの検査 (3) |
| `configure.ac` | 1、3 | C++20 のマクロ (1)。使われていない検査 (3) |
| `m4/ax_cxx_compile_stdcxx_17.m4`、`m4/ax_cxx_compile_stdcxx_14.m4` | 1 | 削除 |
| `src/main_window.cpp`、`test/test_view_switch.cpp` | 1 | 19 件の警告 |
| `README.md` | 1、6 | C++20 (1)。`docs/windows.md` へのリンク (6) |
| `docs/build.md` | 1、6 | C++20 (1)。`docs/windows.md` へのリンク (6) |
| `NEWS`、`ChangeLog` | 1、2、3、4、5、6 | S16 の項目 |
| `rcss/rcg/detail/byteorder.h` (D6) | 2 | 新規 |
| `rcss/rcg/util.cpp`、`rcss/rcg/handler.cpp`、`rcss/rcg/parser_v2.cpp`、`rcss/rcg/parser_v3.cpp`、`rcss/rcg/types.cpp`、`src/rcg_handler.cpp`、`src/disp_holder.cpp` | 2 | ntohs などの代わりの関数と include。`my_ntohs()` (`src/disp_holder.cpp`)。角度 (`rcss/rcg/util.cpp`) |
| `rcss/rcg/Makefile.am` | 2 | 新しいヘッダを `noinst_HEADERS` に |
| `test/test_rcg_byteorder.cpp`、`test/CMakeLists.txt` | 2 | 新しいテスト |
| `cmake-config.h.in`、`m4/qt.m4` | 3 | 消した検査の行。`m4/qt.m4` は削除 |
| `m4/ax_boost_*.m4`、`src/options.cpp` | 3 | `m4/ax_boost_*.m4` は削除 (D8)。Boost.ProgramOptions のコード (D9) |
| `src/udp_monitor_transport.cpp` | 4 | アドレスとソケット |
| `test/test_monitor_transport.cpp` | 4 | UDP のテスト |
| `rcss/rcg/`、`src/`、`src/view3d/`、`test/` の 36 ファイル (4.5.2) | 5 | `M_PI` と `M_SQRT1_2` の代わりに `std::numbers` (D15) |
| `rcss/rcg/CMakeLists.txt`、`docs/dev/windows-native.md`、`docs/dev/windows-native_ja.md` | 5 | Windows での DLL の場所 (D12)。ネイティブのビルドの記録。新規 (D13) |
| `docs/windows.md` | 6 | 新規 |
| `Makefile.am` | 6 | `docs/windows.md` を `EXTRA_DIST` に |
| `docs/dev/release.md`、`docs/dev/release_ja.md` | 6 | apt のコマンドの確認。D17 の覚え書き |
| `docs/dev/todo.md`、`docs/dev/todo_ja.md` | (計画)、2、4、5、6 | T19 と T20 (§8)。T21 (2、§8)。T22 と T23 (4、§8)。T24 と T25 (5、§8)。T26 (D16、§8)。T23 が WSL 3.0.5 でも起きた (6) |

## 8. 対象外

- C++23 に移った後に、このリポジトリの入れ替えの代わりに `std::byteswap` を使うこと。`docs/dev/todo.md` に記録した (T19)。
- `rcss/rcg/types.h` の `UInt32` が、符号なしではなく `std::int32_t` であること (§2.3)。直すと、インストールするヘッダと、その型のフィールドの値が変わる。`docs/dev/todo.md` に記録した (T20)。
- Windows でのネイティブのビルドへの対応と、Windows の CI のジョブ: Phase 5 の試行の後に決める (§3.3)。そこで後に回すものは `docs/dev/todo.md` に記録する。D12 で決めた: 対応しない。`docs/dev/todo.md` に記録した (T24)。
- Windows 向けのバイナリのリリース (D14)。`docs/dev/todo.md` に記録した (T25)。
- MSYS2 を使わない、Qt の公式パッケージでの Windows でのネイティブのビルド (D16)。`docs/dev/todo.md` に記録した (T26)。
- インストールしない `rcss/rcg/line_parser.h` を、`rcss/rcg/detail/byteorder.h` (D6) と同じく `rcss/rcg/detail/` に移すこと。`docs/dev/todo.md` に記録した (T21)。
- ミラーモードで、`127.0.0.1` 宛ての 1472 バイトを超える UDP のデータグラムが落ちることを WSL に報告すること: 報告しないと秋山が決めた (D10)。`docs/dev/todo.md` に見送りとして記録した (T22)。
- ミラーモードで、rcssmonitor が eth0 のアドレスに UDP でつなぐときの 10 秒弱の遅れ (4.4.2)。`docs/dev/todo.md` に記録した (T23)。

## 9. 記録

### 2026-12-12: 計画の草案を作った

- https://github.com/rcsoccersim/rcssmonitor/issues/91 とそのコメント、rcssserver の計画 SRV-04 と SRV-05、rcssserver の `docs/windows.md` (develop 6539025)、develop 7fbe140 のソースを読んだ (§2)。
- 読んで見つけたこと: `src/disp_holder.cpp` の `my_ntohs()` は呼ばれていない (§2.3)。ntohs の結果が符号なしであることに頼る呼び出し元がある (§2.3)。`pos_t` の負の角度が 16 度ずれる (§2.3)。`CMakeLists.txt` の `windows.h` の検査は、モジュールを読み込んでいない関数を呼ぶ (§2.2)。UDP のソケットは IPv6 のデュアルスタックのソケットで、rcssserver は UDP を IPv4 だけで受ける (§2.6)。
- Qt6 と Qt5 の CMake のビルドのソース 367 個を `-std=gnu++20 -fsyntax-only` でコンパイルした (GCC 13.3): エラーはなく、警告は Qt5 だけで 19 件 (§2.4)。スクリプトは `.tmp/cxx20-trial.sh` と `.tmp/cxx20-trial.py`。
- 秋山と D1〜D4 を決めた。
- §8 の T19 と T20 を `docs/dev/todo.md` と `docs/dev/todo_ja.md` に記録した。

この後: 秋山が計画を確認する。その後、計画 ID、計画 Issue、6 つの Phase のサブ Issue、https://github.com/rcsoccersim/rcssmonitor/issues/91 をそれらとどう結ぶか (案: 計画 Issue のサブ Issue にし、PR は develop に入るので、develop への取り込みの後に手で閉じる)、rcssserver の追従 Issue (S20)。

### 2026-12-12: 計画を確定した

- 秋山が計画と Issue の案を確認し、develop (7fbe140) から `feature/windows-wsl2` を作った。
- 計画 ID は MON-03。計画 Issue https://github.com/rcsoccersim/rcssmonitor/issues/92 と、Phase 1〜6 のサブ Issue https://github.com/rcsoccersim/rcssmonitor/issues/93 〜 https://github.com/rcsoccersim/rcssmonitor/issues/98 を作った。
- https://github.com/rcsoccersim/rcssmonitor/issues/91 は計画 Issue のサブ Issue にした。タイトルはそのままにする。PR は既定のブランチではなく develop に入るので自動では閉じない。develop への取り込みの後に手で閉じる。
- rcssserver の追従 Issue https://github.com/rcsoccersim/rcssserver/issues/186 を作った (S20)。Phase 4 と Phase 6 の Issue で blocked by にし、計画 Issue のサブ Issue にはしていない。

この後: 秋山が開始を確認してから Phase 1 (§4.1) に進む。

### 2026-12-12: Phase 1 を実装した

- 秋山の指示で Phase 1 を始めた。
- Phase 1 を実装した (4.1.2)。Qt5 の 19 件の警告は、`src/main_window.cpp` の 1 つの関数と、テストのショートカットの文字列で直した (S3)。
- CMake が `-std=gnu++20`、autotools が `-std=c++20` を使う理由を秋山が尋ねた。CMake のどのファイルも `CMAKE_CXX_EXTENSIONS` (既定は ON) を設定しておらず、`configure.ac` は以前から `noext` だった: どちらも C++17 のときのまま。すべてのソースが `-std=c++20` でコンパイルできたので、秋山が D5 を決めた: CMake も GNU 拡張なしでコンパイルする。
- 確かめたこと: Qt6 と Qt5 の CMake のビルドで警告がない、`ctest` の 82 件、autotools のビルド (4.1.2)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/93 に記録する。秋山が Phase 1 を確認し、Phase 2 の開始を確認してから Phase 2 (§4.2) に進む。

### 2026-12-13: Phase 2 を実装した

- 秋山の指示で Phase 2 を始めた。この Phase のチャットでは、変更の前に変更箇所を示すよう秋山が求めたので、ファイルごとに変更を示して確認を受けた。
- Phase 2 の初めに決めた: D6 と D7 (秋山)。D6 でヘッダを `rcss/rcg/detail/` に置いたのは、インストールしないヘッダを一般にどう見分けるかを秋山が尋ねた後。§8 の T21 を `docs/dev/todo.md` と `todo_ja.md` に記録し、T19 のヘッダの場所を直した。
- Phase 2 を実装した (4.2.2)。テストを先に書き、変更の前のコードでは負の角度だけで失敗した。サーバのゲームログ v1 では、負の向きの 2,178 行が 65536 足した値として読まれていた (S7)。
- 確かめたこと: ヘッダの下書きと ntohs などの比較、S9 (2) の比較、Qt6 と Qt5 の CMake のビルドで警告がない、`ctest` の 83 件、autotools のビルドと tarball、インストールするヘッダの C++17 でのコンパイル (4.2.2)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/94 に記録する。秋山が Phase 2 を確認し、Phase 3 の開始を確認してから Phase 3 (§4.3) に進む。

### 2026-12-13: Phase 3 を実装した

- 秋山の指示で Phase 3 を始めた。Phase 2 と同じく、ファイルごとに変更を示して確認を受けてから変えた。
- Phase 3 の初めに決めた: D8 と D9 (秋山)。D9 は、QCommandLineParser を常に使えると想定してよいかを秋山が尋ねた後。
- `AC_TYPE_INT16_T` などを消してよいかを秋山が尋ねた: 対応する環境では何も定義せず、コードは `<cstdint>` の `std::int16_t` を使う。検査に落ちる環境では、型 (と `const`、`inline`) を `config.h` でマクロとして定義し、C++ を壊す (§2.5)。
- Phase 3 を実装した (4.3.2)。
- 確かめたこと: 両方のビルドの `config.h` と `./bootstrap` の警告の前と後 (S11)、Qt6 と Qt5 の CMake のビルドで警告がない、`ctest` の 83 件、autotools のビルドと tarball、コマンドラインのヘルプ (4.3.2)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/95 に記録する。秋山が Phase 3 を確認し、Phase 4 の開始を確認してから Phase 4 (§4.4) に進む。

### 2026-12-14: Phase 4 を実装した

- 秋山の指示で Phase 4 を始めた。Phase 2、3 と同じく、ファイルごとに変更を示して確認を受けてから変えた。
- Phase 4 を実装した (4.4.2)。テストを先に書いた: 変更の前のコードでは、ソケットがデュアルスタックのソケットだったので、IPv4 のテスト (と IPv6 のテスト) が失敗した。
- 確かめたこと: 変更の前と後のテスト、手元の rcssserver への UDP での接続、Qt6 と Qt5 の CMake のビルドで警告がない、`ctest` の 83 件、autotools のビルド (4.4.2)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/96 に記録する。その後、秋山がこのブランチで、WSL2 の Ubuntu の rcssmonitor がミラーモードでも NAT モードでもサーバのメッセージを UDP で受け取ることを Windows 11 で確かめる (S14)。結果は計画書と https://github.com/rcsoccersim/rcssmonitor/issues/96 に記録する。

### 2026-12-14: Windows 11 での Phase 4 の確認と原因

- 秋山が、別のマシンの Windows 11 で Phase 4 を確かめた (S14): ミラーモードでは、Ubuntu 24.04 でも 26.04 でも、rcssmonitor はやはり UDP で受け取らず、変更の前のコードでも同じだった (4.4.2)。§2.6 の推測 (デュアルスタックのソケット) は誤りだった。
- rcssserver のメッセージの大きさと、いくつかの大きさの UDP のデータグラムを送るスクリプトでの秋山のさらなる確認から、ミラーモードでは WSL が `127.0.0.1` を `loopback0` に通し、そこで 1472 バイトを超えるデータグラムが落ちることが分かった。eth0 のアドレスで回避でき、TCP は動く (4.4.2)。
- 秋山と D10 を決めた。データグラムが落ちることを WSL には報告しないと秋山が決めた。§8 の T22 (見送り) と T23 を `docs/dev/todo.md` と `todo_ja.md` に記録した。NEWS の UDP の項目では WSL に触れないようにした。

この後: 確認の結果を https://github.com/rcsoccersim/rcssmonitor/issues/96 に記録し、rcssserver の追従 Issue (https://github.com/rcsoccersim/rcssserver/issues/186) に D10 を伝える。秋山が Phase 4 を確認し、https://github.com/rcsoccersim/rcssmonitor/issues/96 を閉じる。その後、秋山が開始を確認してから Phase 5 (§4.5) に進む。

### 2026-12-14: Phase 5 (Windows でのネイティブのビルドの試行)

- 秋山の指示で Phase 5 を始めた。初めに D11 を決め、試行の手順を https://github.com/rcsoccersim/rcssmonitor/issues/97 に書いた。
- 秋山が、Windows 11 で MSYS2 UCRT64 を使ってネイティブのビルドを試した (4.5.2): `-D_USE_MATH_DEFINES` でビルドでき、動き、5 件のテストは Linux を前提にしているので失敗する。WSL 2.6.3 では、Windows の `127.0.0.1` から WSL の rcssserver に TCP で届かず、`localhost` (`::1`) では届いた。
- 秋山と D12〜D15 を決めた。Windows 向けのバイナリのリリースの手順をこの計画で作れるかを秋山が尋ねた: この計画には含めない (D14)。`std::numbers` への置き換えをこの計画で行えるかを秋山が尋ねた: `_USE_MATH_DEFINES` の代わりに Phase 5 で行う (D15)。
- D12 と D15 の修正、`docs/dev/windows-native.md` (D13)、`docs/dev/todo.md` の T24 と T25 を実装した (4.5.2)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/97 に記録し、秋山が Windows でビルドと起動を確かめる。rcssserver の追従 Issue (https://github.com/rcsoccersim/rcssserver/issues/186) に、WSL 2.6.3 では Windows の `127.0.0.1` から WSL の rcssserver に TCP で届かなかったことを伝える (その `docs/windows.md` の 7 節)。その後、秋山が Phase 5 を確認し、Phase 6 の開始を確認してから Phase 6 (§4.6) に進む。

### 2026-12-14: Qt の公式パッケージでのネイティブのビルド (D16)

- 秋山が、MSYS2 を使わず Qt の公式パッケージで、Windows でのネイティブのビルドも試すことにし、作業の量を尋ねた。Claude がソースを調べた: simdjson のほかは、POSIX のヘッダ、GCC の拡張、`windows.h` を使っておらず、CMake は zlib を必要とする。見積もり: Qt のインストーラの MinGW なら小 (zlib をソースからビルドし、DLL を `PATH` に足すか `windeployqt` で集める)。MSVC なら中〜大 (librcssrcg の DLL のシンボル、警告のオプション、`/utf-8`、Windows でビルドして初めて分かるエラー)。
- 秋山が、この計画には含めず、`docs/dev/todo.md` に入れると決めた (D16、T26)。秋山が近いうちに、この計画とは別に試す。

この後: 秋山が開始を確認してから Phase 6 (§4.6) に進む。

### 2026-12-14: Phase 6 を実装した

- 秋山の指示で Phase 6 を始めた。§3.3 には、その初めに決めることはない。
- `docs/windows.md`、そのリンク、`EXTRA_DIST`、`docs/dev/release.md`、NEWS、ChangeLog を書いた (4.6.2)。S21 を決め、秋山と D17 を決めた。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/98 に記録する。秋山が Windows 11 で `docs/windows.md` をたどり (S19)、手順を確かめた環境の行を足す (S21)。その後、秋山が Phase 6 を確認し、develop への PR に進む。

### 2026-12-15: Windows 11 での Phase 6 の確認

- 秋山が、このブランチで、Windows 11 で `docs/windows.md` をたどった (S19、4.6.2)。手順は動いた。`wsl --shutdown` をしていなかったので WSL がミラーモードのままで、`rcsoccersim` は最初は試合を映さなかった。
- 秋山の指示で、`docs/windows.md` の `.wslconfig` を変えるところすべてに `wsl --shutdown` と `wslinfo --networking-mode` を書き、手順を確かめた環境の行を足した (S21)。

この後: コミットとプッシュの後、CI を確かめて https://github.com/rcsoccersim/rcssmonitor/issues/98 に記録する。その後、秋山が Phase 6 を確認し、develop への PR に進む。
