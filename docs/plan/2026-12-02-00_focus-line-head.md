# 3D の注視点の線を人型の頭の中心から引く 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-12-02 |
| 最終更新日 | 2026-12-02 |
| 対象 | rcssmonitor develop (e6f18dd) |
| ブランチ | `fix/focus-line-head` (develop の e6f18dd から。ユーザが GitHub 上で作る) |
| 計画 ID | MON-02 |
| 計画 Issue | https://github.com/rcsoccersim/rcssmonitor/issues/83 |
| 英語版 | [2026-12-02-00_focus-line-head_en.md](2026-12-02-00_focus-line-head_en.md) (内容は同じ) |
| 関連 | 3D 表示の計画 [2026-11-11_3d-view.md](2026-11-11_3d-view.md) (2026-11-13 の区切り 5-5、フォーカス点の表示: 「3D では、選手からの線を目の高さ (頭の中心) から引く」)。Web 版の計画 https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/plan/2026-12-02-00_desktop-port.md の U31 (この不具合を見つけたところ) と U28 (観客席の大きさ)、§D の Issue https://github.com/hidehisaakiyama/rcssmonitor-web/issues/13 、Web 版の修正 https://github.com/hidehisaakiyama/rcssmonitor-web/commit/acee0eed8c4d89636b4f1b5bcf94099efec59962 |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | 描いた人型の頭の中心から線を引く (§4.1。D1、S1〜S7) | 4.1.2 (2026-12-02) | https://github.com/rcsoccersim/rcssmonitor/issues/84 |

## 1. 目的と方針

- 3D で選んだ選手の注視点 (`show_focus_point`) へ引く線を、人型 (マネキン、Human のパック) でも、描いた頭の中心から引く。今は首の付け根の上あたりや後頭部から出て見える。
- Web 版 (rcssmonitor-web) の修正 (U31) と同じ考えで直す。体を読むときに、頭の骨の空間での頭の中心をメッシュから一度だけ求め、描くたびにポーズの頭の骨とともに移す。首を回しても、体を傾けても、頭の中心から線が出る。
- 円柱で描く選手の線は変えない (今も頭の球の中心から出ている)。

## 2. 現状 (develop e6f18dd)

- `OverlayBuilder::addOverlays()` の `add_focus_point()` (`src/view3d/overlay_builder.cpp`) は、線の始点を、選手の位置 (x, y) の真上、`PlayerPick::head_height` の高さに置く。`content.picks` に選手がいなければ `SceneBuilder::HEAD_HEIGHT` (1.65 m)。
- `SceneBuilder::addShow()` (`src/view3d/scene_builder.cpp`) は、`head_height` を次のように決める。
  - 円柱: 体の円柱 (高さ 1.4 m × 身長の比) の上に、間 0.03 m と頭の半径 0.22 m を足した、頭の球の中心。線は球の中心から出る。
  - 人型: `figureHeight()` (1.85 m × 身長の比 × 人型の拡大倍率) から `HEAD_RADIUS` (0.22 m) を引いた高さ。描いた頭の位置は見ていない。
- 人型の頭は、選手の位置の真上にはない。
  - 体は選手の位置に足を置いて立ち、加速度の向きに足のまわりで傾く (`Figures3D::modelMatrix()`。最大 10°)。ゴールキーパーはキャッチで横に傾く。
  - 首の角度は胸、首、頭に分けて回す (`Figures3D::act()`)。歩きと走りのクリップでも頭は動く。
  - Quaternius の骨組み (マネキン、Universal Base Characters) の頭の骨 (`Head`) は首の付け根にあり、頭の上に骨はない。
