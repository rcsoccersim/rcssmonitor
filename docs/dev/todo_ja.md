# rcssmonitor の TODO (将来の作業)

| 項目 | 内容 |
|---|---|
| 対象 | rcssmonitor の開発者とメンテナ |
| 作成日 | 2026-11-25 |
| 最終更新日 | 2026-12-15 |
| 英語版 | [todo.md](todo.md) (内容は同じ) |
| 配布 | この文書は配布物 (tarball) に含めない (`.gitattributes` の `docs/dev`) |

rcssmonitor 全体の、まだしていない作業の一覧。計画書 (`docs/plan`) で対象外にしたものと、見送ったものを集めた。Web 版 (rcssmonitor-web) への移植をどこで管理しているかは §2 に書く。

## 使い方

- 1 項目 1 行。番号 (T1、T2、…) は振り直さない。項目を消さず、状態を変える。Web 版の W1〜W29 の番号は rcssmonitor-web で続ける (§2)。
- 状態:
  - 未着手: いつかする。
  - 作業中: 計画書へのリンクを添える。
  - 完了: PR の番号を添える。
  - 見送り: しないと決めた。理由を添える (同じ検討を繰り返さないため)。
  - 未決: するかどうかを決めていない。決めることを添える。
- 規模の目安: 小 (1 日ほど)、中 (数日)、大 (1 週以上。計画書を作る)。
- 始めるときは `docs/plan` に計画書を作り、ここからリンクする。
- 計画書で対象外にしたもの、見送ったものは、ここにも足す (由来に計画書と節を書く)。

## 1. rcssmonitor (デスクトップ版)

