# URL からのログの再生と、ログの一覧 (GitHub、archive) 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-11-22 |
| 最終更新日 | 2026-11-24 |
| 対象 | rcssmonitor develop (5affd90、20.0.0-beta.1) |
| ブランチ | `feature/remote-logs` (審判の笛 (F4) を取り込んだ develop から。ユーザが GitHub 上で作る) |
| 状態 | 計画を作った (2026-11-22)。段階 1〜5 を `feature/remote-logs` で済ませ、PR #75 (Squash Merge) で develop に取り込んだ (b3762c3、2026-11-24)。段階ごとの進み具合は、次の「進み具合」の表 |
| 英語版 | [2026-11-22-02_remote-logs.md](2026-11-22-02_remote-logs.md) (内容は同じ) |
| 関連 | 総合の計画 [2026-11-22-00_v20-features_ja.md](2026-11-22-00_v20-features_ja.md) の F5。参照実装: rcssmonitor-web の `src/io/fetch-log.ts`、`src/ui/dialogs/open-url-dialog.ts`、`docs/protocol.md` |

## 進み具合

段階ごとの作業と完了条件は §5、経緯は §9 にある。

| 段階 | 内容 | 状態 | ユーザの確認 | CI | コミット | プッシュ |
|---|---|---|---|---|---|---|
| 1 | URL から開く、ドロップ、コピーの保存 (4.1。D3〜D8) | 完了 | 済み | 通過 | d56fad4、ce0870e (D7)、f1bccac (D8) | 済み |
| — | CI: Qt 6.10 の時間切れ、Ubuntu 24.04 と Qt 6.4 (総合の計画の U20) | 完了 | — | 通過 | 4d08f2b、26b4935 | 済み |
| 2 | GitHub のログの一覧 (4.2。D9〜D11) | 完了 | 済み | 通過 | ec341e2 | 済み |
| 3 | archive の一覧と、出どころの編集 (4.3。D12、D13) | 完了 | 済み | 通過 | 42e08a1 (テストの環境: bec0f96) | 済み |
| 4 | ログの一覧のフィルタ (4.4。D14) | 完了 | 済み | 通過 | 96eb9a2 | 済み |
| 5 | Web サーバのファイルの一覧 (4.5。D15) | 完了 | 済み | 通過 | b76e4bf | 済み |
| — | develop への取り込み (PR #75、Squash Merge) | 完了 | 済み | 通過 | b3762c3 | 済み |

## 1. 目的と方針

- URL を与えると、rcg ファイルをダウンロードして再生できるようにする。
- GitHub のリポジトリにあるログの一覧を出し、選んで再生できるようにする。
- archive.robocup.info のログの一覧も出せるようにする。ただし、2026-11-22 の時点でサイトにつながらないので、GitHub を先に作り、archive は後にする (ユーザ、2026-11-22)。
- QtNetwork はすでに必須の依存 (UDP、TCP の接続に使っている) なので、`QNetworkAccessManager` を使えば新しい依存は要らない。

## 2. 現状 (develop 5affd90)

- ログはファイルのパスからしか開けない。File > Open Game Log (`MainWindow::openGameLogFile()`、main_window.cpp:2145) → `openGameLogFile( const QString & )` (1759 行。`QFile::exists` が前提) → `openGameLogFileImpl()` (1859 行) → `loadGameLogFile()` (`src/game_log_file.cpp`)。
- コマンドラインの位置引数 (options.cpp:1597) はローカルのパスとして扱い、起動の 100 ms 後に開く (main_window.cpp:191)。
- 読み込みは GUI のスレッドで同期して行う。`RCGHandler` が 500 ms 後に進捗のダイアログを出す (中止のボタンなし)。
- gzip は、libdeflate があればメモリの上で展開する (`inflateWithLibdeflate`、game_log_file.cpp の無名の名前空間)。zlib は `gzopen(path)` でファイルからしか読めない。パーサ自体はメモリからも読める (`rcss/rcg/parser.h`)。
- `QNetworkAccessManager` はどこも使っていない。Qt6 の TLS のプラグイン (OpenSSL) は手元にある。
- ウィンドウへのドラッグ & ドロップはない (`dragEnterEvent`/`dropEvent` はコメントアウト)。最近開いたファイルの一覧もない。

### 2.1 外部のサイト (2026-11-22 に確かめた)

**GitHub (`rcsoccersim/RoboCup2026`)**
- 既定のブランチは `main`。`logs/Finals/`、`logs/GroupA/`〜 の下に `*.rcg.gz` と `*.rcl.gz` がある。全 313 件のうち、名前に rcg を含むものが 144 件。
- `GET https://api.github.com/repos/rcsoccersim/RoboCup2026/git/trees/HEAD?recursive=1` (未認証): 200、約 85 KB の JSON で全ファイルが返る (`truncated` は false)。`REF` に `HEAD` を使える。`ETag` が付く。
- 未認証の上限は 60 回/時 (`x-ratelimit-limit: 60`)。`If-None-Match` で 304 が返っても、残りの回数は減った。
- ファイルの実体: `https://raw.githubusercontent.com/rcsoccersim/RoboCup2026/HEAD/logs/Finals/<名前>.rcg.gz` が 200 で返る (`application/octet-stream`、約 4.8 MB)。このリポジトリは Git LFS を使っていない (`.gitattributes` は `logs/ export-ignore` だけ)。
- ファイル名の形: `YYYYMMDDhhmm-左のチーム_得点-vs-右のチーム_得点.rcg.gz`。PK 戦があれば `_得点_PK の得点` (例 `202607050025-FRA-UNIted_0_4-vs-NexusPrime_0_2.rcg.gz`)。チーム名に `-` と `_` が入ることがある (例 `RoboTech_Coach_base_0`、`FC-AIT_2`)。

**archive**
- `archive.robocup.org` (ユーザが最初に書いた名前。誤り): HTTPS は TLS の誤り (`tlsv1 unrecognized name`)。HTTP は Nginx Proxy Manager の既定のページ。
- `archive.robocup.info` (正しい名前): HTTPS も HTTP も接続できない。
- 2026-11-24 に確かめ直した: `archive.robocup.info` は HTTPS と HTTP でつながる (200)。robots.txt は空 (制限なし)。h5ai (ディレクトリの一覧を見せる仕組み) で作られていて、JavaScript なしの一覧の表 (`fb-n`、`fb-d`、`fb-s`) と、JSON の API (`POST /`、`action=get&items[href]=DIR&items[what]=1`。大きさはバイト、時刻はミリ秒) で一覧が取れる。2D のログは `/Soccer/Simulation/2D/logs/` の下の `RoboCup/` (2004〜2023 年。2020 年はない) と `RCAP/` (2018 年) にあり、年の下はラウンドやグループの入れ子 (深さは年による)。ファイルは試合ごとの `.rcg.gz` (と `.rcl.gz`、古い年には `.log.gz`)。名前は 2004 年から `日時-左_得点-vs-右_得点.rcg.gz` の形で、日時は 12 桁と 14 桁 (秒まで) がある。
- 同じ日に、rcsoccersim の Organization の公開のリポジトリは 7 つで、名前が RoboCup で始まるのは RoboCup2026 だけ。RoboCup2026 の木は 1 回の要求で取れ (`truncated` は false)、ログは 144 件、21 のディレクトリ。計画のファイル名の解釈 (4.2) で 144 件すべてが読めた (PK 戦 3 件、チーム 13)。

### 2.2 rcssmonitor-web の実装 (移植の元)

- `src/io/fetch-log.ts`: `parseLogUrl` (空白の除去、`http`/`https` だけ、ユーザ名とパスワードのある URL を拒む)、`githubRawUrl` (`github.com/OWNER/REPO/blob|raw/REF/PATH` → `raw.githubusercontent.com/OWNER/REPO/REF/PATH`)、`githubLfsUrl` (→ `media.githubusercontent.com/media/OWNER/REPO/REF/PATH`)、`lfsPointerSize` (1024 バイト未満で `version https://git-lfs.github.com/spec/v1\n` で始まり、`size N` の行がある)、`logNameFromUrl`、進捗と中止のあるダウンロード。
- `test/unit/fetch-log.test.ts`: 上の関数の単体テスト (移植する)。
- `docs/protocol.md`: GitHub の各 URL の振る舞いの表。
- ブラウザの制約 (CORS、mixed content) は、デスクトップのアプリには関係ない。

## 3. 決定事項

### 3.1 ユーザの決定 (2026-11-22)

| # | 内容 |
|---|---|
| D1 | GitHub を先に作り、archive は後にする (archive は `archive.robocup.info`。今はつながらない) |
| D2 | GitHub の一覧は、既定のリポジトリ (`rcsoccersim/RoboCup2026`) を入れておき、ユーザが `owner/repo` を設定で足せる |
| D3 | ダウンロードしたログは、キャッシュ (`QStandardPaths::CacheLocation` の下、例 `~/.cache/rcssmonitor/logs/`) に URL ごとに置く。同じ URL は、前に最後までダウンロードできていれば再利用する。キャッシュを消す操作を用意する (2026-11-24、段階 1 の初め) |
| D4 | ウィンドウへのドラッグ & ドロップは、URL とローカルのファイル (`.rcg`、`.rcg.gz`) の両方を開く (同上) |
| D5 | 開いているログのファイルのコピーを保存する操作 (File > Save a Copy of Game Log...) を足す。ローカルのログでも使える (同上)。名前は、初めは Save Game Log As... としたが、中身はファイルのコピーなので、ユーザが Save a Copy of Game Log... に決めた (2026-11-24) |
| D6 | 設計上の判断 S1〜S7 は案のとおりとする。ダウンロードの大きさの上限 (S4) は 200 MB (同上) |
| D7 | web 版から移した URL の関数 (段階 1 では `log_url.h` のグローバル関数にした) を、クラスにまとめる。URL の解釈は状態を持たない static だけのクラス `LogUrl`、キャッシュはディレクトリを持つクラス `LogCache` (`log_cache.{h,cpp}`)。`LogDownloader` の static にはしない (ダイアログやコマンドラインは URL を確かめるだけで、Qt Network の `QObject` に頼らないため。キャッシュはダウンロードの仕事でないため) (2026-11-24、段階 1 の見直しでユーザが決めた) |
| D9 | ログの一覧は、ディレクトリ (Finals、GroupA など) ごとの木にする。列は日時、左のチーム、得点 (PK 戦の得点は括弧で)、右のチーム、大きさ。チーム名で絞り込む欄を付け、列の見出しで並べ替える (2026-11-24、段階 2 の初めにユーザが決めた) |
| D10 | ログの一覧のダイアログ (File > Browse Game Logs...) はモードレスにし、ログを開いても閉じない (試合を次々に開いて見るため。Player Type List と同じ) (同上) |
| D11 | 既定の出どころは、GitHub の `rcsoccersim/RoboCup2026` と archive.robocup.info の 2D のログ全部 (`/Soccer/Simulation/2D/logs/`。RoboCup と RCAP)。archive は段階 2 の後に、このブランチで段階 3 として作る。将来ログは GitHub に集める予定 (ユーザ) なので、そのときは archive を出どころから外せるようにしておく (同上) |
| D12 | archive の一覧は、ディレクトリごとに 1 日の間キャッシュから使う (archive は過去の大会のログで、ほとんど変わらない。Reload で取り直せる) (2026-11-24、段階 3 の初めにユーザが決めた) |
| D13 | 出どころの一覧は、既定のもの (RoboCup2026 と archive) も含めて、利用者が足し引きできる (既定の出どころも利用者が変えられるほうが便利なため)。D2 と D11 の、既定の出どころを消せない作りを改める。将来 archive を外すときも、既定の一覧から外せばよい (同上) |
| D14 | ログの一覧のフィルタを増やす: 左のチーム、右のチーム、両チーム (対戦)、日付の範囲、指定したチームの勝ち負け。入力は「Team (チーム名) + Side (どちらでも・左・右) + vs (相手)」の形にし、Result (勝ち・引き分け・負け) は Team のチームから見たもの。PK 戦は、その勝者を勝ちとする (引き分けは PK 戦のない同点の試合だけ)。出どころをまたいだ検索は要らない。このブランチの段階 4 として作る (2026-11-24、ユーザが決めた) |
| D15 | h5ai のほかに、Web サーバのただのファイルの一覧 (Apache の autoindex など、リンクの並んだページ) も出どころにできるようにする。h5ai か、ただの一覧かは自動で見分ける (h5ai の API を先に試し、h5ai の答えでなければ GET でページを読む。わかった種類は覚えておく)。ユーザが示した例のサーバ (Apache の FancyIndexing の表の形。今は RoboCup2025 のログ) は、既定の出どころに入れない (ユーザが Add... で足す)。このブランチの段階 5 として作り、F5 の PR に含める (2026-11-24、ユーザが決めた) |
| D8 | 審判の笛 (F4) の規則 (`whistle_rules.h` のグローバル関数) も、static だけのクラス `WhistleRules` にそろえる。このブランチの別のコミットにする (同上) |

### 3.2 設計上の判断 (Claude。段階の初めにユーザが確認する)

| # | 内容 | 理由 |
|---|---|---|
| S1 | ダウンロードしたファイルはディスクに置き、既存の `openGameLogFile( path )` で開く。パーサと読み込みの仕組みは変えない | zlib はファイルからしか読めない。読み込みの経路を 1 つに保つ |
| S2 | リダイレクトは `QNetworkRequest::NoLessSafeRedirectPolicy` で追う (明示する) | Qt5 の既定は追わない。https から http への転送は追わない |
| S3 | `http` と `https` 以外の URL は拒む。ユーザ名とパスワードのある URL も拒む (web 版と同じ) | 意図しないスキームを読まない |
| S4 | ダウンロードの大きさに上限を設ける (既定の値は段階 1 で決める。1 試合は gzip で数 MB) | 誤った URL で巨大なファイルを読まない |
| S5 | GitHub への要求の `User-Agent` は `rcssmonitor/VERSION` とし、個人の情報は入れない | GitHub は `User-Agent` を求める |
| S6 | GitHub の一覧はディスクにキャッシュし、ユーザの「再読み込み」か、一定の時間 (例 1 時間) の後にだけ取り直す | 未認証は 60 回/時で、304 でも回数が減るため |
| S7 | ダウンロードしたファイルはパーサにとって信頼できない入力なので、壊れたファイルで落ちないことをテストで確かめる (パーサは 3D 表示の計画の Phase 2 で頑健にした) | 外部のファイルを読むため |

### 3.3 段階の初めに決めること

- **ダウンロードの置き場所 (段階 1)**。推奨: `QStandardPaths::CacheLocation` (例 `~/.cache/rcssmonitor/logs/`) の下に、URL ごとに置く。同じ URL は、前に最後までダウンロードできていれば再利用する。キャッシュを消す操作 (ダイアログのボタン) を用意する。もう 1 つの案は、一時ファイルに置いて閉じたら消すもの (再利用はしない)。
- **ローカルのファイルのドラッグ & ドロップ (段階 1)**: URL のドロップと一緒に、ローカルのファイルのドロップも足すか。
- **ダウンロードしたログの保存 (段階 1)**: 「別名で保存」を用意するか (キャッシュを選んだなら、場所を開く操作で足りるか)。
- **一覧の列と絞り込み (段階 2)**: 日時、チーム、得点、大きさ、ディレクトリ。チーム名での絞り込み。
- **既定のリポジトリ (段階 2)**: `rcsoccersim/RoboCup2026` のほかに足すものがあるか (2026-11-22 の時点で、rcsoccersim の Organization で名前が RoboCup で始まるのは RoboCup2026 だけ)。

## 4. 段階ごとの設計と実装

段階ごとに、計画したときの設計 (4.N.1) と、実装したこと (4.N.2) を続けて書く。

### 4.1 段階 1: URL から開く

#### 4.1.1 設計

- メニュー File > Open Game Log from URL...: URL を入れるダイアログ。最近の URL を覚えたコンボボックス (設定に保存)。GitHub のファイルのページの URL も受け付ける。
- コマンドライン: 位置引数が `http://` か `https://` で始まれば URL として開く (`rcssmonitor https://…/game.rcg.gz`)。
- ウィンドウへの URL のドロップ (`setAcceptDrops`、`dragEnterEvent`、`dropEvent`)。
- `src/log_url.{h,cpp}` (新規): web 版の `parseLogUrl`、`githubRawUrl`、`githubLfsUrl`、`lfsPointerSize`、`logNameFromUrl` を C++ (QUrl) に移す。純粋な関数にして単体テストする。
- `src/log_downloader.{h,cpp}` (新規): `QNetworkAccessManager` で 1 つの URL をダウンロードする `QObject`。
  - 進捗 (`downloadProgress`)、中止 (`QNetworkReply::abort`)、HTTP の誤り (状態コードと理由)、ネットワークの誤り、TLS の誤り。
  - 最初の応答が LFS のポインタなら、media.githubusercontent.com から読み直す (ポインタの `size` を進捗の全体に使う)。
  - 大きさの上限 (S4)。`Content-Length` が上限を超えれば読む前にやめる。
  - `QSslSocket::supportsSsl()` が偽なら、https の URL で、TLS が使えない理由と対処 (OpenSSL の入れ方) を出す。
  - 書き出しは一時的な名前に書いてから、最後に名前を変える (途中で止めたファイルを再利用しない)。
- `MainWindow`: ダウンロードの間は `QProgressDialog` (中止のボタンつき) を出す。終わったら `openGameLogFile( path )` で開き、ウィンドウの題名にはログの名前 (`logNameFromUrl`) を出す。別のログを開いたり、サーバに接続したりしたら、ダウンロードをやめる。

#### 4.1.2 実装 (2026-11-24)

4.1.1 を、次のように実装した。計画から決めたことも書く。

- `src/log_url.{h,cpp}` (新規。QtCore だけ): 状態を持たない static だけのクラス `LogUrl` (D7)。web 版の `parseLogUrl` を `LogUrl::parse` (`QUrl` の StrictMode。http と https だけ、ホストが要る、ユーザ名とパスワードのある URL は拒む。誤りの理由を返す) に、`githubRawUrl`、`githubLfsUrl`、`lfsPointerSize` をそのままの名前で、`logNameFromUrl` を `LogUrl::name` に移した。足したもの: `LogUrl::isUrl` (コマンドラインとドロップで、URL かローカルのパスかを見分ける)。
- `src/log_cache.{h,cpp}` (新規。QtCore だけ): ディレクトリを持つクラス `LogCache` (D7)。`pathOf` (キャッシュの `DIR/KEY/NAME`。KEY は URL の SHA-1 の先頭 16 桁。NAME はログの名前をファイル名に使える形にしたもの。ファイルの名前がログの名前になるので、窓の題名とコピーの保存にそのまま使える)、`contains`、`size`、`clear`、`defaultDir` (`QStandardPaths::CacheLocation/logs`、`~/.cache/rcssmonitor/logs`)。メインウィンドウが既定の場所の `LogCache` を持ち、ダイアログに渡す。
- 段階 1 の初めの版 (d56fad4) では、これらを `log_url.h` のグローバル関数にしていた。ユーザの指摘で、上の 2 つのクラスに作り直した (D7)。
- `src/log_downloader.{h,cpp}` (新規): `QNetworkAccessManager` で 1 つの URL を落とす `LogDownloader`。
  - 書き出しは `QSaveFile` で行う (計画の「一時的な名前に書いてから名前を変える」を、Qt の仕組みで行う。同じ URL を 2 つの rcssmonitor が同時に落としても混ざらない)。
  - リダイレクトは `NoLessSafeRedirectPolicy` (S2)、最大 10 回。`User-Agent: rcssmonitor/版` (S5)。
  - 大きさの上限 200 MB (S4、D6): `Content-Length` が超えれば本文の前に、なければ読んだ量が超えたときにやめる。LFS のポインタの `size` が超えるときも、実体を読まない。
  - データが 30 秒来なければ時間切れ (`setTransferTimeout`。Qt 5.15 以上)。その旨の文で知らせる。
  - LFS のポインタなら、`reply->url()` (リダイレクトの後の URL) を `githubLfsUrl` で読み替えて読み直し、ポインタの `size` を進捗の全体にする。読み替え先はテストのために差し替えられる (`setLfsResolver`)。
  - 進捗は、本文を読むたびに自分で出す (`QNetworkReply::downloadProgress` は、届くたびには出なかった)。
  - https で TLS が使えなければ (`QSslSocket::supportsSsl()`)、OpenSSL を入れるか http を使うよう知らせる。
  - 失敗は `start()` が戻った後に知らせ、`abort()` や次の `start()` の後には知らせない。
- `src/open_url_dialog.{h,cpp}` (新規): File > Open Game Log from URL のダイアログ。最近の URL (編集できるコンボボックス)、URL でないときの理由 (ダイアログに赤で出し、閉じない)、キャッシュの場所 (ホームは `~`) と大きさ、Clear Cache のボタン。
- `MainWindow`:
  - File メニューに「Open Game Log from URL...」(Ctrl+Shift+O) と「Save a Copy of Game Log...」(Ctrl+Shift+S) を足した。
  - URL は、キャッシュにあればそこから開き、なければ `QProgressDialog` (Cancel つき。大きさが分かれば何 MB 中何 MB かを出す) を出して落とし、落とし終えたら `openGameLogFile( path )` で開く (S1)。失敗は理由を添えてメッセージボックスで知らせる (`--auto-quit-mode` なら終わる)。進み具合のダイアログはモーダルにしない (モーダルな `QProgressDialog` は `setValue()` の中でイベントを処理し、そこでダウンロードが終わってダイアログを閉じ、その後の呼び出しで落ちた)。開くことと失敗の知らせは、`LogDownloader` の呼び出しから抜けた後に行う (`QTimer::singleShot( 0 )`。ログを読むこともメッセージボックスもイベントを処理するため)。別のログを開いたとき、サーバにつないだとき、次の URL を開いたときは、ダウンロードをやめる。
  - コマンドラインの位置引数が http:// か https:// で始まれば URL として開く。
  - ドロップ (D4): 最初の URL がローカルのファイルなら開き、http か https の URL なら落とす。URL のテキストのドロップも受ける。ローカルのファイルは拡張子を問わない (開けなければ、ファイルの選択で開いたときと同じく誤りを出す)。3D 表示は別の窓 (`QOpenGLWindow`) なので、その窓のドラッグとドロップを、メインウィンドウのイベントフィルタで同じ処理に回す。
  - コピーの保存 (D5): 開いているログのファイルを、そのまま (圧縮されていれば圧縮されたまま) 写す。ログを開くと使えるようになり、サーバにつなぐと使えなくなる。キャッシュを消した後でファイルがなければ、その旨を知らせる。
- `Options`: 最近の URL (最大 10。設定の `[GameLog]` の `recent_urls`)。URL を開いたときにすぐ書く (`writeRecentLogUrls()`。終了時には書かない)。
- テストの HOME に、キャッシュの置き場所 (`XDG_CACHE_HOME`) も足した (ユーザのキャッシュに触らない)。

### 4.2 段階 2: GitHub のログの一覧

#### 4.2.1 設計

- メニュー File > Browse Game Logs...: ログの一覧のダイアログ (`src/log_browser_dialog.{h,cpp}`、新規)。
  - 左にリポジトリの一覧 (既定 `rcsoccersim/RoboCup2026`。ユーザが `owner/repo` または `owner/repo@ref` を足し、消せる。設定に保存)。
  - 右にログの木: ディレクトリ (Finals、GroupA…) ごとにまとめ、列は日時、左のチーム、得点、右のチーム、大きさ。チーム名で絞り込む欄。
  - ダブルクリックか「開く」で、段階 1 のダウンロードに渡す。
  - 「再読み込み」で一覧を取り直す。
- `src/github_log_index.{h,cpp}` (新規。実装では、出どころの共通のインタフェース `LogSource` の 1 つにして `github_log_source.{h,cpp}` とした。4.2.2):
  - `GET https://api.github.com/repos/OWNER/REPO/git/trees/REF?recursive=1` (`REF` の既定は `HEAD`)。`Accept: application/vnd.github+json`。
  - 応答の JSON (`QJsonDocument`。QtCore にある) から、`type` が `blob` で名前が `.rcg` か `.rcg.gz` で終わるものを取り出す (パス、大きさ)。`truncated` が真なら、一覧が欠けていることを出す。
  - ファイルの URL は `https://raw.githubusercontent.com/OWNER/REPO/REF/PATH`。
  - 一覧のキャッシュ (S6): `CacheLocation` の下に JSON と取得の時刻を置く。
  - 誤り: 403/429 で `x-ratelimit-remaining: 0` なら、`x-ratelimit-reset` から解除の時刻を出す。404 はリポジトリかブランチがない。
- `src/log_file_name.{h,cpp}` (新規): ファイル名の解釈 (純粋な関数)。
  - `^(\d{12})-(.+)-vs-(.+)\.rcg(\.gz)?$` で日時と左右に分け、左右それぞれを `^(.*?)_(\d+)(?:_(\d+))?$` (チーム名は最短一致) でチーム名、得点、PK の得点に分ける。
  - 例: `FRA-UNIted_0_4` → `FRA-UNIted`、0、4。`RoboTech_Coach_base_0` → `RoboTech_Coach_base`、0。
  - 解けなければ、名前をそのまま出す。

#### 4.2.2 実装 (2026-11-24)

4.2.1 を、次のように実装した。計画から決めたことも書く。

- `src/log_file_name.{h,cpp}` (新規。QtCore だけ): 値のクラス `LogFileName` (D7 にそろえた)。`parse()` で日時、左右のチーム、得点、PK の得点 (なければ -1) を読み、`score()` が「2 - 1」か「0 (4) - 0 (2)」を返す。日時は 12 桁と 14 桁 (秒まで。archive の 2023 年など) を受ける。実在しない日時、チーム名が空のもの、得点のないもの (archive の古いログ) は解けないものとし、一覧には名前をそのまま出す。PK の得点を取るのに `capturedStart()` を使う (`hasCaptured()` は Qt 6.3 からで、Qt 5 にない)。
- `src/log_source.{h,cpp}` (新規): ログの出どころの抽象クラス `LogSource` (`QObject`)。`list( dir, reload )` でディレクトリの下の項目 (`LogSourceEntry`: パス、ディレクトリか、まだ読んでいないディレクトリか、大きさ、URL) を読み、`list()` が戻った後に `listed` か `failed` で知らせる。`noted` は注記 (キャッシュの一覧であることなど)。`abort()` の後は何も知らせない。GitHub は木の全体を一度に返し、archive (段階 3) はディレクトリごとに返す (まだ読んでいないディレクトリは、枝を開いたときに読む)。
- `src/github_log_source.{h,cpp}` (新規): `GitHubLogSource`。
  - リポジトリの指定は `OWNER/REPO`、`OWNER/REPO@REF` (REF に `/` を含んでよい)、`https://github.com/OWNER/REPO` (`.git` や `/tree/REF` のついたもの、スキームのないものも) を受ける (`parseRepository`)。表示は `OWNER/REPO` か `OWNER/REPO@REF` (`repositoryText`)。
  - Git Trees API を 1 回呼び、`blob` で名前がゲームログ (`.rcg`、`.rcg.gz`) のものだけを取る (`parseTree`)。ファイルの URL は `https://raw.githubusercontent.com/OWNER/REPO/REF/PATH` (段階 1 で、LFS のファイルなら実体を読む)。
  - キャッシュ (S6): 応答の JSON を `~/.cache/rcssmonitor/github/OWNER/REPO/REF.json` に `QSaveFile` で書き、ファイルの時刻を取得の時刻とする。1 時間 (`CACHE_SECONDS`) の間はキャッシュを使い、その旨と時刻を注記する。Reload は必ず取り直す。
  - GitHub を読めなかったとき (制限、404、時間切れ、ネットワーク) は、キャッシュがあれば古くても出し、理由と一覧の時刻を注記する。なければ失敗を知らせる。
  - 制限 (403 か 429 で `x-ratelimit-remaining: 0`): 「60 回/時が、何時まで使い切られている」と出す。404: リポジトリが公開されていないか、ブランチがない。時間切れは 30 秒 (Qt 6.10 の `TimeoutError` と、それより前の `OperationCanceledError` の両方)。
  - `truncated` が真なら、一覧が一部であることを注記する。
  - `User-Agent: rcssmonitor/版` (S5)。API と raw の場所は、テストのために差し替えられる (`setApiBase`、`setRawBase`)。
- `src/log_browser_dialog.{h,cpp}` (新規): File > Browse Game Logs のダイアログ (D9、D10)。
  - 左に出どころの一覧と Add... (`QInputDialog` でリポジトリを入れる。誤りはメッセージボックス)、Remove (ユーザが足したものだけ)。右に、チーム名の欄 (Team:)、Reload、ログの木、状態の行。下に Open と Close。
  - 木はディレクトリごとにまとめ、列は Date、Left、Score、Right、Size。並べ替えは、日時を `yyyyMMddHHmmss` で、大きさを数で比べ、どちらの向きでもディレクトリを先に出す。解けない名前のログは、Date の列に名前を出す。最上位がディレクトリ 1 つ (GitHub の `logs`) なら開いておく (その中も 1 つなら続けて)。
  - 絞り込みは、左右のチーム名 (大文字と小文字を区別しない)、または解けない名前のログの名前で行い、合うログのあるディレクトリを開く。まだ読んでいないディレクトリは隠さない (中に合うログがあるかもしれない)。
  - 状態の行は「N game logs.」(絞り込み中は「M of N game logs.」) と出どころの注記。ログがなく注記があるとき (読んでいる間、失敗) は、注記だけを出す。失敗は赤で出す。複数形は自分で書く (翻訳ファイルがないので、`%n` の `(s)` がそのまま出るため)。
  - 出どころは、選ばれたときに初めて読む (ダイアログを作ったときは、最初の出どころだけ)。ほかの出どころを選んで戻っても、読み直さない。
  - ダブルクリック (Enter) か Open でログの URL を `openRequested` で知らせ、ダイアログは閉じない (D10)。Open は既定のボタンにしない。既定のボタンにすると、木の中の Enter で `itemActivated` と既定のボタンの両方が働き、同じログを 2 回開いた (`QDialogButtonBox` は表示のときに最初の AcceptRole のボタンを既定にするので、Open は ActionRole にした)。
- `MainWindow`: File メニューの Open Game Log from URL の次に「Browse Game Logs...」(Ctrl+Shift+B) を足した。ダイアログは初めて出すときに作り、既定のリポジトリ (`GitHubLogSource::DEFAULT_REPOSITORIES`、消せない) と、設定に保存したリポジトリ (消せる) を足す。`openRequested` は `openGameLogUrl()` に、`repositoriesChanged` は設定に渡し、すぐ書く。
- `Options`: 足したリポジトリ (設定の `[GameLog]` の `github_repositories`。`writeLogRepositories()`)。
- 実際の GitHub で確かめた (2026-11-24): RoboCup2026 の一覧は 144 試合、1 回の要求で 0.7 秒。2 回目はキャッシュから 4 ms。一覧から Finals の試合 (4.6 MB) を開けた。
- 段階 3 で、出どころの扱い (既定の出どころ、Remove、Add...、設定) を D13 に合わせて変えた (4.3.2)。

### 4.3 段階 3: archive.robocup.info

#### 4.3.1 設計

- 2026-11-24 に、サイトにつながるようになった (§2.1)。段階 2 の後に、このブランチで作る (D11)。
- `src/archive_log_source.{h,cpp}` (新規): 段階 2 の `LogSource` の 1 つ、`ArchiveLogSource`。h5ai が一覧を出すディレクトリの URL (既定は `https://archive.robocup.info/Soccer/Simulation/2D/logs/`、D11) を根にする。
  - 一覧は h5ai の JSON の API (`POST /`、`action=get&items[href]=DIR&items[what]=1`) で、ディレクトリごとに取る。深く大きいので、木の枝を開いたときに、そのディレクトリだけを読む。応答には、そのディレクトリの直下のほかに、根までの各階層の兄弟も入る (2026-11-24 に確かめた) ので、直下のものだけを取る。ディレクトリの `href` は `/` で終わる。ファイルには `size` (バイト) が付く。
  - 直下のディレクトリは「まだ読んでいない」ディレクトリとして返す。ファイルは `.rcg` と `.rcg.gz` だけ (`.rcl.gz` や `.log.gz` は出さない)。ログは試合ごとの `.rcg.gz` で、まとめられていない (tar の展開は要らない)。ファイルの URL はサーバの `href` から作る。
  - 一覧はディレクトリごとに応答の JSON をキャッシュ (`~/.cache/rcssmonitor/archive/`) し、1 日 (D12) の間は使う。読めないときは、古くてもキャッシュを注記つきで出す (GitHub と同じ)。Reload は根を取り直し、その後に開いたディレクトリも、Reload より前のキャッシュを使わずに読む。
  - 1 つの出どころで、複数のディレクトリを同時に読める (枝を続けて開いたとき)。
- 出どころの一覧 (D13): 設定には出どころの一覧を、利用者が入れる形の文字列で保存する (`[GameLog]` の `log_sources`。GitHub は `OWNER/REPO[@REF]`、archive は URL)。設定になければ既定の一覧 (`Options::DEFAULT_LOG_SOURCES`: `rcsoccersim/RoboCup2026` と archive)。段階 2 の `github_repositories` は、公開前なので置き換える。
  - Remove はどの出どころも消せる。
  - Add... は、GitHub のリポジトリ (`OWNER/REPO`、`OWNER/REPO@REF`、URL) と、h5ai のディレクトリの URL (archive の年の下なども) を受ける。入れる欄は編集できるコンボボックスにし、一覧にない既定の出どころを候補に出す (消した既定の出どころを選び直せる)。
  - 文字列から出どころを作るのはダイアログ (`LogBrowserDialog::createSource`)。`LogSource` に、出どころを作り直す文字列 (`text()`) を足す。

#### 4.3.2 実装 (2026-11-24)

4.3.1 を、次のように実装した。計画から決めたことも書く。

- `src/archive_log_source.{h,cpp}` (新規): `ArchiveLogSource`。
  - URL の解釈 (`parseUrl`): http か https でホストがあり、ユーザ名とパスワードがなく、github.com でないもの (GitHub はリポジトリで足す)。パスの終わりに `/` を足し、クエリとフラグメントは捨てる。
  - 応答の解釈 (`parseItems`): `href` をデコードして、要求したディレクトリの直下のものだけを取る。ディレクトリは「まだ読んでいない」ものとし、ファイルはゲームログだけ。ファイルの URL は `href` (エンコードされたまま) をディレクトリの URL に対して解決する。JSON でないもの (h5ai のないサーバのページなど) は誤りとする。
  - 要求は、そのディレクトリの URL への `POST` (2026-11-24 に、archive がサーバの `/` でなくディレクトリへの `POST` にも答えることを確かめた。h5ai がサイトの一部だけにあるサーバでも使える)。本文の `items[href]` はディレクトリのエンコードされたパス (をさらにフォームのためにエンコードしたもの)。`User-Agent: rcssmonitor/版`。30 秒で時間切れ。
  - キャッシュ: ディレクトリの URL の SHA-1 の先頭 16 桁を名前に、`~/.cache/rcssmonitor/archive/HOST/` に置く。1 日 (`CACHE_SECONDS`、D12) の間使う。Reload (根の読み直し) の後は、その後にサーバから読んだディレクトリのキャッシュだけを使う。初めはファイルの時刻と Reload の時刻を比べたが、同じミリ秒に入ると古いキャッシュを使ったので、読んだディレクトリを覚える形にした。
  - 1 つのディレクトリの要求は同時に 1 つ (同じディレクトリをまた読むときは、前の要求をやめる)。別のディレクトリは同時に読める。
  - 誤り: 404 (ディレクトリがない)、そのほかの HTTP の誤り、時間切れ (30 秒)、h5ai の応答でない。キャッシュがあれば、古くても注記つきで出す。
- 出どころ (D13):
  - `LogSource::text()` (出どころを作り直す文字列) を足した。GitHub は `OWNER/REPO[@REF]`、archive は URL (エンコードした形)。
  - `Options::DEFAULT_LOG_SOURCES` (`rcsoccersim/RoboCup2026` と archive の URL) を既定の一覧とし、設定の `[GameLog]` の `log_sources` に一覧を保存する (`logSources()`、`setLogSources()`、`writeLogSources()`)。一覧が空のときは空の文字列を書く (`QSettings` は空のリストを読み戻せず、既定に戻ってしまうため)。`GitHubLogSource::DEFAULT_REPOSITORIES` と `github_repositories` はなくした。
  - `LogBrowserDialog`: `createSource()` (文字列から出どころを作る。GitHub のリポジトリとして読めればそれ、http か https なら h5ai のディレクトリ)、`setSources()` (設定の一覧。出どころにならない文字列は飛ばす)、`addSource( text, error )` (同じものは足さない)、`sourceTexts()`、`missingDefaultSources()`、シグナル `sourcesChanged`。Remove はどの出どころも消せる。Add... は編集できるコンボボックスで、一覧にない既定の出どころを候補に出す。
  - `MainWindow`: ダイアログに `setSources( Options::logSources() )` を渡し、`sourcesChanged` で設定を書く。
- ダイアログの手直し: まだ読んでいないディレクトリしかないとき (archive の根など) は、状態の行を「Open a directory to list its game logs.」とする。出どころの一覧では、長い名前 (archive の URL) を中央で省略し、横のスクロールバーを出さない (全体はツールチップに出る)。左の幅を 240 にした。
- テストで見つけて直したこと: 出どころを消すとき、内部の一覧から先に消してから `takeItem()` していたので、`takeItem()` の中の選択の変更で、ずれた番号の出どころを読んで落ちた (段階 2 からの潜在的な誤り。既定の出どころを消せるようにして表に出た)。一覧の項目を先に取り除き、シグナルを止めて選び直してから出す形にした。
- テストの環境: Qt5 の plastique のスタイルのプラグイン (`qt5-style-plugins`) が入っていると、`test_ui_color_scheme` の「知らないスタイルの名前」(plastique) が知られたスタイルになって失敗した。その環境では、どのスタイルにもない名前を使うようにした。
- 実際の archive で確かめた (2026-11-24): 根の一覧は 1.9 秒、各ディレクトリは約 1 秒。RoboCup の下に 19 年、2023 年の下に 6 つ、Finals に 25 試合。Finals の試合 (4.6 MB) を一覧から開けた。2 回目はキャッシュから 50 ms 以内。

### 4.4 段階 4: ログの一覧のフィルタ (D14)

#### 4.4.1 設計

- `src/log_filter.{h,cpp}` (新規。QtCore だけ): 値のクラス `LogFilter`。チーム名 (`team`)、その側 (`Side`: どちらでも・左・右)、相手 (`opponent`)、結果 (`Result`: 問わない・勝ち・引き分け・負け)、日付の範囲 (`from`、`to`。無効な日付は限りなし。両端を含む)。`matches( LogFileName, ファイル名 )` で判定する。
  - チーム名は部分一致で、大文字と小文字を区別しない (段階 2 と同じ)。
  - Side が「どちらでも」なら、左右どちらの向きで合ってもよい。Team が左 (右) に合い、vs が反対の側に合い、結果は Team の側から見る。Team が空なら、その側はどのチームでもよい。
  - 結果: 得点で決め、同点で PK 戦があれば PK の得点で決める。PK 戦のない同点は引き分け。
  - 名前の解けないログ: Team の文字列がファイル名にあれば合う (段階 2 と同じ)。Team のほかの条件 (Side、vs、Result、日付) があれば合わない。
- ダイアログ: 1 行目に Team、Side、vs、Result。2 行目に From と To (チェックで有効にする日付。カレンダーで選べる。初めの値は、出どころで一覧にしたログの最も古い日と新しい日)、Clear (すべて戻す)、Reload。条件が変わるたびに木に当てはめる (まだ読んでいないディレクトリは隠さない。段階 2 と同じ)。`setFilter( LogFilter )` と `filter()` を公開する (テストのため)。

#### 4.4.2 実装 (2026-11-24)

4.4.1 を、次のように実装した。計画から決めたことも書く。

- `src/log_filter.{h,cpp}` (新規): `LogFilter`。`matches()` は、日付 (ログの日時の日。両端を含む) を見てから、Side が許す向き (どちらでも、左、右) のそれぞれで、Team と vs (部分一致、大文字と小文字を区別しない) と Result を見る。結果は static の `resultOf( 得点, PK, 相手の得点, 相手の PK )`: 得点が違えばそれで、同点で PK 戦があり PK の得点が違えばそれで、ほかは引き分け。Team が空なら、その側のどのチームでもよい (Team なしで Side=左、Result=勝ち なら「左が勝った試合」)。
- `LogBrowserDialog`: 段階 2 のチームの欄 (`filter`) を、Team (`team`)、Side (`side`)、vs (`opponent`)、Result (`result`)、From と To (`from_check`、`from`、`to_check`、`to`)、Clear (`clear_filter`) に置き換えた。どの欄が変わっても `applyFilter()` で木に当てはめる。`setFilter( LogFilter )` は欄のシグナルを止めて値を入れ、1 回だけ当てはめる。木のログの項目には、ファイル名を持たせ (`NAME_ROLE`)、当てはめるときに `LogFileName` で読む。
  - 日付の欄は、チェックで有効にする `QDateEdit` (カレンダーつき、`yyyy-MM-dd`)。チェックしていない欄の日付は、木にあるログの最も古い日と新しい日に合わせる (一覧を表示するたびと、Clear のとき)。
  - 段階 2 の公開スロット `setFilter( QString )` はなくした。
- 実際の RoboCup2026 の一覧 (144 試合) で確かめた: HELIOS の 7 月 4 日からの勝ちが 6 試合 (PK 戦の勝ちを含む)、左の FRA-UNIted と NexusPrime の対戦が 2 試合。

### 4.5 段階 5: Web サーバのファイルの一覧 (D15)

#### 4.5.1 設計

- `ArchiveLogSource` で、h5ai とただの一覧の両方を読む (クラスは分けない。どちらも Web サーバのディレクトリで、URL の扱い、キャッシュ、ディレクトリごとに読むこと、失敗のときの扱いが同じため)。一覧の種類 `Listing` (まだわからない、h5ai、リンクのページ) を出どころごとに持つ。
- 見分け方: 種類がわからないうちは、h5ai の API (POST) を送る。h5ai の答えなら h5ai とする。サーバが HTTP で答えたが h5ai の答えでない (404、405、501 などの誤り、JSON でない 200) なら、同じ URL を GET してページとして読む。つながらない、時間切れなどのときは、GET せずに失敗とする。わかった種類は覚え、その後のディレクトリは 1 回の要求で読む。Reload (根) で種類を忘れ、見分け直す。2026-11-24 に、例の Apache のサーバが POST に 404 を返すことを確かめた。
- ページの読み方 (`parseIndex`):
  - `<a href>` のうち、そのディレクトリの直下を指すものだけを取る。同じスキーム、ホスト、ポートで、問い合わせ (`?C=N;O=D` など) と `#` のないもの。`/` で終わるものはディレクトリ。
  - 親のディレクトリ、並べ替えのリンク、ほかのサイトへのリンクは取らない。同じリンクは 1 回だけ。
  - `href` の文字参照 (`&amp;` など) を戻してから、ディレクトリの URL に対して解く (相対、`/` からの絶対、完全な URL のどれも)。ファイルは `.rcg` と `.rcg.gz` だけ。
  - 大きさ: リンクの後ろの文 (次のリンク、改行、表の行の前まで) から、最後の大きさらしい語 (数と、K、M、G、T、KB、MiB などの単位。単位は 1024 倍) を取る。Apache は丸めた値 (`5.0M`)、nginx は既定でバイト数、h5ai のページは `5123 KB`、Python の http.server は大きさなし (-1)。丸めた値は近似として扱う (列の表示は小数 1 桁の MB なので、見え方は同じ)。
  - HTML らしくない応答 (`<a`、`<html` などがない) は誤りとする。
- キャッシュ: ページは `.html` として、h5ai の応答 (`.json`) と分けて置く。種類がわからないうちにキャッシュがあれば、その種類とする。期間は 1 日 (D12) で同じ。
- 文: ダイアログ (Add... と出どころの説明)、README、NEWS、ChangeLog の「h5ai が出す一覧」を、「Web サーバのファイルの一覧 (h5ai、または Apache などのリンクのページ)」に直す。
- 例のサーバは既定に入れない (D15)。テストのデータは、例のサーバのページの形を写し、ホスト名とパスを変えたものにする。

#### 4.5.2 実装 (2026-11-24)

4.5.1 を、次のように実装した。計画から決めたことも書く。

- `ArchiveLogSource` (`archive_log_source.{h,cpp}`):
  - 一覧の種類 `Listing` (`UNKNOWN_LISTING`、`H5AI_LISTING`、`INDEX_LISTING`) と `listing()` を足した。要求ごとに、ディレクトリと種類を覚える (`Request`)。
  - `request( dir, listing )`: h5ai は POST (`Accept: application/json`)、ページは GET (`Accept: text/html`)。どちらも `User-Agent: rcssmonitor/VERSION`、30 秒の時間切れ、`NoLessSafeRedirectPolicy`。
  - 応答の扱い: h5ai の要求が失敗するか h5ai の答えでなく、種類がまだわからず、サーバが HTTP で答えていれば (状態コードがあれば)、同じディレクトリを GET する。答えが読めたら、その種類を覚える。
  - `parseIndex()`: 4.5.1 のとおり。リンクは `<a ... href=...>` から取る (二重引用符、一重引用符、引用符なし、大文字のどれも。`data-href` などは取らない)。同じファイルへのリンクが 2 つあれば (Apache の `IconsAreLinks`)、大きさのわかる方を使う。
  - `parseSize()`: 日付や時刻の一部でない数の語のうち、最後のものを取る。K、M、G、T (B、iB がついても) は 1024 倍。`5 X` のように単位でない語が続くときは、数だけを大きさ (バイト) とする。
  - 文字参照は `&amp;`、`&lt;`、`&gt;`、`&quot;`、`&apos;`、`&nbsp;` (空白にする) と数値の参照を戻す。
  - キャッシュ: `cachePath( dir, listing )` は、h5ai が `.json`、ページが `.html`。`cachedListing()` は、種類がわかっていればその種類のファイルを、わからなければ新しい方を使う。
  - 出どころの説明 (`description()`) を、「Web サーバが出す一覧 (h5ai、または Apache などのリンクのページ)」にした。
- `LogBrowserDialog`: Add... のツールチップと入力のダイアログ、出どころでない文字列のときの文を直した。
- `test/http_test_server.h`: メソッドごとの応答 (`route( method, path, response )`) と、メソッドごとの数 (`requests( method, path )`)、誤りの応答 (`error()`) を足した。
- テストのデータ:
  - `test/data/index_apache_2025.html` と `index_apache_finals.html`: 例のサーバのページ。ホスト名を example.org に、パスを `/logs/` に変え、Finals は 9 試合のうち 4 試合を残した。
  - `h5ai_finals.html`: archive の Finals のページ。4 試合を残した。
  - nginx、Apache の整形済みの形、Python の http.server (3.12 で実際に出したもの) のページは、テストの中に書いた。
- 確かめたこと (2026-11-24): 例のサーバ (Apache) を出どころに足すと、根を 55 ms (POST の 404 と GET) で読み、RoboCup2025 (13 のディレクトリ) と Finals (9 試合。大きさは 5.0 MB など) を、それぞれ 50 ms ほどで読んだ。1 試合 (4.2 MB) を一覧から開けた。archive は h5ai と見分け、2023 年の Finals (25 試合) まで読めた。

## 5. 段階

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | URL から開く (4.1)。§3.3 の段階 1 の項目を決める | 単体テストと CI が通る。ユーザが実際の GitHub の URL (ファイルのページ、raw、LFS のファイル) と、ほかのサーバの URL で開けることを確かめる |
| 2 | GitHub のログの一覧 (4.2) | 単体テストと CI が通る。ユーザが一覧から開けることと、制限に当たったときの表示を確かめる |
| 3 | archive の一覧 (4.3) | 単体テストと CI が通る。ユーザが archive の一覧から開けることを確かめる |
| 4 | ログの一覧のフィルタ (4.4、D14) | 単体テストと CI が通る。ユーザがフィルタで試合を絞り込めることを確かめる |
| 5 | Web サーバのファイルの一覧 (4.5、D15) | 単体テストと CI が通る。ユーザが Apache の例のサーバの一覧から開けることを確かめる |

## 6. テスト

- `test_log_url`: URL の解釈 (web 版の `fetch-log.test.ts` を移す)。GitHub の blob、raw、raw.githubusercontent.com、ほかのホスト、相対の URL、`ftp:` などの拒否、ユーザ名のある URL の拒否、名前の取り出し、LFS のポインタの判定。
- `test_log_downloader`: テストの中で `QTcpServer` を使った小さな HTTP サーバを立て、成功、リダイレクト (http → http、https → http は追わない)、404、途中での中止、大きさの上限、LFS のポインタ → 実体、を確かめる。CI では外のネットワークを使わない。
- `test_github_log_source` (計画では `test_github_log_index`): `test/data/github_tree.json` (RoboCup2026 の木の一部。ログ 21、`.rcl.gz`、README など) の解釈、リポジトリの指定の解釈、テストの HTTP サーバからの取得、キャッシュ (1 時間の間は要求しない、Reload、古いキャッシュ)、制限の応答 (キャッシュがないとき、古いキャッシュがあるとき)、404、`truncated`、`abort()`。
- `test_log_browser_dialog`: テストの中の出どころによる木 (列、ディレクトリを先に、まだ読んでいないディレクトリを開いたときに読む、失敗したら次に開いたときに読み直す)、絞り込み、並べ替え (大きさを数で)、Open と Enter (1 回だけ開く)、失敗と Reload と注記、出どころの切り替え、リポジトリを足すことと消すこと (テストの HTTP サーバで)、メインウィンドウの File > Browse Game Logs (既定と保存したリポジトリ、モードレス、一覧からダウンロードして開く、足したリポジトリが設定に入る)。
- `test_archive_log_source` (段階 3): `test/data/h5ai_2023.json` と `h5ai_finals.json` (archive の実際の応答。Finals は 4 試合に縮めた) の解釈 (直下だけ、ログだけ、大きさと URL)、エンコードされた名前、h5ai でない応答、URL の解釈、テストの HTTP サーバへの POST (本文)、キャッシュ (1 日、Reload の後)、複数のディレクトリを同時に、404、HTTP の誤り、古いキャッシュ、`abort()`。
- `test_log_browser_dialog` (段階 3 で足したもの): 出どころを足すことと消すこと (GitHub、h5ai のディレクトリ、同じもの、出どころでないもの、github.com のファイル、Add... の候補の既定の出どころ、最初と最後を消したときに選ばれるもの、全部消す)、h5ai のディレクトリの木 (開いたときに読む、Reload)、メインウィンドウ (設定の出どころ、出どころでない文字列は飛ばす、既定のものも消せて設定に書かれる、空の一覧は空の文字列として書かれる)。
- `test_log_filter` (段階 4): 7 つの名前 (左右の勝ち、負け、引き分け、PK 戦の勝ちと負け、2023 年、解けない名前) に対する、チーム、側、相手、結果、日付 (両端、逆の範囲) の組み合わせ。`resultOf()`、`isEmpty()`。
- `test_log_browser_dialog` (段階 4 で直したもの): フィルタの欄 (Team、Side、vs、Result、From と To、Clear、`setFilter()` と `filter()`)、日付の欄の初めの値と、後から読んだディレクトリに合わせて変わること。
- `test_archive_log_source` (段階 5): ページの読み方 (Apache の表の形と整形済みの形、nginx、Python の http.server、h5ai のページ)、取らないリンク (親、並べ替え、ほかのホスト、外のディレクトリ、同じもの、ログでないもの)、大きさの形、HTML でない応答、見分け (POST が 404 なら GET、h5ai なら GET しない、2 つ目のディレクトリは GET だけ、つながらないときは GET しない、Reload で見分け直す)、`.html` のキャッシュ。
- `test_log_browser_dialog` (段階 5): リンクのページの出どころの木 (開いたときに読む、大きさ)。
- `test_log_file_name`: ファイル名の解釈 (PK、チーム名の `-` と `_`、解けない名前)。
- 壊れたファイル (gzip でない、途中で切れた、rcg でない) をダウンロードして開いても落ちない。

## 7. 変更するファイル (見込み)

| ファイル | 内容 |
|---|---|
| `src/log_url.{h,cpp}`、`src/log_cache.{h,cpp}`、`src/log_downloader.{h,cpp}`、`src/open_url_dialog.{h,cpp}` (新規) | 段階 1 |
| `src/log_source.{h,cpp}`、`src/github_log_source.{h,cpp}` (計画では `github_log_index`)、`src/log_file_name.{h,cpp}`、`src/log_browser_dialog.{h,cpp}` (新規) | 段階 2 |
| `src/archive_log_source.{h,cpp}` (新規) | 段階 3 |
| `src/log_filter.{h,cpp}` (新規) | 段階 4 |
| `src/archive_log_source.{h,cpp}`、`test/http_test_server.h` | 段階 5 (リンクのページ、テストのサーバのメソッドごとの応答) |
| `src/main_window.{h,cpp}` | メニュー、ドロップ、ダウンロードと開くことのつなぎ |
| `src/options.{h,cpp}` | 最近の URL、リポジトリの一覧、キャッシュの設定、コマンドライン |
| `src/CMakeLists.txt`、`src/Makefile.am` | ソース (autotools の moc の一覧は手で書く) |
| `test/` | §6 |
| README、NEWS、`docs/build.md` (TLS の実行時の要件) | 文書 |

## 8. 対象外

- GitHub のトークンによる認証 (上限を 5000 回/時に上げられるが、トークンの保存が要る)。
- 非公開のリポジトリ。
- ダウンロードしながらの再生 (ストリーミング)。
- rcl (コマンドのログ) のダウンロード。

## 9. 記録

### 2026-11-22: 計画の作成

- 総合の計画 (2026-11-22-00_v20-features.md) と一緒に作った。ユーザの決定 D1、D2 を受けた。
- §2.1 の外部のサイトの状態を、この日に curl と GitHub の API で確かめた。

### 2026-11-24: 段階 1 の開始

- 審判の笛 (F4) を取り込んだ develop (6b3b4f8) から、ユーザが `feature/remote-logs` を作った。
- 段階の初めにユーザが決めた: D3 (キャッシュに置く)、D4 (URL とローカルのファイルのドロップ)、D5 (別名で保存)、D6 (S1〜S7 は案のとおり。大きさの上限は 200 MB)。
- 移植の元 (rcssmonitor-web の `src/io/fetch-log.ts`、`test/unit/fetch-log.test.ts`。8c2b375) は、手元の `../rcssmonitor-web` にある。

### 2026-11-24: 段階 1 の実装

- 段階 1 を実装した (4.1.2)。テスト: `test_log_url` (web 版の `fetch-log.test.ts` を移したもの。コマンドラインの見分け、キャッシュの場所と大きさと消去)、`test_log_downloader` (テストの中の小さな HTTP サーバ `test/http_test_server.h` で、成功と進捗、置き換え、リダイレクト、404、つながらない、中止、次の開始、大きさの上限 (長さで、読みながら)、LFS (実体、上限、GitHub 以外)、時間切れ、書けない場所)、`test_remote_log` (メインウィンドウで: ドロップの中身、ファイルのドロップ、URL からの読み込みとキャッシュの再利用、コマンドラインの URL、取り消し、失敗の知らせ、別名で保存、ダイアログ、最近の URL)。
- 確かめたこと (Ubuntu 24.04):
  - Qt 6.4.2、Qt 5.15.13 (システムの Qt5)、Qt6 の笛なしの 3 つの CMake のビルドで警告はなく、`ctest -j8` をそれぞれ 3 回走らせて、64 個がすべて通った。autotools (Qt5) のビルドも警告なしで通った。
  - 本物の GitHub から (公開のリポジトリ、User-Agent だけを送る): RoboCup2026 のログ (4.8 MB) を、ファイルのページの URL (Qt6) と raw のリンク (Qt5) から落とせて、手元の同じログと中身が同じだった (https、TLS も使えた)。
  - Xvfb の下で 3D 表示を出し、3D 表示の窓にドロップを送って、ログが開いた (オフスクリーンのテストでは 3D 表示を作れないので、ctest には入れていない)。
  - offscreen で、File メニューと URL のダイアログを画像に書き出して見た。キャッシュの場所の文が長いと最後の行が切れたので、ダイアログが中身に合わせて広がるようにし、ホームを `~` で示すようにした。
- 文書: README に「Opening a game log from a URL」の節、`docs/build.md` に OpenSSL (実行時) の依存と Notes、NEWS と ChangeLog に項目を足した。
- この後: ユーザが、実際の GitHub の URL (ファイルのページ、raw、LFS のファイル) と、ほかのサーバの URL で開けること、ドロップ (2D と 3D)、別名で保存、キャッシュを確かめる (段階 1 の完了条件)。その後、コミットとプッシュ、CI。

### 2026-11-24: 段階 1 の見直し (ユーザが確かめて)

- ユーザが確かめた: 例の URL を Open すると Segmentation Fault で落ちた。起動し直して同じ URL (キャッシュにある) は開けた。Clear Cache の後はまた落ちた。ファイルマネージャとブラウザからのドロップは動くが、ブラウザからのドロップも、初めてのダウンロードでは落ちた。Save Game Log As で保存できた。名前は、保存ではなくコピーなので、コピーと書くほうがよいのではないか。
- 原因: 進み具合のダイアログをモーダル (`Qt::WindowModal`) にしていた。モーダルな `QProgressDialog` は `setValue()` の中でイベントを処理する。そこでダウンロードの終わりが届くと、ダイアログを閉じて (`M_download_dialog` を空にして) ログを開き、`setValue()` から戻った後の `setLabelText()` が空のポインタを使って落ちた。キャッシュから開くときは進み具合を出さないので落ちなかった。テストでは、ログが小さく途中の進み具合が出なかったので見つからなかった。ログを 2 回に分けて返すテスト (`openUrlInParts`) で再現した (3 回とも Segmentation Fault)。
- 直したこと: ダイアログをモーダルにしない。進み具合の文を先に、`setValue()` を最後にし、ダイアログを `QPointer` で見張る。落とし終えたログを開くことと失敗の知らせは、`LogDownloader` の呼び出しから抜けた後に行う (4.1.2)。新しいテストは、直す前は落ち、直した後は通った。
- 名前: ユーザが「Save a Copy of Game Log...」に決めた (D5)。メニュー、関数 (`saveGameLogCopy`)、メッセージ、テスト、README、NEWS、ChangeLog を直した。
- 確かめたこと: 3 つの CMake のビルドで警告はなく、`ctest -j8` をそれぞれ 3 回走らせて、64 個がすべて通った。autotools (Qt5) のビルドも警告なしで通った。
- この後: ユーザがもう一度確かめる (段階 1 の完了条件)。その後、コミットとプッシュ、CI。

### 2026-11-24: 設計の見直しの決定

- ユーザが、web 版から移した関数がグローバル関数になっていることを、C++ のコードとして違和感があると指摘し、クラスにできるか (`LogDownloader` の static でもよいか) を尋ねた。関数を役割と使う場所で分け、`LogUrl` (URL の解釈) と `LogCache` (キャッシュ) の 2 つのクラスを勧めた。ユーザが D7、D8 を決めた。
- コミットの順 (ユーザが決めた): 今の状態 (落ちる不具合を直し、テストがすべて通る) をいったんコミットしてプッシュし、作り直しは次のコミットにする。

### 2026-11-24: 設計の見直し (D7)

- 段階 1 の初めの版をコミット d56fad4 としてプッシュした。
- URL の関数を、static だけのクラス `LogUrl` (`log_url.{h,cpp}`) と、ディレクトリを持つクラス `LogCache` (`log_cache.{h,cpp}`、新規) に作り直した (4.1.2)。メインウィンドウは `LogCache` をメンバに持ち (`gameLogCache()`)、ダイアログに渡す。`MainWindow::gameLogCacheDir()` はなくした。テストは `test_log_url` (`LogUrl`) と、新しい `test_log_cache` (場所、`pathOf`、`contains`、大きさと消去) に分けた。振る舞いは変えていない。
- 確かめたこと: 3 つの CMake のビルドで警告はなく、`ctest -j8` をそれぞれ 3 回走らせて、65 個がすべて通った。autotools (Qt5) は、笛ありと `--disable-sound` の両方でビルドが通った (警告なし)。
- ユーザが、作り直した版で、初めて開くときに落ちる問題が直ったことを確かめた。

### 2026-11-24: 笛の規則のクラス (D8)

- 1 つ目のコミット ce0870e (D7) の後、審判の笛の規則 (`whistle_rules.h` のグローバル関数) を、static だけのクラス `WhistleRules` にした (`whistleFor` → `WhistleRules::whistle`、`isWhistleStopMode` → `isStopMode`、`strongerWhistle` → `stronger`、`whistleAtFirstFrame` → `atFirstFrame`)。規則は変えていない。総合の計画書の C.3.4 の名前と §6 の記録も直した。
- この後: プッシュと CI。その後、段階 2 (GitHub のログの一覧) を始める前にユーザに確かめる。

### 2026-11-24: CI の Qt 6.10 での時間切れ

- d56fad4 の CI で、CMake の Qt6 と distcheck (Qt6) の 2 つのジョブが失敗した。`test_log_downloader` の `timeout()` だけで、Qt5、Qt6 (Ubuntu 22.04、Qt 6.2)、autotools は通った。CI の Qt6 は Qt 6.10.2 (Ubuntu 26.04)。転送の時間切れを、手元の Qt 6.4 と Qt 5.15 は `OperationCanceledError` (Operation canceled) で知らせるが、Qt 6.10 は `TimeoutError` (Operation timed out) で知らせるので、`LogDownloader` が時間切れと見分けられず、「No data came for ... seconds.」にならなかった。
- 直したこと: `TimeoutError` も時間切れとして扱う (`LogDownloader::describe()`)。手元の Qt6 と Qt5 でテストが通った。Qt 6.10 は CI で確かめる。

### 2026-11-24: CI の Ubuntu 22.04 のジョブを 24.04 に置き換える

- ユーザの求めで、CI の Ubuntu 22.04 のジョブ (対応する一番古い Qt として Qt 6.2 を確かめていた) をなくす。なくすと CI の Qt6 は Ubuntu 26.04 の Qt 6.10 だけになるので、24.04 のコンテナに置き換える案を出し、ユーザが置き換えを選んだ (ジョブの名前は「CMake, Qt6 (Ubuntu 24.04)」。パッケージは 24.04 のもの)。ユーザが、Qt 6 の最小の版を 6.4 (Ubuntu 24.04。手元で確かめている一番古い Qt6) に上げること、段階 2 の前にこのブランチの別のコミットにすることを決めた (総合の計画書の U20)。`CMakeLists.txt` の `QT_MIN_VERSION`、README と `docs/build.md` の版と Ubuntu 22.04 の行、NEWS を直した。手元の Qt 6.4.2 と Qt 5.15.13 で CMake の構成が通った。

### 2026-11-24: 段階 2 の開始

- 段階 1 の CI (26b4935) で、5 つのジョブがすべて通った (新しい「CMake, Qt6 (Ubuntu 24.04)」は Qt 6.4.2 でテスト 65 個)。ユーザの指示で段階 2 を始めた。
- GitHub と archive を確かめ直した (§2.1)。archive.robocup.info がつながるようになっていた。
- 段階の初めにユーザが決めた: D9 (ディレクトリごとの木)、D10 (モードレスのダイアログ)、D11 (既定の出どころは RoboCup2026 と archive の 2D のログ全部。archive は段階 2 の後、このブランチで)。4.3 を書き直した。

### 2026-11-24: 段階 2 の実装

- 4.2.2 のとおり実装した。テスト `log_file_name`、`github_log_source`、`log_browser_dialog` を足した。
- テストで見つけて直したこと: 木の中の Enter で同じログを 2 回開いた (Open を既定のボタンにしない)。絞り込みでまだ読んでいないディレクトリが隠れた。状態の行の複数形が「log(s)」と出た。`setFilter()` を呼んでも絞り込みの欄が変わらなかった。Qt 5 に `QRegularExpressionMatch::hasCaptured()` がない。
- Qt 6 (6.4.2)、Qt 5 (5.15.13)、Qt Multimedia なしの CMake のビルドで、テスト 68 個がすべて通った。autotools (Qt 5) のビルドも通った。
- 実際の GitHub で確かめた (4.2.2)。README、NEWS、ChangeLog、`docs/build.md` (TLS の要件に一覧を足した) を更新した。

### 2026-11-24: 段階 2 のコミットと CI

- 段階 2 を ec341e2 としてコミットし、プッシュした。CI の 5 つのジョブがすべて通った。

### 2026-11-24: 段階 3 の開始

- ユーザが再開し、段階 3 を始めた。h5ai の API を確かめ直した (4.3: 応答には根までの各階層の兄弟も入る。ファイルには大きさと時刻が付く)。
- 段階の初めにユーザが決めた: D12 (archive のキャッシュは 1 日)、D13 (既定のものも含めて、出どころの一覧を利用者が変えられる)。4.3 を書き直した。

### 2026-11-24: 段階 3 の実装

- 4.3.2 のとおり実装した。テスト `archive_log_source` を足し、`log_browser_dialog` と `github_log_source` を D13 に合わせて直した。
- テストで、出どころを消すときに落ちる誤りを見つけて直した (4.3.2)。
- この環境には Qt Multimedia の開発用のパッケージが入っていなかったので、Qt 6 (6.4.2) と Qt 5 (5.15.13) の CMake のビルドは、どちらも笛なしになった (笛のあるビルドは CI で確かめる)。それと `ENABLE_SOUND=OFF` のビルドで、テスト 69 個がすべて通った。autotools (Qt 5) のビルドも通った。
- 実際の archive で確かめた (4.3.2)。README、NEWS、ChangeLog、`docs/build.md` を更新した。

### 2026-11-24: 段階 3 のコミットと段階 4 の開始

- ユーザが確かめ、段階 3 を 42e08a1 として、テストの環境の修正 (`test_ui_color_scheme`) を bec0f96 として分けてコミットし、プッシュした。
- ユーザが Qt Multimedia を入れ直した。笛のある Qt 6 と Qt 5 のビルドで、テスト 69 個がすべて通った。
- ユーザの問いに答えた: h5ai 以外のディレクトリの一覧 (Apache の autoindex、nginx、Python の http.server など) に対応する作業は、段階 3 の半分〜3 分の 2 ほど (HTML の `<a href>` から直下のものを取る出どころ。h5ai の API を先に試し、JSON でなければ HTML として読む。大きさはサーバによって正確、丸め、なし)。対応するかは決まっていない。
- 段階 2 で計画していたフィルタはチーム名だけだった。ユーザが D14 を決め、このブランチの段階 4 とした。4.4.1 を書いた。

### 2026-11-24: 段階 4 の実装

- 段階 3 の CI (42e08a1) で、5 つのジョブがすべて通った。
- 4.4.2 のとおり実装した。テスト `log_filter` を足し、`log_browser_dialog` のフィルタのテストを書き直した。
- 笛のある Qt 6 (6.4.2) と Qt 5 (5.15.13)、`ENABLE_SOUND=OFF` の CMake のビルドで、テスト 70 個がすべて通った。autotools (Qt 5) のビルドも通った。
- README、NEWS、ChangeLog を更新した。

### 2026-11-24: 段階 4 のコミットと段階 5 の開始

- ユーザが画面で、フィルタで試合を絞り込めることを確かめた (段階 4 の完了条件)。段階 4 を 96eb9a2 としてコミットし、プッシュした。CI の 5 つのジョブがすべて通った。手元の `./cmake-helper.sh distcheck qt6` (Xvfb の下) も通った (笛を組み込み、tarball のビルドでテスト 70 個)。
- NEWS の F5 の項目の、行の折り返しをそろえた (文は変えていない)。
- PR の題と説明の案を出したところで、ユーザが、h5ai のほかに Apache のただのファイルの一覧にも対応させることを決めた (D15。見積もりは「段階 3 のコミットと段階 4 の開始」の記録)。
- 例のサーバを確かめた。Apache 2.4 の FancyIndexing の表の形で、h5ai の API への POST には 404 を返し、GET には一覧のページを返す (大きさは `5.0M` のように丸めた値)。archive (h5ai) の GET のページにも、JavaScript なしで見せるリンクの表があった (大きさは `5123 KB`)。
- ユーザが決めた: このブランチの段階 5 として作り、F5 の PR に含める。見分けは自動。例のサーバは既定の出どころに入れない。4.5.1 を書いた。PR は段階 5 の後に出す。

### 2026-11-24: 段階 5 の実装

- 4.5.2 のとおり実装した。テスト `archive_log_source` に、ページの読み方 (例のサーバのページ、ほかのサーバの形、取らないリンク、大きさ) と見分け方を足し、h5ai の失敗のテストを、種類がわかった後の振る舞いに合わせて直した。`log_browser_dialog` に、リンクのページの出どころの木を足した。
- 笛のある Qt 6 (6.4.2) と Qt 5 (5.15.13)、`ENABLE_SOUND=OFF` の CMake のビルドで、警告はなく、テスト 70 個がすべて通った。autotools (Qt 5) のビルドも、コンパイルの警告なしで通った。
- 実際の例のサーバと archive で確かめた (4.5.2)。README、NEWS、ChangeLog を更新した。
- ユーザが、例のサーバの一覧から開けることを確かめた (段階 5 の完了条件)。
- この後: コミットとプッシュ、CI、PR の案。

### 2026-11-24: 段階 5 のコミットと CI、進み具合の表

- 段階 5 を b76e4bf としてコミットし、プッシュした。CI の 5 つのジョブがすべて通った。手元の `./cmake-helper.sh distcheck qt6` (Xvfb の下) も通った (tarball に新しいテストのデータが入り、テスト 70 個)。
- ユーザの求めで、計画書の先頭付近に、段階の一覧と進み具合の表 (「進み具合」。状態、ユーザの確認、CI、コミット) を置いた。ヘッダの「状態」は短くして、この表を指すようにした。これからの計画書にも同じ表を置く。ほかの既存の計画書に足すかは、ユーザに確かめる。

### 2026-11-24: §4 の組み替え

- ユーザの求めで、段階の設計と実装が混ざって読みにくかった §4 を、段階ごとにまとめた。各段階 (4.N) の中に、計画したときの設計 (4.N.1) と、実装したこと (4.N.2) を続けて置く。章を分ける案もあったが、§5〜§9 の番号と多くの参照が変わるので、章の番号は変えなかった。
- 節の番号の対応 (旧 → 新): 4.1 → 4.1.1、4.2 → 4.2.1、4.3 → 4.3.1、4.4 → 4.1.2、4.5 → 4.2.2、4.6 → 4.3.2、4.7 → 4.4.1、4.8 → 4.4.2、4.9 → 4.5.1、4.10 → 4.5.2。本書の中の参照 (この記録より前の記録も) と、ソースとテストのコメントの参照 (旧 4.7 → 4.4、旧 4.9 → 4.5) を直した。
- これからの計画書も、段階ごとに設計と実装を続けて書く。

### 2026-11-24: 計画書の書式の統一

- ユーザが決めた: ほかの既存の計画書 (総合の計画、transport、3d-view、cmake-helper、icon-redesign、frame-export) にも、冒頭の進み具合の表を入れる。段階ごとの設計と実装は、設計が段階ごとの節に分かれていない計画書には、無理に入れない。
- ユーザの求めで、これまでの計画書の様式をもとにした統一の書式を、CLAUDE.md の「計画書の書式」に書いた。内容は、冒頭の表の項目と順、進み具合の表の列 (状態は未着手・作業中・完了。プッシュの列)、章の構成、番号と参照、記録の書き方。
- この計画書を、その書式に合わせた。冒頭の表に最終更新日を足し、進み具合の表の状態の言葉を直して、プッシュの列を足した。
- ユーザが決めた (Claude の案): ほかの計画書は、F5 の取り込みの後、F6 のブランチの最初のコミットで直す。総合の計画書の F5 の取り込みの記録と一緒にする。
- この後: この計画書の変更をコミットしてプッシュし、CI。その後、F5 の PR。

### 2026-11-24: develop への取り込み (PR #75)

- 計画書の組み替えのコミット e9f699f をプッシュした。CI の 5 つのジョブがすべて通った。
- PR: ユーザが、Claude の案の題と説明で、`feature/remote-logs` から develop への PR #75 (「Open game logs from URLs, and browse the game logs on GitHub and web servers such as archive.robocup.info」) を作った。ブランチのコミットは 11 個 (段階 1 の d56fad4、クラスへの作り直しの ce0870e と f1bccac、CI の 4d08f2b と 26b4935、段階 2 の ec341e2、テストの環境の bec0f96、段階 3 の 42e08a1、段階 4 の 96eb9a2、段階 5 の b76e4bf、計画書の組み替えの e9f699f) と、この記録。
- 取り込みは Squash Merge (総合の計画の §3。URL とログの一覧という 1 つの機能のまとまりで、段階ごとの経緯はこの計画書にある)。題は PR の題にする。
- この記録は、取り込みの前に PR #75 のブランチにコミットした (CLAUDE.md)。取り込みの後も正しいように、取り込みの結果のコミットは書かない。進み具合の表の取り込みの行は、F6 のブランチの最初のコミットで「完了」にし、取り込みのコミットを書く。
- この後: PR #75 を取り込んだら、画像と動画の出力 (F6、[2026-11-22-03_frame-export_ja.md](2026-11-22-03_frame-export_ja.md)) に進む。ユーザが GitHub 上で develop から `feature/frame-export` を作る。その最初のコミットで、ほかの計画書に進み具合の表と最終更新日を入れ、総合の計画書に F5 の取り込みの記録を書く (「計画書の書式の統一」の記録)。F6 の段階 1 は、始める前にユーザに確かめる。

### 2026-11-24: 取り込みの後

- 176cd65 の CI は、push と PR の両方で 5 つのジョブがすべて通った。ユーザが PR #75 を Squash Merge で develop に取り込んだ (b3762c3。題は PR の題。中身は 176cd65 と同じ)。
- F6 のブランチ (`feature/frame-export`) の最初のコミットで、進み具合の表の取り込みの行を完了にした。手元の片付けと F6 の開始は、総合の計画書の記録「F5 の取り込みと F6 の開始」にある。