- `FrameBuilder3D::build()` (`src/view3d/frame_builder_3d.cpp`) は、`SceneBuilder::addShow()`、人型の動きと動作の読み取り、`Figures3D::pose()` (スキンの行列) の後に、`OverlayBuilder::addOverlays()` を呼ぶ。オーバーレイを作るときには、その時刻のポーズが決まっている。
- Human のパック (`resources/figures/human/figure.json`) の体は、すべての髪型 (男性 2、女性 3) とひげを持ち、選手ごとに 1 つを描く (`FigureBodySpec::hairstyles`、`extras`)。マネキンには髪がない。
- テスト `test_overlay_builder` の `focusPoint()` は、選手がいないとき 1.65 m から、`picks` に背の高い選手 (1.85 m) があるとき その高さから線が出ることを確かめている。

## 3. 決定事項

### 3.1 ユーザの決定

| # | 決定 | 決めた日 | いつ |
|---|---|---|---|
| D1 | 人型の注視点の線を、選手の真上ではなく、描いた頭の中心から引く (Web 版の U31 と同じ)。計画書を作るかは Claude が規模で判断する (Claude は作ることにした) | 2026-12-02 | 不具合の報告 (計画の作成の前) |
| D2 | Web 版で観客席の段、座席、観客を 2 倍にした変更 (Web 版の U28) は、この計画に入れない。この計画の取り込みの後に、別の計画として行う (§8、`docs/dev/todo.md` の T18) | 2026-12-02 | 計画の作成のとき |

### 3.2 設計上の判断 (Claude)

| # | 判断 | 理由 |
|---|---|---|
| S1 | 頭の中心は、頭の骨の空間での、頭の骨の重みが 0.5 以上の頂点を囲む箱の中心とする (Web 版の `boneBox()` と同じ基準)。体を読むとき (`Figures3D::loadBody()`) に一度だけ求める | 頭の骨は首の付け根にあり、頭の中心を指す骨はない。骨の空間で持てば、首の回転、体の傾き、クリップの動きに骨とともについていく。重みの基準は首との境目の頂点を除くため |
| S2 | 髪型とひげの素材 (`FigureBodySpec::bitOf()` が 0 でないもの) の頂点は除く | Human の体はすべての髪型を重ねて持つ。長い髪 (`Hair_Long`) やまとめ髪 (`Hair_Buns`) が箱を後ろや下へ広げ、頭の中心がずれる。描く髪型によって中心が変わらないようにする。マネキンには髪がないので、Web 版では要らなかった |
| S3 | 頂点は `SkinVertex::rest` (休みの姿勢でのモデルの空間の位置。`GltfModel::computeRest()`) を、休みの姿勢の頭の節の行列 (`GltfModel::globals( rest )`) の逆で、頭の骨の空間に移す。→ Phase 1 の実装で S7 に改めた | `rest` はスキンを当てた後の位置で、量子化された頂点や、複数のスキンを合わせたモデルでも同じ空間になる。頭の骨の重みが 1 に近い頂点は、骨の空間では姿勢によらない |
| S4 | 描くたびの頭の中心は `Figures3D::pose()` で求め、`SceneContent::figure_heads` に、選手の添字と世界の位置の組で入れる。頭の中心が求まらない体の人型は入れない | ポーズはオーバーレイの前に決まっている (§2)。`OverlayBuilder` は `Figures3D` を知らずに、`SceneContent` だけを読めば済む。添字の組にすれば、求まらない体を表す特別な値が要らない |
| S5 | `figure_heads` にない選手 (円柱の選手、向きのわからない選手、頭の中心が求まらない体の人型) は、今までどおり `picks` の `head_height` の高さの選手の真上から引く | 円柱では、それが頭の球の中心で正しい。頭にメッシュのない自作のパックでも線は出る |
| S6 | ChangeLog と NEWS は変えない | 3D 表示と今のフォーカス点の描き方は、まだ出していない 20.0.0 の機能で、その中の不具合の修正のため |
| S7 | (S3 を改めた。Phase 1 の実装中) 頂点は、その頂点の頭の関節 (重みが最も大きいもの) の逆バインド行列で、頭の骨の空間に移す (スキンの式 `global × inverse_bind × position` の、頭の骨の分) | スキンの式そのままなので、`rest` を後から変える処理 (`restAs()`、`settleCapture()` など) や `computeRest()` の呼び忘れに左右されない。Web 版の `boneBox()` (逆バインド行列 × バインド行列) と同じ。休みの姿勢がバインドの姿勢なら、S3 と同じ点になる |