### 1.1 画像と動画の出力

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T1 | Qt Multimedia による動画の出力: Qt 6.8 以上の `QMediaRecorder` と `QVideoFrameInput` で、ffmpeg なしに動画を作る。CMake のオプション (既定は OFF) の内側の試作、速さの計測、残すかの判断 | [F6 §4.8](../plan/2026-11-22-03_frame-export_ja.md)、F6 の D20 (段階 9 を見送り) | 大 | 未着手。初めに試作の環境を決める (aqtinstall で `~/Qt`、ubuntu:26.04 のコンテナ、`continue-on-error` の CI のジョブ) |
| T2 | 動画への音声 (審判の笛など) | F6 §8、[総合の計画](../plan/2026-11-22-00_v20-features_ja.md)の対象外 | 中 | 未着手 |
| T3 | 止まっているフレームを飛ばす出力 | F6 §8 | 中 | 未着手。3D の補間は隣り合う番号を前提にしている |
| T4 | 出力する範囲の一覧を、ファイルに保存して読む | F6 §8 | 小 | 未着手 |
| T5 | 再生しながらの画面の録画 | F6 §8 | — | 見送り: OBS などに任せる |
| T6 | 範囲をまとめた動画のつなぎの効果 (フェード、字幕) | F6 §8 | — | 見送り: ffmpeg で後から加工する ([export.md の Tips](../export.md#tips)) |

### 1.2 ログとネットワーク

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T7 | GitHub のトークンによる認証: API の上限を 1 時間 60 回から 5000 回に上げ、非公開のリポジトリも読む | [F5 の対象外](../plan/2026-11-22-02_remote-logs_ja.md) | 中 | 未着手。トークンの保存の方法を決める |
| T8 | ダウンロードしながらの再生 (ストリーミング) | F5 の対象外 | 中 | 未着手 |
| T9 | rcl (コマンドのログ) のダウンロード | F5 の対象外 | 中 | 未着手 |
| T10 | wss:// (TLS) の接続 (リバースプロキシ経由) | [TCP / WebSocket の対象外](../plan/2026-11-06_transport_ja.md) | 中 | 未着手。サーバは TLS に対応していない |
| T22 | WSL のネットワークのミラーモードで、`127.0.0.1` 宛ての 1472 バイトを超える UDP のデータグラムが落ちることを WSL (microsoft/WSL) に報告する: `127.0.0.1` は `loopback0` (MTU 1500) を通る。そこでは rcssmonitor が rcssserver のメッセージを UDP で受け取れない | [Windows と WSL2 の計画の対象外](../plan/2026-12-12-00_windows-wsl2_ja.md) (D10、§8) | — | 見送り: 報告しないと秋山が決めた (2026-12-14)。回避策 (TCP、eth0 のアドレス、NAT モード) は `docs/windows.md` (計画の Phase 6) で案内する |
| T23 | WSL のミラーモードで、rcssmonitor が eth0 のアドレスに UDP でつなぐと、試合を表示するまで 10 秒弱かかる (NAT モードと TCP ではすぐに始まる) | Windows と WSL2 の計画の対象外 (4.4.2、§8) | 小 | 未着手。原因は分からない。WSL 2.6.3 (4.4.2) と WSL 3.0.5 (4.6.2) で起きた |

### 1.3 3D 表示

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T11 | バイナリの rcg (v1〜v3) の 3D での扱いの改善 | [3D 表示の対象外](../plan/2026-11-11_3d-view_ja.md) | 小 | 未着手。今は 2D と同じく読めるだけ |
| T12 | 2.5 次元のシミュレータのサーバの形式に合わせる | 3D 表示の対象外 | 中 | 未決: 形式が決まってから |
| T13 | 価値の低い描画の機能の見直し (リアルな芝、精緻な影と簡易な影を 2 つ持つこと)。自分で持つ描画のコードを減らす | 3D 表示の対象外 (Qt Quick 3D の検討の結論) | 中 | 未決: 減らすものを決める |
| T14 | 人型の motion matching | 3D 表示の対象外 | — | 見送り: 前の姿勢に頼るので、姿勢をログのフレームだけから決める原則 (3D の計画 §5.2) と合わない |
| T15 | Qt Quick 3D への移植 | 3D 表示の対象外 | — | 見送り: 減るコードが小さく、移植の手間と、見た目か速さをあきらめることが要る。確かめるなら小さな試作で 2 点 (人型 22 体を独自のシェーダなしで動かせるか、ユニフォームの塗り分け) |
| T18 | 観客席の段、座席、観客を大きくする: Web 版は rcssmonitor の 2 倍にし、列を 16 から 8 に減らした (rcssmonitor の観客は、高さ 0.42 m の段に収めて描くので実際の半分ほどで、身長 1.85 m で描く人型に比べて小さすぎる)。倍率は rcssmonitor でもスクリーンショットで見比べて決める | [注視点の線の計画の対象外](../plan/2026-12-02-00_focus-line-head_ja.md) (D2)、[Web 版の計画](https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/plan/2026-12-02-00_desktop-port.md)の U28 | 中 | 未着手。注視点の線の計画の取り込みの後に、計画書を作る |

### 1.4 コードの整理

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T16 | 2D の実装の整理: (1) `src/` を役割ごとのサブディレクトリにする (例: `model`、`geom`、`view`、`view2d`、`view3d`、`app`)。依存の向きをテストで守らせる。(2) `Options` を分け、モデルとビューを分ける | 3D 表示の対象外 (2026-11-17、ユーザ) | 大 | 未着手。計画書を作る |
| T19 | `rcss/rcg/detail/byteorder.h` の入れ替えの代わりに `std::byteswap` (C++23) を使う | [Windows と WSL2 の計画の対象外](../plan/2026-12-12-00_windows-wsl2_ja.md) (§8) | 小 | 未着手。rcssmonitor が C++23 に移った後 |
| T20 | `rcss/rcg/types.h` の `UInt32` が、符号なしではなく `std::int32_t` である。`std::uint32_t` にすると、インストールするヘッダと、その型のフィールド (たとえば `ShowInfoT::time_`) の値が変わる | Windows と WSL2 の計画の対象外 (§2.3、§8) | 小 | 未決: librcssrcg の利用者を考えて、変えるかを決める |
| T21 | インストールしない `rcss/rcg/line_parser.h` を、`rcss/rcg/detail/byteorder.h` と同じく `rcss/rcg/detail/` に移し、インストールしないヘッダをディレクトリでインストールするヘッダと見分けられるようにする | Windows と WSL2 の計画の対象外 (§8) | 小 | 未着手 |

### 1.5 音

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T17 | 笛のほかの効果音 (歓声など) | 総合の計画の対象外 | 中 | 未着手 |

### 1.6 Windows

| # | 項目 | 由来 | 規模 | 状態 |
|---|---|---|---|---|
| T24 | Windows でのネイティブのビルドへの対応 (MSYS2 UCRT64。[windows-native_ja.md](windows-native_ja.md)): Windows の CI ジョブ。Linux を前提にしている 5 件のテスト (`config_dialog`、`ui_color_scheme`、`whistle`、`log_cache`、`figure_pack`: `HOME`、`XDG_*`、`~/.rcssmonitor.conf`、ドライブのないパス)。`build/test/` のテストのための librcssrcg の DLL。`rcssmonitor.exe` のアイコン (`src/rcssmonitor.rc` をビルドに入れる) | [Windows と WSL2 の計画の対象外](../plan/2026-12-12-00_windows-wsl2_ja.md) (D12、§8) | 大 | 未着手。今は対応しない (D12) |
| T25 | Windows 向けのバイナリのリリース: Qt と MinGW の DLL と Qt のプラグイン (たとえば `windeployqt6` で集める)、zip、ライセンスの文書 (LGPL の Qt など)、MSYS2 のない Windows での確認、`docs/dev/release.md` の手順、署名のない実行ファイルへの Windows の警告。先に T24 が要る (対応の方針の見直し、Windows の CI ジョブ、テスト)。20.0.0 で配布をやめた AppImage と同じく、バイナリは保守の負担になる | Windows と WSL2 の計画の対象外 (D14、§8) | 大 | 未決: 始めるなら計画書を作る |
| T26 | Qt の公式パッケージ (Qt のインストーラ) を使い、MSYS2 を使わない、Windows でのネイティブのビルドの試行。Qt のインストーラの MinGW では: zlib をソースからビルドする (Qt のパッケージには含まれない)。Qt、MinGW、zlib の DLL を `PATH` に足すか、`rcssmonitor.exe` の隣に置く (`windeployqt`。T25 でも要る)。MSVC では、さらに: librcssrcg の DLL のシンボルの書き出し (たとえば `WINDOWS_EXPORT_ALL_SYMBOLS`。そのヘッダにグローバル変数はない)、`-W -Wall` の代わりの MSVC の警告のオプション、`/utf-8` (70 のファイルに ASCII 以外の文字がある)、ビルドして初めて分かるエラー | Windows と WSL2 の計画の対象外 (D16、§8) | 小 (MinGW)、大 (MSVC) | 未着手。秋山が近いうちに、計画とは別に試す |

## 2. Web 版 (rcssmonitor-web) への移植

Web 版は、当面は秋山の個人のプロジェクトとする。デスクトップ版の機能の Web 版への移植 ([総合の計画](../plan/2026-11-22-00_v20-features_ja.md)の U21) は、[rcssmonitor-web の `docs/todo.md`](https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/todo.md) の §4 で管理する。そこでは 2026-12-02 から同じ番号 W1〜W29 を使い、状態を最新に保っている。W の番号は、ここでは使い直さない (総合の計画の U22、2026-12-15)。

2026-12-15 までは、この節に項目そのものを並べていた: [8643e3b のこのファイル](https://github.com/rcsoccersim/rcssmonitor/blob/8643e3bc233daf8b26a087078ea656dad9871988/docs/dev/todo_ja.md) を見る。
