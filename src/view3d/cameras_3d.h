// -*-c++-*-

/*!
  \file cameras_3d.h
  \brief the cameras of the 3D view. Header File.
*/

/*
 *Copyright:

 Copyright (C) The RoboCup Soccer Server Maintenance Group.
 Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 3, or (at your option)
 any later version.

 This code is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this code; see the file COPYING.  If not, write to
 the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifndef RCSSMONITOR_CAMERAS_3D_H
#define RCSSMONITOR_CAMERAS_3D_H

#include "camera_3d.h"
#include "camera_mode.h"
#include "player_camera_3d.h"
#include "player_camera_options.h"

#include <QVector3D>

#include <cmath>
#include <numbers>

/*!
  \brief where the cameras of the 3D view are (rcssmonitor-web cameras.ts,
  docs/plan/2026-11-11_3d-view.md §4.3), and how the mouse moves the free camera (as
  three.js's OrbitControls, which the web version uses). Only arithmetic: no
  OpenGL, so that the tests check it.

  The world has x along the field's x, z along the field's y, and y up, in
  meters. A camera that follows the ball follows where it is on the ground,
  so that a ball in the air does not shake the picture.
*/
namespace Cameras3D {

constexpr float FOV = 35.0f; //!< the vertical field of view (degree) of the cameras, except behind the goals
constexpr float ELEVATION = 32.0f; //!< how high (degree) the broadcast camera and the first free camera look down
constexpr float BROADCAST_ZOOM = 0.55f; //!< the broadcast camera is this much of the distance of the whole pitch
constexpr float GOAL_FOV = 45.0f; //!< the field of view behind the goals
constexpr float TIME_CONSTANT = 0.35f; //!< how slowly (s) the following cameras catch up (smoothToward())
constexpr double MAX_STEP = 0.1; //!< at most this time (s) passes in one frame, so that a long pause does not jump
constexpr float SETTLED = 0.02f; //!< a following camera this near (m) to where it goes has arrived

// the limits of the free camera
constexpr float MIN_DISTANCE = 3.0f; //!< from what it turns around (m)
constexpr float MAX_DISTANCE = 400.0f;
constexpr float MIN_POLAR = 0.01f; //!< from straight above (radian): not quite, where the camera's up would be along its view
constexpr float MAX_POLAR = float( std::numbers::pi / 2.0 ) - 0.03f; //!< from straight above (radian): stays above the ground
constexpr float DRAG_ZOOM = 0.95f; //!< the distance by 100 pixels of a drag with the middle button up

// the zoom of the keys (Z, X), as the 2D view's
constexpr float MIN_ZOOM = 0.04f; //!< the nearest: 1 / 25 of the distance (or of the height of the top camera's view)
constexpr float MAX_ZOOM = 4.0f; //!< the farthest

// the close-up cameras (their distance and elevation are in the options)
constexpr float CLOSEUP_PLAYER_HEIGHT = 1.0f; //!< what the close-up camera of a player looks at: its middle (m)
constexpr float CLOSEUP_LAG = 0.0089f; //!< the time constant per meter of the distance (s/m): closeupTimeConstant()
constexpr float CLOSEUP_MIN_TIME_CONSTANT = 0.05f;
constexpr float CLOSEUP_MAX_TIME_CONSTANT = 0.35f;

/*!
  \brief the camera that sees the whole pitch and 2 m around it, as close as
  it can, from azimuth and elevation, looking at the center. Horizontally
  within 97% of the view, vertically within 85% (15% left for the score
  board and the logos).
  \param azimuth the field direction (degree) from the center to the camera:
  90 is the near touch line (+y, below in 2D), 0 behind the right goal
  \param elevation how high (degree) above the ground
  \param aspect the width of the view divided by its height
*/
CameraPose fitView( const float azimuth,
                    const float elevation,
                    const float aspect );

/*!
  \brief the free camera at a viewpoint of the whole pitch (fitView() from
  the viewpoint's azimuth and elevation)
*/
CameraPose viewpoint( const Viewpoint viewpoint,
                      const float aspect );

/*!
  \brief the broadcast camera: from beyond the near touch line, ELEVATION
  degrees up, looking at the ball on the ground, which it follows; not so
  near the touch lines and the goal lines (10 m) that the pitch leaves the view
*/
CameraPose broadcast( const float aspect,
                      const float ball_x,
                      const float ball_y );

/*!
  \brief a close-up camera: as the broadcast camera, from the side of the
  near touch line, but distance meters from a point height above the
  ground, and elevation degrees above it. What it looks at stays over the
  ground image.
  \param at_x, at_y the point on the field (the ball, a player)
  \param height what it looks at above the point (m)
  \param distance from what it looks at (m)
  \param elevation how high above it (degree)
*/
CameraPose closeup( const float at_x,
                    const float at_y,
                    const float height,
                    const float distance,
                    const float elevation );

/*!
  \brief how closely a close-up camera follows (the time constant of
  smoothToward(), s): nearer, closer, as its view is narrower. The lag behind
  something at speed v is v times it; with CLOSEUP_LAG, a fast ball (25 m/s)
  stays within 40% of half the width of a 16:9 view behind.
*/
float closeupTimeConstant( const float distance );

/*!
  \brief behind a goal, 18 m behind the goal line and 10 m high, looking
  halfway between the goal and the ball, so that both stay in view
  \param side -1 for the left goal, +1 for the right
*/
CameraPose goal( const int side,
                 const float ball_x,
                 const float ball_y );

/*!
  \brief straight above, without perspective, the whole ground image as the
  2D view fits it (the field's -y up on the screen), with 15% of the height
  left for the score board and the logos
*/
CameraPose top( const float aspect );

/*!
  \brief move from toward to by the fraction of the time step: after the
  time constant tau, 63% of the way (1 - e^-1), whatever the frame rate
  \param dt the time step (s)
*/
QVector3D smoothToward( const QVector3D & from,
                        const QVector3D & to,
                        const double dt,
                        const float tau = TIME_CONSTANT );

/*!
  \brief turn the free camera around its target by a drag of the mouse: a
  drag across the height of the view turns it once round. It stays above
  the ground (MAX_POLAR), and not quite straight above (MIN_POLAR).
  \param dx, dy the drag (pixels: right and down are positive)
  \param height the height of the view (pixels)
*/
void orbit( CameraPose & pose,
            const float dx,
            const float dy,
            const float height );

/*!
  \brief move the free camera and its target in the plane of the screen, so
  that the ground at the target follows the mouse
*/
void pan( CameraPose & pose,
          const float dx,
          const float dy,
          const float height );

/*!
  \brief move the free camera toward its target (scale < 1) or away (> 1),
  within MIN_DISTANCE and MAX_DISTANCE
*/
void dolly( CameraPose & pose,
            const float scale );

}