## 4. 設計

### 4.1 Phase 1: 描いた人型の頭の中心から線を引く

#### 4.1.1 設計

**頭の骨の空間での頭の中心 (S1、S2、S7)** — `src/view3d/figures_3d.h`、`figures_3d.cpp`

- 静的な関数 `Figures3D::headCenter( model, rig, spec, &center )` を足す。テストから呼べるよう公開する。
  1. 頭の節 `rig.node( HumanBone::Head )` を求める。なければ求まらない。
  2. 頭の節を `joint_nodes` に持つ関節をすべて集める (スキンを合わせたモデルでは、1 つの節が複数の関節になり得る)。
  3. 素材が髪型とひげでない (`spec.bitOf( material ) == 0`) 部分 (`primitives`) の三角形の頂点について、2 の関節の重みの和が 0.5 以上なら、頂点の位置をその関節 (重みが最も大きいもの) の逆バインド行列で移し、箱を広げる (S7。計画の時点では S3 の `rest` と休みの姿勢の行列の逆)。
  4. 頂点がなければ求まらない。あれば箱の中心を返す。
- `Figures3D::Body` に、頭の中心 (頭の骨の空間) と、求まったかを持たせ、`loadBody()` の終わりで求める。
- テストのために、体の頭の中心を読む公開の関数 (例: `headCenterOf( body, &center )`) を足す。

**描くたびに世界へ移す (S4)** — `Figures3D::pose()`、`src/view3d/scene_content.h`

- `SceneContent` に `struct FigureHead { int player; QVector3D center; }` と `std::vector< FigureHead > figure_heads` を足し、`clear()` で空にする。
- `Figures3D::pose()` で、頭の中心が求まった体の人型について、`localPose()` の後に `m.globals( local, global )` で頭の節の行列を求め、`modelMatrix( m, figure ) * global[head]` で頭の中心を世界へ移して入れる。`globals()` を人型ごとにもう一度呼ぶが、スキンの行列の計算 (`skin()`) より小さい。

**線の始点 (S5)** — `src/view3d/overlay_builder.cpp`、`overlay_builder.h`

- `add_focus_point()` に選手の添字を渡し、`content.figure_heads` にその選手があれば、そこを線の始点にする。なければ今までどおり。
- `add_focus_point()` の「the line of sight, from the eyes …」のコメントと、`overlay_builder.h` の `addOverlays()` の説明 (the focus point …) に、人型では描いた頭の中心から引くことを書く。

#### 4.1.2 実装 (2026-12-02)

