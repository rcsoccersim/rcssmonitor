# Draw the 3D Focus Line from the Center of the Figure's Head: Plan

| Item | Content |
|---|---|
| Created | 2026-12-02 |
| Last updated | 2026-12-02 |
| Target | rcssmonitor develop (e6f18dd) |
| Branch | `fix/focus-line-head` (from e6f18dd of develop; the user creates it on GitHub) |
| Plan ID | MON-02 |
| Plan Issue | https://github.com/rcsoccersim/rcssmonitor/issues/83 |
| Japanese version | [2026-12-02-00_focus-line-head_ja.md](2026-12-02-00_focus-line-head_ja.md) (same content) |
| Related | The 3D view plan [2026-11-11_3d-view.md](2026-11-11_3d-view.md) (step 5-5 of 2026-11-13, the focus point: "in 3D, the line from the player starts at the eyes (the center of the head)"). The web version's plan https://github.com/hidehisaakiyama/rcssmonitor-web/blob/develop/docs/plan/2026-12-02-00_desktop-port.md, its U31 (where this bug was found) and U28 (the size of the stands), the Issue of its §D https://github.com/hidehisaakiyama/rcssmonitor-web/issues/13 , and the web version's fix https://github.com/hidehisaakiyama/rcssmonitor-web/commit/acee0eed8c4d89636b4f1b5bcf94099efec59962 |

## Phases and Issues

| Phase | Content | Implementation record | Issue |
|---|---|---|---|
| 1 | The line from the center of the head of the figure drawn (§4.1; D1, S1–S7) | 4.1.2 (2026-12-02) | https://github.com/rcsoccersim/rcssmonitor/issues/84 |

## 1. Purpose and Policy