/*!
  \struct CameraSubject
  \brief what the cameras follow: the ball on the ground, and the selected
  player (for the close-up camera of the selected player)
*/
struct CameraSubject {
    float ball_x = 0.0f;
    float ball_y = 0.0f;
    bool has_player = false; //!< a player is selected and in the show
    float player_x = 0.0f;
    float player_y = 0.0f;
    const rcss::rcg::PlayerT * player = nullptr; //!< that player (interpolated), for the player camera
    float player_scale = 1.0f; //!< how tall that player is drawn, of a player of the default height (the player camera's eyes)
};

/*!
  \class CameraController
  \brief the camera of the 3D view: which one, where it is now, and how it
  moves from frame to frame. FieldView3D calls update() in every frame, and
  the mouse functions on input.

  The following cameras (broadcast, close-up, behind the goals) glide after
  the ball (the close-up camera of the selected player after the player,
  the ball's without one), the close-up ones closer behind
  (Cameras3D::closeupTimeConstant()); when the mode changes, the camera
  jumps to the new place at once. The free
  camera stays where the mouse put it. Moving the mouse on a following
  camera makes it the free camera, from where it was. The top camera does
  not take the mouse.

  The keys of the 2D view's zoom (Z, X; zoom()) bring any camera nearer or
  farther: the following ones keep following at the distance times the
  zoom, the top one shows the height of its view times the zoom (around the
  ball when nearer), and the free one moves toward what it looks at. A
  change of the camera sets the zoom back. The close-up cameras instead
  change their distance (setCloseup()), which is a setting that stays: the
  caller keeps it in the options (closeupDistance()).

  The player camera follows the selected player in its styles
  (setPlayerCamera(), PlayerCameraState); without a selected player, it is
  the broadcast camera. It does not take the mouse.
*/
class CameraController {
public:

    CameraController();

    CameraMode mode() const { return M_mode; }

    //! change the camera. The free camera starts where the camera was, or with the whole pitch after the top camera
    void setMode( const CameraMode mode );

    /*!
      \brief put the free camera at a viewpoint of the whole pitch, in the
      shape of the view at the next update(): the mode becomes free, from
      where the mouse moves it on
    */
    void viewFrom( const Viewpoint viewpoint );

    /*!
      \brief move the camera for a frame.
      \param dt the time since the last frame (s; MAX_STEP at most is used)
      \param aspect the width of the view divided by its height
      \param ball_x, ball_y the ball on the ground
      \return where the camera is
    */
    CameraPose update( const double dt,
                       const float aspect,
                       const CameraSubject & subject );

    //! update() with only the ball
    CameraPose update( const double dt,
                       const float aspect,
                       const float ball_x,
                       const float ball_y )
      {
          CameraSubject subject;
          subject.ball_x = ball_x;
          subject.ball_y = ball_y;
          return update( dt, aspect, subject );
      }

    /*!
      \brief how far from what they follow and how high the close-up cameras
      are (the options); they glide there
      \param distance (m), within the options' range
      \param elevation (degree), within the options' range
    */
    void setCloseup( const float distance,
                     const float elevation );

    //! the distance of the close-up cameras (zoom() changes it)
    float closeupDistance() const { return M_closeup_distance; }

    //! the camera does not move unless the ball does (it has arrived)
    bool settled() const { return M_settled; }

    /*!
      \brief jump to where the camera goes at the next update(), instead of
      gliding there, as after a change of the camera: the player camera
      starts again. The free and the top cameras stay as they are. An
      export calls it at its first frame, and at the start of each range
      (docs/plan/2026-11-22-03_frame-export.md 4.2).
    */
    void snap()
      {
          M_snap = true;
          M_settled = false;
      }

    //! the mouse moves the camera (all but the top camera and the player camera)
    bool takesMouse() const { return M_mode != CameraMode::Top && M_mode != CameraMode::Player; }

    //! the styles of the player camera (the options); a change starts it again at once
    void setPlayerCamera( const PlayerCameraOptions & options );

    //! the player camera's direction and field of view, for the tests
    const PlayerCameraState & playerCameraState() const { return M_player_camera; }

    /*!
      \brief turn, move or zoom by the mouse (Cameras3D::orbit(), pan(), dolly()).
      \return true if the mode changed to the free camera
    */
    bool orbit( const float dx, const float dy, const float height );
    bool pan( const float dx, const float dy, const float height );
    bool dolly( const float scale );

    /*!
      \brief zoom by the keys, as the 2D view (see the class).
      \param factor less than 1: nearer; more than 1: farther
    */
    void zoom( const float factor );

    //! back to the camera's own distance (the free camera: the whole pitch; the close-up ones: the default distance)
    void resetZoom();

    //! the zoom of the following and the top cameras (1: their own distance)
    float zoomFactor() const { return M_zoom; }

private:
    CameraMode M_mode;
    CameraPose M_pose; //!< where the camera is now
    bool M_fitted; //!< the free camera has been placed for the view (at the first update)
    bool M_snap; //!< jump to the next place instead of gliding
    bool M_settled;
    float M_aspect; //!< of the last update
    float M_zoom; //!< of the following and the top cameras (zoom())
    float M_closeup_distance; //!< of the close-up cameras (m)
    float M_closeup_elevation; //!< of the close-up cameras (degree)
    PlayerCameraOptions M_player_options; //!< the styles of the player camera
    PlayerCameraState M_player_camera; //!< where the player camera turns and how wide it sees
    bool M_has_viewpoint; //!< viewFrom() asked for M_viewpoint, placed at the next update()
    Viewpoint M_viewpoint;

    //! before a move by the mouse: false if the camera does not take it
    bool takeMouse( bool * changed );
};

#endif