- `Figures3D::headCenter( model, rig, spec, &center )` (静的、公開) を足した。頭の節を持つ関節を集め、髪型とひげでない部分の頂点のうち、頭の関節の重みの和が `HEAD_WEIGHT` (0.5) 以上のものを、重みが最も大きい頭の関節の逆バインド行列で頭の骨の空間に移し、箱の中心を返す (S1、S2、S7)。
- `Figures3D::Body` に `head_center` と `has_head_center` を足し、`loadBody()` の終わりで求める。`Figures3D::headCenterOf( body, &center )` (公開) で読める。
- `SceneContent` に `FigureHead { player, center }` と `figure_heads` を足した。`clear()` と `Figures3D::pose()` の初めで空にする。
- `Figures3D::pose()`: 頭の中心が求まった体の人型について、`globals()` の頭の節の行列と `modelMatrix()` で頭の中心を世界へ移し、`figure_heads` に入れる (S4)。`modelMatrix()` は 1 度だけ求め、スキンの行列と頭の中心で共に使う。
- `OverlayBuilder` の `add_focus_point()` に選手の添字を渡し、`figure_heads` にその選手があれば、そこから線を引く (S5)。コメントと `overlay_builder.h` の `addOverlays()` の説明を直した (全員のフォーカス点の設定のことも書き足した)。
- 計画から決めたこと: 頂点を頭の骨の空間に移すのを、`rest` と休みの姿勢の行列 (S3) から、逆バインド行列に改めた (S7)。
- 測った頭の中心 (休みの姿勢、待機のクリップの 0 秒):

  | 体 (身長) | 頭の骨から上へ | 頭の骨から水平に | 頭の頂から下へ | 選手の真上からのずれ |
  |---|---|---|---|---|
  | マネキン (2.22 m)、立つ | 0.146 m | 0.026 m (前へ 0.025 m) | 0.226 m | 0.044 m |
  | マネキン、首を 60° | 0.146 m | 0.026 m | 0.226 m | 0.077 m |
  | マネキン、加速して前に傾く | 0.141 m | 0.047 m | 0.253 m | 0.330 m |
  | Human の男性 (1.85 m) | 0.089 m | 0.039 m | 0.192 m | 0.038 m |
  | Human の女性 (1.85 m) | 0.103 m | 0.031 m | 0.178 m | 0.034 m |

  - 前の始点 (選手の真上) は、立っていても 4 cm ほど、前に傾くと 33 cm ずれていた。
  - 女性の体で髪型を除かないと、頭の骨の空間で中心が 2.4 cm 後ろ、1.4 cm 下にずれる (S2 の効果)。
- テストは §6 のとおり。
- 確かめたこと (2026-12-02):
  - Qt6 (Debug) と Qt5 (Release) のビルドで、82 のテストのうち 77 が通った。OpenGL を使う 5 つ (export_batch、export_dialog、scene_3d、view_3d_renderer、offscreen_view_3d) は、サンドボックスに OpenGL がないためスキップした。どちらのビルドも警告は 0。
  - 直したところを 4 通りに壊すと、足したテストが失敗した (オーバーレイが `figure_heads` を見ない、髪型を数える、頭の骨の原点を使う、選手の真上に置く)。
  - ユーザがサンドボックスの外で `./cmake-helper.sh test qt5` と `qt6` を動かし、82 のテストがすべて通った。OpenGL を使う 5 つもスキップされずに通った (テストのログ `Testing/Temporary/LastTest.log` で、5 つとも skipped が 0 であることを確かめた)。
  - ユーザが画面で、注視点の線が人型の頭の中心から出ることを確かめた。

## 5. Phase

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | 体を読むときに頭の骨の空間での頭の中心を求め (髪型とひげを除く)、`Figures3D::pose()` で世界へ移して `SceneContent::figure_heads` に入れ、注視点の線をそこから引く。テストを足す | Qt6 と Qt5 のビルドですべてのテストが通る。マネキンと Human のパックの 3D の画像で、注視点の線が頭の中心から出る。CI が通る |

## 6. テスト

- `test_figures_3d`
  - マネキンと Human の 2 つの体 (男性、女性) で、頭の中心が求まる。休みの姿勢の人型で、頭の中心は頭の節 (首の付け根) より上、頭の頂 (身長) より下にあり、水平には頭の節の近くにある。
  - 首を回す (`FigureActions::neck`) と、頭の中心も頭の節のまわりを回る (水平のずれの向きが変わる)。
  - Human の体で、髪型とひげを除いた頭の中心が、除かずに求めた中心より後ろに寄らない (長い髪の影響がない)。
  - `pose()` が、人型ごとに `figure_heads` を入れ、その点が `worldNodes()` の頭の節の行列で移した頭の中心と同じ。
  - (実装で足した) 加速して前に傾くと、頭の中心は頭とともに選手より前へ出る (選手の真上ではない)。人型のないとき、`figure_heads` は空 (`pose()`)。