- Draw the line to the focus point of the player selected in 3D (`show_focus_point`) from the center of the head drawn, for the human figures (the Mannequin and the Human pack) too. Now it looks to come out above the base of the neck or out of the back of the head.
- Fix it in the same way as the web version (rcssmonitor-web, U31): when a body is read, find the center of the head in the head bone's space from the mesh, once, and move it with the head bone of the pose each time it is drawn. The line comes out of the center of the head however the neck turns and the body leans.
- The line of a player drawn as a cylinder does not change (it already comes out of the center of the head's sphere).

## 2. Current State (develop e6f18dd)

- `add_focus_point()` of `OverlayBuilder::addOverlays()` (`src/view3d/overlay_builder.cpp`) puts the start of the line straight above the player's position (x, y), at the height `PlayerPick::head_height`; at `SceneBuilder::HEAD_HEIGHT` (1.65 m) if the player is not in `content.picks`.
- `SceneBuilder::addShow()` (`src/view3d/scene_builder.cpp`) decides `head_height` as follows.
  - A cylinder: the center of the head's sphere, on the body's cylinder (1.4 m times the ratio of the height) with a gap of 0.03 m and the head's radius 0.22 m. The line comes out of the sphere's center.
  - A figure: `figureHeight()` (1.85 m times the ratio of the height times the figures' scale) less `HEAD_RADIUS` (0.22 m). Where the head is drawn is not looked at.
- A figure's head is not straight above the player's position.
  - The body stands with its feet at the player's position and leans toward its acceleration about its feet (`Figures3D::modelMatrix()`, at most 10°). A goalie leans to the side to catch.
  - The neck's angle is spread over the chest, the neck and the head (`Figures3D::act()`). The head moves in the clips of walking and running too.
  - The head bone (`Head`) of the Quaternius rig (the Mannequin, the Universal Base Characters) is at the base of the neck, with no bone at the top of the head.
- `FrameBuilder3D::build()` (`src/view3d/frame_builder_3d.cpp`) calls `OverlayBuilder::addOverlays()` after `SceneBuilder::addShow()`, reading the figures' motions and actions, and `Figures3D::pose()` (the skin matrices). When the overlays are made, the poses at that time are decided.
- The bodies of the Human pack (`resources/figures/human/figure.json`) have all the hairstyles (2 for the man, 3 for the woman) and the beard, and each player wears one (`FigureBodySpec::hairstyles`, `extras`). The Mannequin has no hair.
- `focusPoint()` of the test `test_overlay_builder` checks that the line comes out at 1.65 m without the player in `picks`, and at the height of a taller player (1.85 m) in `picks`.

## 3. Decisions

### 3.1 The User's Decisions

| # | Decision | Date | When |
|---|---|---|---|
| D1 | Draw the focus line of a figure from the center of the head drawn, not straight above the player (as U31 of the web version). Claude judges by the size whether to write a plan (Claude decided to write one) | 2026-12-02 | The report of the bug (before the plan) |
| D2 | The web version's change making the steps, the seats and the people of the stands twice as large (U28 of the web version) is not in this plan. It is done as another plan after this plan is merged (§8, T18 of `docs/dev/todo_en.md`) | 2026-12-02 | When the plan was written |

### 3.2 Design Judgments (Claude)

| # | Judgment | Reason |
|---|---|---|
| S1 | The center of the head is the center of the box around the vertices that the head bone moves with a weight of 0.5 or more, in the head bone's space (the same rule as `boneBox()` of the web version). It is found once, when a body is read (`Figures3D::loadBody()`) | The head bone is at the base of the neck, and no bone points at the center of the head. Kept in the bone's space, it follows the bone through the neck's turn, the body's lean and the clips' motion. The weight leaves out the vertices at the border with the neck |
| S2 | The vertices of the materials of the hairstyles and the beard (those whose `FigureBodySpec::bitOf()` is not 0) are left out | The Human bodies have all the hairstyles on top of each other. Long hair (`Hair_Long`) and buns (`Hair_Buns`) would widen the box backward and downward and move the center. The center does not change with the hairstyle drawn. The Mannequin has no hair, so the web version did not need it |
| S3 | The vertices are `SkinVertex::rest` (the positions in the model's space in the rest pose, `GltfModel::computeRest()`) moved into the head bone's space by the inverse of the head node's matrix in the rest pose (`GltfModel::globals( rest )`). → Changed to S7 in the implementation of Phase 1 | `rest` is the position after the skin, in the same space also for quantized vertices and models of skins joined. A vertex that the head bone moves with a weight near 1 stays still in the bone's space whatever the pose |
| S4 | The center of the head each time it is drawn is found by `Figures3D::pose()`, and put in `SceneContent::figure_heads` as pairs of the player's index and the position in the world. A figure whose body has no center of the head is not put in | The poses are decided before the overlays (§2). `OverlayBuilder` reads `SceneContent` only, without knowing `Figures3D`. With the pairs, no special value is needed for a body without the center |
| S5 | A player not in `figure_heads` (a player drawn as a cylinder, a player whose directions are not known, a figure whose body has no center of the head) has the line from straight above it at the height `head_height` of `picks`, as now | For a cylinder that is the center of the head's sphere, which is right. A pack of one's own without a mesh on the head still has the line |
| S6 | ChangeLog and NEWS are not changed | The 3D view and the present look of the focus point are features of 20.0.0, not released yet, and this fixes a bug in them |
| S7 | (Changing S3, during the implementation of Phase 1) A vertex is moved into the head bone's space by the inverse bind matrix of its joint of the head (the one of the most weight): the head bone's part of the skin, `global × inverse_bind × position` | As the skin itself, it does not depend on what changes `rest` later (`restAs()`, `settleCapture()` and so on) or on `computeRest()` being called. The same as `boneBox()` of the web version (the inverse bind matrix times the bind matrix). When the rest pose is the bind pose, it is the same point as by S3 |

## 4. Design

### 4.1 Phase 1: The Line from the Center of the Head of the Figure Drawn

#### 4.1.1 Design

**The center of the head in the head bone's space (S1, S2, S7)** — `src/view3d/figures_3d.h`, `figures_3d.cpp`

- Add a static function `Figures3D::headCenter( model, rig, spec, &center )`, public so that the tests can call it.
  1. Find the head node `rig.node( HumanBone::Head )`. Without one, not found.
  2. Gather all the joints whose `joint_nodes` is the head node (in a model of skins joined, one node can be several joints).
  3. For the vertices of the triangles of the parts (`primitives`) whose materials are not of the hairstyles or the beard (`spec.bitOf( material ) == 0`), if the sum of the weights of the joints of 2 is 0.5 or more, move the vertex's position by the inverse bind matrix of that joint (the one of the most weight), and widen the box (S7; when planned, `rest` by the inverse of the head node's matrix in the rest pose, S3).
  4. Without vertices, not found; otherwise return the center of the box.
- `Figures3D::Body` keeps the center of the head (in the head bone's space) and whether it is found, found at the end of `loadBody()`.
- For the tests, add a public function to read a body's center of the head (e.g. `headCenterOf( body, &center )`).

**Into the world each time it is drawn (S4)** — `Figures3D::pose()`, `src/view3d/scene_content.h`

- Add `struct FigureHead { int player; QVector3D center; }` and `std::vector< FigureHead > figure_heads` to `SceneContent`, emptied by `clear()`.
- In `Figures3D::pose()`, for a figure whose body has the center of the head, after `localPose()`, find the head node's matrix by `m.globals( local, global )`, move the center of the head into the world by `modelMatrix( m, figure ) * global[head]`, and put it in. `globals()` is called once more for each figure, which costs less than the skin matrices (`skin()`).

**The start of the line (S5)** — `src/view3d/overlay_builder.cpp`, `overlay_builder.h`

- Pass the player's index to `add_focus_point()`; if the player is in `content.figure_heads`, the line starts there; otherwise as now.
- In the comment "the line of sight, from the eyes …" of `add_focus_point()` and the description of `addOverlays()` in `overlay_builder.h` (the focus point …), write that the line of a figure starts at the center of the head drawn.

#### 4.1.2 Implementation (2026-12-02)

- Added `Figures3D::headCenter( model, rig, spec, &center )` (static, public). It gathers the joints of the head's node, and of the vertices of the parts that are not hairstyles or the beard, moves those whose sum of the weights of the head's joints is `HEAD_WEIGHT` (0.5) or more into the head bone's space by the inverse bind matrix of the head's joint of the most weight, and returns the center of their box (S1, S2, S7).
- Added `head_center` and `has_head_center` to `Figures3D::Body`, found at the end of `loadBody()`, read by `Figures3D::headCenterOf( body, &center )` (public).
- Added `FigureHead { player, center }` and `figure_heads` to `SceneContent`, emptied by `clear()` and at the start of `Figures3D::pose()`.
- `Figures3D::pose()`: for a figure whose body has the center of the head, moves it into the world by the head node's matrix of `globals()` and `modelMatrix()`, into `figure_heads` (S4). `modelMatrix()` is found once, for both the skin matrices and the center of the head.
- `add_focus_point()` of `OverlayBuilder` takes the player's index, and draws the line from the player's point in `figure_heads` if it is there (S5). Its comment and the description of `addOverlays()` in `overlay_builder.h` were fixed (with a word on the option of all players' focus points too).
- Decided from the plan: the vertices are moved into the head bone's space by the inverse bind matrices instead of `rest` and the matrix in the rest pose (S3), as S7.
- The centers of the heads measured (in the rest pose, at 0 s of the idle clip):

  | Body (height) | Above the head bone | Across from the head bone | Below the top of the head | Off straight above the player |
  |---|---|---|---|---|
  | The Mannequin (2.22 m), standing | 0.146 m | 0.026 m (0.025 m ahead) | 0.226 m | 0.044 m |
  | The Mannequin, the neck at 60° | 0.146 m | 0.026 m | 0.226 m | 0.077 m |
  | The Mannequin, leaning forward as it speeds up | 0.141 m | 0.047 m | 0.253 m | 0.330 m |
  | The Human pack's man (1.85 m) | 0.089 m | 0.039 m | 0.192 m | 0.038 m |
  | The Human pack's woman (1.85 m) | 0.103 m | 0.031 m | 0.178 m | 0.034 m |

  - The start before (straight above the player) was about 4 cm off standing, and 33 cm off leaning forward.
  - Without leaving out the hairstyles, the center of the woman's head would be 2.4 cm farther back and 1.4 cm lower in the head bone's space (the effect of S2).
- The tests are as §6.
- Checked (2026-12-02):
  - In the Qt6 (Debug) and Qt5 (Release) builds, 77 of the 82 tests passed. The 5 that use OpenGL (export_batch, export_dialog, scene_3d, view_3d_renderer, offscreen_view_3d) were skipped, as the sandbox has no OpenGL. Both builds had no warnings.
  - With the fix broken 4 ways, the tests added failed (the overlay not reading `figure_heads`, the hairstyles counted, the head bone's origin used, the point put straight above the player).
  - The user ran `./cmake-helper.sh test qt5` and `qt6` outside the sandbox, and all the 82 tests passed. The 5 that use OpenGL passed too, not skipped (checked in the tests' log `Testing/Temporary/LastTest.log`: 0 skipped in all 5).
  - The user saw on the screen that the focus line comes out of the center of the figure's head.

## 5. Phases

| # | Work | Done when |
|---|---|---|
| 1 | Find the center of the head in the head bone's space when a body is read (leaving out the hairstyles and the beard), move it into the world in `Figures3D::pose()` into `SceneContent::figure_heads`, and draw the focus line from there. Add tests | All the tests pass in the Qt6 and Qt5 builds. In 3D images with the Mannequin and the Human pack, the focus line comes out of the center of the head. CI passes |

## 6. Tests

- `test_figures_3d`
  - The center of the head is found for the two bodies of the Mannequin and of the Human pack (the man and the woman). In a figure at rest, the center of the head is above the head node (the base of the neck), below the top of the head (the height), and horizontally near the head node.
  - With the neck turned (`FigureActions::neck`), the center of the head turns about the head node too (the way of its horizontal offset changes).
  - For a Human body, the center of the head with the hairstyles and the beard left out is not farther back than the one found with them (no effect of the long hair).
  - `pose()` puts `figure_heads` for each figure, and the point is the center of the head moved by the head node's matrix of `worldNodes()`.
  - (Added in the implementation) Leaning forward as it speeds up, the center of the head goes ahead of the player with the head (not straight above the player). Without figures, `figure_heads` is empty (`pose()`).
- `test_overlay_builder`
  - With the selected player in `figure_heads`, the line comes out of that point. Another player's point is not used.
  - A player not in `figure_heads` is as now (the present checks of `focusPoint()` pass as they are).
- The actual behavior: with a local rcg, make 3D images with the focus point shown, from a close-up camera, with the Mannequin and the Human pack, before and after the fix, and see that the line comes out of the center of the head. As the sandbox has no OpenGL, the user checks it outside the sandbox (CLAUDE.md; decided on 2026-12-02).

## 7. Files to Change (Expected)

| File | Change |
|---|---|
| `src/view3d/figures_3d.h`, `src/view3d/figures_3d.cpp` | Find the center of the head (S1, S2, S7), move it into the world in `pose()` (S4) |
| `src/view3d/scene_content.h` | `FigureHead`, `figure_heads` |
| `src/view3d/overlay_builder.h`, `src/view3d/overlay_builder.cpp` | The start of the line (S5), the description |
| `test/test_figures_3d.cpp`, `test/test_overlay_builder.cpp` | §6 |
| `docs/plan/2026-12-02-00_focus-line-head.md`, `_en.md` | The record of the implementation |

## 8. Out of Scope

- Larger steps, seats and people of the stands (U28 of the web version). Done as another plan after this plan is merged (D2, T18 of `docs/dev/todo_en.md`).

## 9. Record

### 2026-12-02: The plan written

- While checking the port to rcssmonitor-web (RMW-01 §D), the user noticed that the focus line of a figure comes out above the base of the neck, not out of the center of the head. The web version fixed it in https://github.com/hidehisaakiyama/rcssmonitor-web/commit/acee0eed8c4d89636b4f1b5bcf94099efec59962 . rcssmonitor has the same problem, and the user decided to open an Issue and fix it (D1).
- As the fix spans the figures' loading and poses, the scene's content and the overlays, and has judgments other than the web version's (S2, S5), a plan was written.
- The user decided not to put the web version's change of the size of the stands in this plan but in another plan (D2). It was added to `docs/dev/todo.md` and `todo_en.md` as T18.
- Next: after the plan is reviewed, assign a plan ID and create the plan Issue and the sub-Issue of Phase 1.

### 2026-12-02: The plan fixed

- The user reviewed the plan and the drafts of the Issues. The user created `fix/focus-line-head` from develop (e6f18dd).
- The plan ID is MON-02. The plan Issue https://github.com/rcsoccersim/rcssmonitor/issues/83 and the sub-Issue of Phase 1 https://github.com/rcsoccersim/rcssmonitor/issues/84 were created.
- Next: start Phase 1 when the user says so.

### 2026-12-02: Phase 1 started and implemented

- The working environment changed, and OpenGL is not available in the sandbox any more (no GPU device is seen, and the sockets of X and Wayland cannot be connected to; Xvfb does not run either, as it cannot make its lock file in `/tmp`). The user decided to check the 5 tests that use OpenGL and the 3D images outside the sandbox, and wrote it in CLAUDE.md.
- Phase 1 was started as the user said.
- The vertices are moved into the head bone's space by the inverse bind matrices (S7, changing S3).
- Implemented as 4.1.2. The tests, the builds and the centers of the heads measured are in 4.1.2 too.
- The user ran all the tests, those that use OpenGL too, with Qt5 and Qt6 outside the sandbox, and checked the behavior on the screen (4.1.2).
- Next: after the commit and the push, check the CI and record it in https://github.com/rcsoccersim/rcssmonitor/issues/84 . When the user confirms that Phase 1 is done, go on to the merge.