- `test_overlay_builder`
  - `figure_heads` に選んだ選手があると、線がその点から出る。ほかの選手の点は使わない。
  - `figure_heads` にない選手は今までどおり (`focusPoint()` の既存の確かめはそのまま通る)。
- 実際の動作: 手元の rcg で、マネキンと Human のパック、寄りのカメラで注視点を出した 3D の画像を、直す前と後で出し、線が頭の中心から出ることを見る。サンドボックスには OpenGL がないので、ユーザがサンドボックスの外で確かめる (CLAUDE.md。2026-12-02 に決めた)。

## 7. 変更するファイル (見込み)

| ファイル | 変更 |
|---|---|
| `src/view3d/figures_3d.h`、`src/view3d/figures_3d.cpp` | 頭の中心を求める (S1、S2、S7)、`pose()` で世界へ移す (S4) |
| `src/view3d/scene_content.h` | `FigureHead`、`figure_heads` |
| `src/view3d/overlay_builder.h`、`src/view3d/overlay_builder.cpp` | 線の始点 (S5)、説明 |
| `test/test_figures_3d.cpp`、`test/test_overlay_builder.cpp` | §6 |
| `docs/plan/2026-12-02-00_focus-line-head.md`、`_en.md` | 実装の記録 |

## 8. 対象外

- 観客席の段、座席、観客を大きくすること (Web 版の U28)。この計画の取り込みの後に、別の計画として行う (D2。`docs/dev/todo.md` の T18)。

## 9. 記録

### 2026-12-02: 計画の作成

- rcssmonitor-web への移植 (RMW-01 §D) の確かめのときに、ユーザが、人型の注視点の線が頭の中心ではなく首の付け根の上あたりから出ていることに気づいた。Web 版は https://github.com/hidehisaakiyama/rcssmonitor-web/commit/acee0eed8c4d89636b4f1b5bcf94099efec59962 で直した。rcssmonitor にも同じ問題があり、ユーザが Issue を立てて直すことにした (D1)。
- 図形の読み込みとポーズ、シーンの内容、オーバーレイにまたがり、Web 版と違う判断 (S2、S5) があるので、計画書を作った。
- ユーザが、Web 版の観客席の大きさの変更を、この計画に入れず、別の計画にすることにした (D2)。`docs/dev/todo.md` と `todo_en.md` に T18 として足した。
- この後: 計画の確認を受けて計画 ID を振り、計画 Issue と Phase 1 のサブ Issue を作る。

### 2026-12-02: 計画の確定

- ユーザが計画書と Issue の案を確認した。ユーザが develop (e6f18dd) から `fix/focus-line-head` を作った。
- 計画 ID を MON-02 とし、計画 Issue https://github.com/rcsoccersim/rcssmonitor/issues/83 と、Phase 1 のサブ Issue https://github.com/rcsoccersim/rcssmonitor/issues/84 を作った。
- この後: ユーザの確認を受けて Phase 1 を始める。

### 2026-12-02: Phase 1 の開始と実装

- 作業環境が変わり、サンドボックスの中で OpenGL が使えなくなった (GPU の装置が見えず、X と Wayland のソケットにもつなげない。Xvfb も `/tmp` にロックファイルを作れず動かない)。ユーザが、OpenGL を使う 5 つのテストと 3D の画像はユーザがサンドボックスの外で確かめることにし、CLAUDE.md に書いた。
- ユーザの指示で Phase 1 を始めた。
- 頂点を頭の骨の空間に移すのを、逆バインド行列にした (S7。S3 を改めた)。
- 4.1.2 のとおり実装した。テスト、ビルド、測った頭の中心も 4.1.2 に書いた。
- ユーザがサンドボックスの外で、OpenGL を使うテストを含むすべてのテストを Qt5 と Qt6 で動かし、画面で動作を確かめた (4.1.2)。
- この後: コミットとプッシュの後に CI を確かめ、https://github.com/rcsoccersim/rcssmonitor/issues/84 に記録する。ユーザが Phase 1 の完了を確認したら、取り込みに進む。
