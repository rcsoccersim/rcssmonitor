// -*-c++-*-

/*!
  \file test_figures_3d.cpp
  \brief unit test of Figures3D (the players as human figures)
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

#include <QtTest>

#include "camera_mode.h"
#include "figure_actions.h"
#include "figures_3d.h"
#include "gait_table.h"
#include "options.h"
#include "scene_builder.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <memory>

namespace {

//! where a node of a figure is in the world
QVector3D
nodeAt( const Figures3D & figures,
        const FigureInstance & figure,
        const double time,
        const QString & name )
{
    std::vector< NodeTransform > local;
    figures.localPose( figure, time, local );
    std::vector< QMatrix4x4 > global;
    figures.model().globals( local, global );
    return ( figures.modelMatrix( figure ) * global[figures.model().nodeIndex( name )] ).column( 3 ).toVector3D();
}

//! where a node of a figure is in the world, of the figure's body
QVector3D
nodeAt2( const Figures3D & figures,
         const FigureInstance & figure,
         const double time,
         const QString & name )
{
    std::vector< QMatrix4x4 > world;
    figures.worldNodes( figure, time, world );
    return world[figures.model( figures.bodyOf( figure ) ).nodeIndex( name )].column( 3 ).toVector3D();
}

//! where the left foot is in the world: between the ankle and the toes, as analyzeGait() reads it
QVector3D
leftFoot( const Figures3D & figures,
          const FigureInstance & figure,
          const double time = 0.0 )
{
    return ( nodeAt( figures, figure, time, "foot_l" ) + nodeAt( figures, figure, time, "ball_l" ) ) * 0.5f;
}

//! the field angle (degree) that a pair of left and right nodes faces
float
facing( const QVector3D & left,
        const QVector3D & right )
{
    // facing a, the left is (sin a, -cos a) on the field, whose y is the world's z
    const QVector3D l = left - right;
    return std::atan2( l.x(), -l.z() ) * 180.0f / float( std::numbers::pi );
}

float
angleBetween( const float a,
              const float b )
{
    return std::remainder( a - b, 360.0f );
}

/*!
  a bundled pack with its forward clips only: the classic way (backward,
  the forward clips played backward; sideways, the hips turned), and the
  actions' poses made by Figures3D (no clips of them)
*/
FigurePack
forwardOnly( const char * id )
{
    FigurePack pack = *FigurePacks::builtin( id );
    pack.id += QStringLiteral( "-forward" );
    FigureMotionSpec & m = pack.motion;
    for ( FigureClipSpec * c : { &m.walk_back, &m.jog_back, &m.walk_left, &m.walk_right, &m.jog_left, &m.jog_right,
                                 &m.kick, &m.kick_tap, &m.kick_pass, &m.kick_shot, &m.tackle, &m.tackle_up,
                                 &m.fall, &m.get_up, &m.catch_low, &m.catch_high, &m.dive_left, &m.dive_right } )
    {
        *c = FigureClipSpec();
        c->given = false;
    }
    return pack;
}

//! a figure 2.22 m high (1.2 times a person's height) unless told
FigureInstance
figureAt( const int player,
          const float x,
          const float y,
          const float body,
          const float height = 2.22f )
{
    return FigureInstance{ player, x, y, body, height, QVector4D( 1.0f, 0.0f, 0.0f, 1.0f ) };
}

}

/*!
  \brief unit test of Figures3D
*/
class TestFigures3D
    : public QObject {
    Q_OBJECT

private:
    Figures3D M_figures; //!< the bundled Mannequin: with clips of walking backward and sideways
    Figures3D M_forward; //!< the Mannequin with its forward clips only (the classic way), the actions made by Figures3D

private slots:

    void initTestCase()
      {
          QVERIFY2( M_figures.load(), qPrintable( M_figures.error() ) );
          QVERIFY( M_figures.ready() );
          QVERIFY( M_figures.load() ); // once
          QVERIFY2( M_forward.setPack( forwardOnly( "mannequin" ) ), qPrintable( M_forward.error() ) );
          QVERIFY( ! M_forward.gaitWays().directional() );
      }

    /*!
      the option of the player model: simple by default, else a figure
      pack's name (any, whether there is such a pack or not), the
      mannequin's name before for the Mannequin
    */
    void option()
      {
          QCOMPARE( QString( Options::PLAYER_MODEL_3D ), QString( "simple" ) );
          QCOMPARE( normalizedPlayerModel( "mannequin" ), QString( "mannequin" ) );
          QCOMPARE( normalizedPlayerModel( "human" ), QString( "human" ) );
          QCOMPARE( normalizedPlayerModel( "figure" ), QString( "mannequin" ) ); // the mannequin's name before
          QCOMPARE( normalizedPlayerModel( "" ), QString( "simple" ) );
          QCOMPARE( normalizedPlayerModel( " robot " ), QString( "robot" ) );
          {
              Options & opt = Options::instance();
              const QString before = opt.playerModel3D();
              opt.setPlayerModel3D( "figure" );
              QCOMPARE( opt.playerModel3D(), QString( "mannequin" ) );
              QVERIFY( opt.figures3D() );
              opt.setPlayerModel3D( QString() );
              QCOMPARE( opt.playerModel3D(), QString( "simple" ) );
              QVERIFY( ! opt.figures3D() );
              opt.setPlayerModel3D( "my pack" );
              QCOMPARE( opt.playerModel3D(), QString( "my pack" ) );
              QVERIFY( opt.figures3D() );
              opt.setPlayerModel3D( before );
          }
          // the human bodies: mixed by default
          QCOMPARE( Options::FIGURE_BODIES_3D, FigureBodies::Mixed );
          FigureBodies b = FigureBodies::Mixed;
          QVERIFY( figureBodiesFromName( "female", &b ) );
          QCOMPARE( b, FigureBodies::Female );
          QVERIFY( figureBodiesFromName( "male", &b ) );
          QCOMPARE( b, FigureBodies::Male );
          QVERIFY( ! figureBodiesFromName( "other", &b ) );
          QCOMPARE( b, FigureBodies::Male );
          QCOMPARE( figureBodiesName( FigureBodies::Mixed ), QString( "mixed" ) );
          QCOMPARE( M_figures.jerseyMaterials(), QStringList( { "M_Main" } ) );

          // the scale of the figures: life size by default, kept within its range
          Options & opt = Options::instance();
          QCOMPARE( Options::FIGURE_SCALE_3D, 1.0 );
          opt.setFigureScale3D( 3.0 );
          QCOMPARE( opt.figureScale3D(), Options::MAX_FIGURE_SCALE_3D );
          opt.setFigureScale3D( 0.1 );
          QCOMPARE( opt.figureScale3D(), Options::MIN_FIGURE_SCALE_3D );
          opt.setFigureScale3D( Options::FIGURE_SCALE_3D );
      }

    /*!
      a figure stands on the ground at its player, 1.2 times a person's
      height, facing the body direction
    */
    void placed()
      {
          const FigureInstance f = figureAt( 3, 10.0f, -5.0f, 30.0f );
          // the lowest point of the model at rest on the ground at the player
          const QVector3D foot = M_figures.modelMatrix( f ).map( QVector3D( 0.0f, M_figures.model().min_y, 0.0f ) );
          QVERIFY( ( foot - QVector3D( 10.0f, 0.0f, -5.0f ) ).length() < 1.0e-4f );
          // as high as the figure's height, each its own
          for ( const float height : { 1.85f, 2.22f, 2.5f } )
          {
              const FigureInstance g = figureAt( 3, 10.0f, -5.0f, 30.0f, height );
              const QVector3D top = M_figures.modelMatrix( g ).map( QVector3D( 0.0f, M_figures.model().max_y, 0.0f ) );
              QVERIFY( std::fabs( top.y() - height ) < 1.0e-3f );
              const QVector3D low = M_figures.modelMatrix( g ).map( QVector3D( 0.0f, M_figures.model().min_y, 0.0f ) );
              QVERIFY( std::fabs( low.y() ) < 1.0e-4f );
          }

          // standing: the head high, the feet low
          const QVector3D head = nodeAt( M_figures, f, 0.0, "Head" );
          QVERIFY2( head.y() > 1.7f && head.y() < 2.2f, qPrintable( QString::number( head.y() ) ) );
          QVERIFY( nodeAt( M_figures, f, 0.0, "foot_l" ).y() < 0.3f );

          // facing the body direction (from +x toward +y on the field, which
          // is the world's +z): the toes ahead of the ankles, the left foot
          // to the left (toward -90 degrees from the body direction)
          for ( const float body : { 0.0f, 30.0f, 135.0f, -100.0f } )
          {
              const FigureInstance g = figureAt( 3, 10.0f, -5.0f, body );
              const float rad = body * float( std::numbers::pi ) / 180.0f;
              const QVector3D ahead( std::cos( rad ), 0.0f, std::sin( rad ) );
              const QVector3D left( std::sin( rad ), 0.0f, -std::cos( rad ) );
              const QVector3D toes = nodeAt( M_figures, g, 0.0, "ball_l" ) - nodeAt( M_figures, g, 0.0, "foot_l" );
              QVERIFY2( QVector3D::dotProduct( toes, ahead ) > 0.05f, qPrintable( QString::number( body ) ) );
              const QVector3D side = nodeAt( M_figures, g, 0.0, "thigh_l" ) - nodeAt( M_figures, g, 0.0, "thigh_r" );
              QVERIFY2( QVector3D::dotProduct( side, left ) > 0.1f, qPrintable( QString::number( body ) ) );
          }
      }

    /*!
      the skin matrices: as many as the joints of each figure, putting a
      joint's own point where its node is; the same for the same time, and
      the players at their own points of the idle clip
    */
    void pose()
      {
          SceneContent content;
          content.figures.push_back( figureAt( 0, 0.0f, 0.0f, 0.0f ) );
          content.figures.push_back( figureAt( 5, 20.0f, 3.0f, 90.0f ) );
          M_figures.pose( content, 12.3 );
          const std::size_t floats = std::size_t( M_figures.model().jointCount() ) * 16;
          QCOMPARE( content.figure_joints.size(), 2 * floats );

          // the joint of the head: its skin matrix takes the joint's point
          // at bind (the inverse of its inverse bind matrix) to the head
          const GltfModel & m = M_figures.model();
          const int head = m.nodeIndex( "Head" );
          const int joint = int( std::find( m.joint_nodes.begin(), m.joint_nodes.end(), head ) - m.joint_nodes.begin() );
          for ( int k = 0; k < 2; ++k )
          {
              const QMatrix4x4 skin = QMatrix4x4( &content.figure_joints[k * floats + joint * 16] ).transposed();
              const QVector3D bind = m.inverse_bind[joint].inverted().column( 3 ).toVector3D();
              QVERIFY( ( skin.map( bind ) - nodeAt( M_figures, content.figures[k], 12.3, "Head" ) ).length() < 1.0e-3f );
          }

          // the same time, the same pose (the log decides it, not the draws)
          const std::vector< float > first = content.figure_joints;
          M_figures.pose( content, 12.3 );
          QVERIFY( content.figure_joints == first );

          // the idle clip moves with the time, each player at its own point of it
          const FigureInstance a = figureAt( 0, 0.0f, 0.0f, 0.0f );
          const FigureInstance b = figureAt( 1, 0.0f, 0.0f, 0.0f );
          const QVector3D hand_a = nodeAt( M_figures, a, 1.0, "hand_l" );
          QVERIFY( ( hand_a - nodeAt( M_figures, a, 1.7, "hand_l" ) ).length() > 1.0e-4f );
          QVERIFY( ( hand_a - nodeAt( M_figures, b, 1.0, "hand_l" ) ).length() > 1.0e-4f );
          QVERIFY( ( hand_a - nodeAt( M_figures, b, 1.0 - Figures3D::IDLE_OFFSET, "hand_l" ) ).length() < 1.0e-4f );

          // standing still (no motion): the idle clip, as above
          FigureInstance still = figureAt( 0, 0.0f, 0.0f, 0.0f );
          still.motion.gait = 0.37; // walked, but not moving now
          QVERIFY( ( nodeAt( M_figures, still, 1.0, "hand_l" ) - hand_a ).length() < 1.0e-5f );

          // no figures, no matrices, no heads
          content.figures.clear();
          M_figures.pose( content, 1.0 );
          QVERIFY( content.figure_joints.empty() );
          QVERIFY( content.figure_heads.empty() );
      }

    /*!
      the center of the head, where the line to the focus point starts
      (docs/plan/2026-12-02-00_focus-line-head.md 4.1): pose() puts it for
      each figure, moved with the head bone; in the head drawn (above the
      bone at the base of the neck, ahead of it, below the top); turned with
      the neck and carried with the lean, not straight above the player; the
      human bodies' too, their hairstyles left out
    */
    void headCenter()
      {
          //! where pose() puts the center of a figure's head, and the head bone
          auto posed = []( const Figures3D & figures,
                           const FigureInstance & f,
                           QVector3D * bone )
              {
                  SceneContent content;
                  content.figures.push_back( f );
                  figures.pose( content, 0.0 );
                  *bone = nodeAt2( figures, f, 0.0, "Head" );
                  return ( content.figure_heads.size() == 1 && content.figure_heads[0].player == f.player
                           ? content.figure_heads[0].center
                           : QVector3D( 0.0f, -100.0f, 0.0f ) );
              };
          //! the field angle of a vector across
          auto across = []( const QVector3D & v ) { return std::atan2( v.z(), v.x() ) * 180.0f / float( std::numbers::pi ); };

          // each figure's, the body's center moved with its head bone
          const FigureInstance f = figureAt( 3, 10.0f, -5.0f, 30.0f ); // 2.22 m
          SceneContent content;
          content.figures.push_back( f );
          content.figures.push_back( figureAt( 7, 0.0f, 0.0f, 0.0f ) );
          M_figures.pose( content, 0.0 );
          QCOMPARE( content.figure_heads.size(), std::size_t( 2 ) );
          QCOMPARE( content.figure_heads[0].player, 3 );
          QCOMPARE( content.figure_heads[1].player, 7 );
          QVector3D local;
          QVERIFY( ! M_figures.headCenterOf( 1, &local ) ); // no such body
          QVERIFY( M_figures.headCenterOf( 0, &local ) );
          std::vector< QMatrix4x4 > world;
          M_figures.worldNodes( f, 0.0, world );
          const QMatrix4x4 & head = world[M_figures.model().nodeIndex( "Head" )];
          const QVector3D center = content.figure_heads[0].center;
          QVERIFY( ( head.map( local ) - center ).length() < 1.0e-4f );

          // in the head drawn: above the bone, below the top, a little ahead
          const float rad = f.body * float( std::numbers::pi ) / 180.0f;
          const QVector3D ahead( std::cos( rad ), 0.0f, std::sin( rad ) );
          const QVector3D d = center - head.column( 3 ).toVector3D();
          QVERIFY2( d.y() > 0.1f && d.y() < 0.2f, qPrintable( QString::number( d.y() ) ) );
          QVERIFY2( f.height - center.y() > 0.15f && f.height - center.y() < 0.3f, qPrintable( QString::number( center.y() ) ) );
          QVERIFY2( std::hypot( d.x(), d.z() ) < 0.06f, qPrintable( QString::number( std::hypot( d.x(), d.z() ) ) ) );
          QVERIFY2( QVector3D::dotProduct( d, ahead ) > 0.01f, qPrintable( QString::number( QVector3D::dotProduct( d, ahead ) ) ) );

          // the neck turned: the center turns about the bone as far
          FigureInstance turned = f;
          turned.actions.neck = 60.0f;
          QVector3D bone;
          const QVector3D d_turned = posed( M_figures, turned, &bone ) - bone;
          QVERIFY2( std::fabs( angleBetween( across( d_turned ), across( d ) ) - 60.0f ) < 10.0f,
                    qPrintable( QString::number( angleBetween( across( d_turned ), across( d ) ) ) ) );

          // leaning forward as it speeds up: the center goes ahead with the
          // head, not straight above the player
          FigureInstance lean = f;
          lean.motion.ax = 20.0f * std::cos( rad );
          lean.motion.ay = 20.0f * std::sin( rad );
          const QVector3D leaning = posed( M_figures, lean, &bone );
          const QVector3D from_player = leaning - QVector3D( f.x, leaning.y(), f.y );
          QVERIFY2( QVector3D::dotProduct( from_player, ahead ) > 0.2f,
                    qPrintable( QString::number( QVector3D::dotProduct( from_player, ahead ) ) ) );
          QVERIFY( ( leaning - bone ).length() < 0.25f );

          // the human bodies: in their heads too
          Figures3D human;
          QVERIFY2( human.setPack( *FigurePacks::builtin( "human" ) ), qPrintable( human.error() ) );
          for ( int body = 0; body < 2; ++body )
          {
              FigureInstance h = figureAt( 3, 0.0f, 0.0f, 0.0f, 1.85f ); // facing +x
              h.look.body = body;
              const QVector3D c = posed( human, h, &bone );
              const QVector3D e = c - bone;
              const QString where = QString( "body %1: %2 %3 %4" ).arg( body ).arg( e.x() ).arg( e.y() ).arg( e.z() );
              QVERIFY2( e.y() > 0.05f && e.y() < 0.15f, qPrintable( where ) );
              QVERIFY2( h.height - c.y() > 0.12f && h.height - c.y() < 0.3f, qPrintable( where ) );
              QVERIFY2( std::hypot( e.x(), e.z() ) < 0.06f, qPrintable( where ) );
              QVERIFY2( e.x() > 0.01f, qPrintable( where ) );
          }

          // the woman's long hair (Hair_Long), if it were counted, would pull
          // the center back: it is left out
          QVector3D without, with_hair;
          QVERIFY( human.headCenterOf( 1, &without ) );
          QVERIFY( Figures3D::headCenter( human.model( 1 ), human.rig( 1 ), FigureBodySpec(), &with_hair ) );
          FigureInstance woman = figureAt( 3, 0.0f, 0.0f, 0.0f, 1.85f );
          woman.look.body = 1;
          human.worldNodes( woman, 0.0, world );
          const QMatrix4x4 & woman_head = world[human.model( 1 ).nodeIndex( "Head" )];
          const float back = woman_head.map( without ).x() - woman_head.map( with_hair ).x();
          QVERIFY2( back > 0.01f, qPrintable( QString::number( back ) ) );
      }

    /*!
      the clips of walking and running, read from their motions: slowest
      first, the left foot down at the start of the gait and the right one
      half a cycle later; not the idle clip
    */
    void gaitClips()
      {
          const std::vector< GaitClip > & gaits = M_figures.gaitClips();
          QCOMPARE( gaits.size(), std::size_t( 3 ) );
          const GltfModel & m = M_figures.model();
          QCOMPARE( m.clips[gaits[0].clip].name, QString( "Walk_Loop" ) );
          QCOMPARE( m.clips[gaits[1].clip].name, QString( "Jog_Fwd_Loop" ) );
          QCOMPARE( m.clips[gaits[2].clip].name, QString( "Sprint_Loop" ) );
          // a person's walk, and a sprint
          QVERIFY2( gaits[0].speed > 0.7f && gaits[0].speed < 1.3f, qPrintable( QString::number( gaits[0].speed ) ) );
          QVERIFY2( gaits[2].speed > 6.0f && gaits[2].speed < 10.0f, qPrintable( QString::number( gaits[2].speed ) ) );
          QVERIFY( gaits[0].speed < gaits[1].speed && gaits[1].speed < gaits[2].speed );

          const std::vector< GaitStride > strides = M_figures.strides();
          QCOMPARE( strides.size(), gaits.size() );
          for ( std::size_t k = 0; k < gaits.size(); ++k )
          {
              const GaitClip & g = gaits[k];
              QCOMPARE( g.duration, m.clips[g.clip].duration );
              QVERIFY( g.contact >= 0.0f && g.contact < g.duration );
              QVERIFY( g.down > 0.0f && g.down < g.duration );
              QCOMPARE( strides[k].speed, g.speed );
              QCOMPARE( strides[k].stride, g.speed * g.duration );
              // in the middle of its time down, the left foot is lower than
              // the right one; half a cycle later, the other way
              for ( const float half : { 0.0f, 0.5f } )
              {
                  std::vector< NodeTransform > local = m.rest;
                  m.sample( m.clips[g.clip], g.contact + 0.5f * g.down + half * g.duration, local );
                  std::vector< QMatrix4x4 > global;
                  m.globals( local, global );
                  const float left = global[m.nodeIndex( "foot_l" )].column( 3 ).y();
                  const float right = global[m.nodeIndex( "foot_r" )].column( 3 ).y();
                  QVERIFY2( half == 0.0f ? left < right : right < left,
                            qPrintable( m.clips[g.clip].name + " " + QString::number( half ) ) );
              }
          }

          // the time of a phase: from the left foot coming down
          GaitClip clip;
          clip.contact = 0.3f;
          clip.duration = 1.2f;
          QCOMPARE( clip.timeAt( 0.0f ), 0.3f );
          QVERIFY( std::fabs( clip.timeAt( 0.5f ) - 0.9f ) < 1.0e-6f );

          // a walk starting elsewhere in its cycle (its keys turned round by
          // 0.4 s): the foot comes down 0.4 s earlier, as fast
          {
              GltfModel turned = m;
              GltfModel::Clip & walk = turned.clips[gaits[0].clip];
              const float shift = 0.4f;
              for ( GltfModel::NodeChannels & node : walk.nodes )
              {
                  for ( GltfModel::Channel * ch : { &node.t, &node.r, &node.s } )
                  {
                      for ( float & time : ch->times )
                      {
                          time = std::fmod( time - shift + walk.duration, walk.duration );
                      }
                      // the keys in time order again
                      const int width = ( ch == &node.r ? 4 : 3 );
                      std::vector< std::pair< float, std::vector< float > > > keys;
                      for ( std::size_t k = 0; k < ch->times.size(); ++k )
                      {
                          keys.push_back( { ch->times[k], std::vector< float >( ch->values.begin() + k * width,
                                                                               ch->values.begin() + ( k + 1 ) * width ) } );
                      }
                      std::stable_sort( keys.begin(), keys.end(),
                                        []( const auto & a, const auto & b ) { return a.first < b.first; } );
                      ch->times.clear();
                      ch->values.clear();
                      for ( const auto & key : keys )
                      {
                          ch->times.push_back( key.first );
                          ch->values.insert( ch->values.end(), key.second.begin(), key.second.end() );
                      }
                  }
              }
              HumanoidRig rig;
              QVERIFY( rig.build( turned, quaterniusBoneNames() ) );
              GaitClip later;
              QVERIFY( Figures3D::analyzeGait( turned, rig, gaits[0].clip, &later ) );
              const float moved = std::remainder( gaits[0].contact - later.contact - shift, walk.duration );
              QVERIFY2( std::fabs( moved ) < 0.05f, qPrintable( QString::number( later.contact ) ) );
              QVERIFY( std::fabs( later.speed - gaits[0].speed ) < 0.05f * gaits[0].speed );
          }

          // standing does not walk
          GaitClip idle;
          QVERIFY( ! Figures3D::analyzeGait( m, M_figures.rig(), m.clipIndex( "Idle_Loop" ), &idle ) );
          QVERIFY( ! Figures3D::analyzeGait( m, M_figures.rig(), -1, &idle ) );
      }

    //! how the clips are mixed by the speed
    void mixAt()
      {
          const std::vector< GaitClip > & g = M_figures.gaitClips();
          Figures3D::Mix mix = M_figures.mixAt( 0.0f );
          QCOMPARE( mix.moving, 0.0f );
          mix = M_figures.mixAt( 0.4f * g[0].speed ); // half of MOVING_FULL
          QVERIFY( std::fabs( mix.moving - 0.5f ) < 1.0e-5f );
          QCOMPARE( mix.from, 0 );
          QCOMPARE( mix.to, 0 );
          mix = M_figures.mixAt( g[0].speed );
          QCOMPARE( mix.moving, 1.0f );
          QCOMPARE( mix.from, 0 );
          QCOMPARE( mix.t, 0.0f );
          mix = M_figures.mixAt( 0.25f * g[1].speed + 0.75f * g[2].speed );
          QCOMPARE( mix.from, 1 );
          QCOMPARE( mix.to, 2 );
          QVERIFY( std::fabs( mix.t - 0.75f ) < 1.0e-4f );
          mix = M_figures.mixAt( g[2].speed + 3.0f );
          QCOMPARE( mix.from, 2 );
          QCOMPARE( mix.to, 2 );
      }

    /*!
      the poses between: below a walk, between standing and walking; between
      two clips' speeds, between their poses (the hand somewhere else than
      in either)
    */
    void mixed()
      {
          const std::vector< GaitClip > & g = M_figures.gaitClips();
          auto hand = [&]( const float speed )
              {
                  FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f );
                  f.motion.gait = 0.2;
                  f.motion.vx = speed;
                  return nodeAt( M_figures, f, 1.0, "hand_l" );
              };
          for ( const float between : { 0.5f * Figures3D::MOVING_FULL * g[0].speed, 0.5f * ( g[1].speed + g[2].speed ) } )
          {
              const float slower = ( between < g[0].speed ? 0.0f : g[1].speed );
              const float faster = ( between < g[0].speed ? g[0].speed : g[2].speed );
              const QVector3D h = hand( between );
              QVERIFY2( ( h - hand( slower ) ).length() > 0.02f, qPrintable( QString::number( between ) ) );
              QVERIFY2( ( h - hand( faster ) ).length() > 0.02f, qPrintable( QString::number( between ) ) );
              // nearer to the two than they are to each other
              QVERIFY( ( h - hand( slower ) ).length() < ( hand( faster ) - hand( slower ) ).length() );
          }
      }

    /*!
      the feet do not slide: going at a clip's speed, the left foot stays
      where it came down in the middle half of its time down, for a figure
      of a person's height and a taller one (longer strides), forward and
      backward (the classic way: the clips played backward)
    */
    void feetStay()
      {
          for ( const GaitClip & g : M_forward.gaitClips() )
          {
              const QString name = M_forward.model().clips[g.clip].name;
              for ( const float height : { SceneBuilder::PERSON_HEIGHT, 2.22f } )
              {
                  for ( const float way : { 1.0f, -1.0f } )
                  {
                      // a stride for the figure's height, the phase from the gait
                      const float scale = height / SceneBuilder::PERSON_HEIGHT;
                      float low = 1.0e9f, high = -1.0e9f;
                      for ( int k = 0; k <= 10; ++k )
                      {
                          const float phase = ( 0.25f + 0.05f * k ) * g.down / g.duration; // within the time down
                          const double gait = ( way > 0.0f ? phase : phase - 1.0f ) * scale; // backward: from the end
                          const float along = float( gait ) * g.stride();
                          FigureInstance f = figureAt( 0, 3.0f + along * 0.6f, -2.0f + along * 0.8f, 53.13f, height );
                          f.motion.gait = gait;
                          f.motion.vx = way * g.speed * 0.6f;
                          f.motion.vy = way * g.speed * 0.8f;
                          if ( way < 0.0f ) f.body = 53.13f; // still facing the same way
                          const QVector3D foot = leftFoot( M_forward, f );
                          const float d = foot.x() * 0.6f + foot.z() * 0.8f; // along the way
                          low = std::min( low, d );
                          high = std::max( high, d );
                      }
                      QVERIFY2( high - low < 0.06f * scale,
                                qPrintable( name + QString( " height %1 way %2: %3 m" ).arg( height ).arg( way ).arg( high - low ) ) );
                  }
              }
          }
      }

    /*!
      the same through the gait table: a player going steadily at the
      jog's speed, drawn between the frames; and backward at the walk's
      (the classic way)
    */
    void feetStayOnTheLog()
      {
          const std::vector< GaitClip > & gaits = M_forward.gaitClips();
          for ( const int which : { 1, 0 } )
          {
              const GaitClip & g = gaits[which];
              const float way = ( which == 0 ? -1.0f : 1.0f );
              DispCont frames;
              for ( int i = 0; i < 60; ++i )
              {
                  auto d = std::make_shared< rcss::rcg::DispInfoT >();
                  rcss::rcg::PlayerT & p = d->show_.player_[0];
                  p.side_ = 'l';
                  p.unum_ = 1;
                  p.state_ = 1;
                  p.x_ = way * g.speed * 0.1f * i;
                  p.body_ = 0.0f;
                  frames.push_back( d );
              }
              GaitTable table;
              table.setWays( M_forward.gaitWays() );
              table.update( frames, 0.1 );

              // drawn 20 times a cycle; the first time the left foot is in
              // the middle of its time down
              float low = 1.0e9f, high = -1.0e9f;
              int down = 0;
              for ( int k = 200; k < 800; ++k )
              {
                  const std::size_t index = k / 20;
                  const double alpha = ( k % 20 ) / 20.0;
                  FigureInstance f = figureAt( 0, way * g.speed * 0.1f * float( index + alpha ), 0.0f, 0.0f, SceneBuilder::PERSON_HEIGHT );
                  f.motion = table.motion( 0, index, index + 1, alpha );
                  const double phase = ( f.motion.gait - std::floor( f.motion.gait ) ) * g.duration;
                  const bool in = ( phase > 0.3 * g.down && phase < 0.7 * g.down );
                  if ( ! in )
                  {
                      if ( down > 0 ) break;
                      continue;
                  }
                  ++down;
                  const float x = leftFoot( M_forward, f ).x();
                  low = std::min( low, x );
                  high = std::max( high, x );
              }
              QVERIFY( down > 3 );
              QVERIFY2( high - low < 0.06f, qPrintable( QString::number( high - low ) ) );
          }
      }

    /*!
      going diagonally, the hips turn toward the way, the chest keeps the
      body direction; straight forward or sideways, no turn (the classic
      way; with sideways clips, no turn: waysTwist())
    */
    void twist()
      {
          const float speed = M_forward.gaitClips()[1].speed;
          auto facings = [&]( const float way, float * hips, float * chest )
              {
                  FigureInstance f = figureAt( 0, 0.0f, 0.0f, 20.0f );
                  f.motion.gait = 0.3;
                  const float rad = ( 20.0f + way ) * float( std::numbers::pi ) / 180.0f;
                  f.motion.vx = speed * std::cos( rad );
                  f.motion.vy = speed * std::sin( rad );
                  *hips = facing( nodeAt( M_forward, f, 0.0, "thigh_l" ), nodeAt( M_forward, f, 0.0, "thigh_r" ) );
                  *chest = facing( nodeAt( M_forward, f, 0.0, "upperarm_l" ), nodeAt( M_forward, f, 0.0, "upperarm_r" ) );
                  return M_forward.twistOf( f );
              };
          float hips0, chest0;
          QCOMPARE( facings( 0.0f, &hips0, &chest0 ), 0.0f );
          for ( const float way : { 45.0f, -45.0f, 135.0f, 90.0f } )
          {
              float hips, chest;
              const float twist = facings( way, &hips, &chest );
              const float expected = Figures3D::TWIST_MAX * std::sin( 2.0f * way * float( std::numbers::pi ) / 180.0f );
              QVERIFY2( std::fabs( twist - expected ) < 1.0e-3f, qPrintable( QString::number( twist ) ) );
              QVERIFY2( std::fabs( angleBetween( hips, hips0 ) - expected ) < 1.0f,
                        qPrintable( QString( "%1: hips %2" ).arg( way ).arg( angleBetween( hips, hips0 ) ) ) );
              QVERIFY2( std::fabs( angleBetween( chest, chest0 ) ) < 1.0f,
                        qPrintable( QString( "%1: chest %2" ).arg( way ).arg( angleBetween( chest, chest0 ) ) ) );
          }
          // slower than a walk, less
          FigureInstance slow = figureAt( 0, 0.0f, 0.0f, 0.0f );
          slow.motion.vx = slow.motion.vy = 0.1f;
          QVERIFY( M_forward.twistOf( slow ) < 0.5f * Figures3D::TWIST_MAX );
      }

    /*!
      the bundled clips by the way: forward the Mannequin's; backward the
      walk and the jog of 100STYLE, then the forward jog and sprint played
      backward; to the right the walk of 100STYLE and its jog to the left
      mirrored; to the left the walk mirrored and the jog. A pack of the
      forward clips only: none of the other ways.
    */
    void ways()
      {
          const GltfModel & m = M_figures.motionModel();
          auto names = [&]( const int way ) {
              QStringList n;
              for ( const GaitClip & g : M_figures.wayClips( way ) ) n << m.clips[g.clip].name + ( g.reverse ? " <" : "" );
              return n;
          };
          QCOMPARE( names( GaitWays::Forward ), QStringList( { "Walk_Loop", "Jog_Fwd_Loop", "Sprint_Loop" } ) );
          QCOMPARE( names( GaitWays::Backward ), QStringList( { "WalkBack.bvh", "JogBack.bvh", "Jog_Fwd_Loop <", "Sprint_Loop <" } ) );
          QCOMPARE( names( GaitWays::Right ), QStringList( { "WalkRight.bvh", "JogLeft.bvh (mirrored)" } ) );
          QCOMPARE( names( GaitWays::Left ), QStringList( { "WalkRight.bvh (mirrored)", "JogLeft.bvh" } ) );
          QVERIFY( M_figures.wayClips( 4 ).empty() );
          for ( int w = 0; w < 4; ++w )
          {
              const std::vector< GaitClip > & clips = M_figures.wayClips( w );
              for ( std::size_t k = 1; k < clips.size(); ++k ) QVERIFY( clips[k - 1].speed < clips[k].speed );
              for ( const GaitClip & g : clips )
              {
                  QVERIFY( g.contact >= 0.0f && g.contact < g.duration );
                  QVERIFY( g.down > 0.0f && g.down < g.duration );
              }
          }
          // slow, as people walk and jog backward and sideways (m/s)
          const std::vector< GaitClip > & back = M_figures.wayClips( GaitWays::Backward );
          QVERIFY2( back[0].speed > 0.4f && back[0].speed < 0.8f, qPrintable( QString::number( back[0].speed ) ) );
          QVERIFY2( back[1].speed > 0.8f && back[1].speed < 1.3f, qPrintable( QString::number( back[1].speed ) ) );
          for ( const int w : { int( GaitWays::Right ), int( GaitWays::Left ) } )
          {
              const std::vector< GaitClip > & side = M_figures.wayClips( w );
              QVERIFY2( side[0].speed > 0.3f && side[0].speed < 0.7f, qPrintable( QString::number( side[0].speed ) ) );
              QVERIFY2( side[1].speed > 1.0f && side[1].speed < 1.8f, qPrintable( QString::number( side[1].speed ) ) );
          }
          // a mirrored clip as fast as the one it mirrors, as long
          QVERIFY( std::fabs( M_figures.wayClips( GaitWays::Left )[0].speed / M_figures.wayClips( GaitWays::Right )[0].speed - 1.0f ) < 0.02f );
          QVERIFY( std::fabs( M_figures.wayClips( GaitWays::Right )[1].speed / M_figures.wayClips( GaitWays::Left )[1].speed - 1.0f ) < 0.02f );
          QCOMPARE( M_figures.wayClips( GaitWays::Left )[0].duration, M_figures.wayClips( GaitWays::Right )[0].duration );
          // the forward ones played backward: as fast, as long
          QCOMPARE( back[2].clip, M_figures.gaitClips()[1].clip );
          QCOMPARE( back[2].speed, M_figures.gaitClips()[1].speed );

          // the strides for the gait table
          const GaitWays ways = M_figures.gaitWays();
          QVERIFY( ways.directional() );
          QVERIFY( ways.sideways() );
          for ( int w = 0; w < 4; ++w )
          {
              QCOMPARE( ways.strides[w].size(), M_figures.wayClips( w ).size() );
              for ( std::size_t k = 0; k < ways.strides[w].size(); ++k )
              {
                  QCOMPARE( ways.strides[w][k].speed, M_figures.wayClips( w )[k].speed );
                  QCOMPARE( ways.strides[w][k].stride, M_figures.wayClips( w )[k].stride() );
              }
          }
          QCOMPARE( ways.strides[GaitWays::Forward].size(), M_figures.strides().size() );

          // the forward clips only: the classic way
          for ( const int w : { int( GaitWays::Right ), int( GaitWays::Backward ), int( GaitWays::Left ) } )
          {
              QVERIFY( M_forward.wayClips( w ).empty() );
          }
          QCOMPARE( M_forward.wayClips( GaitWays::Forward ).size(), std::size_t( 3 ) );
      }

    /*!
      a clip played backward: the left foot comes down at the phase 0
      where it leaves the ground played forward, the phase going back
      through the clip
    */
    void reversed()
      {
          GaitClip clip;
          clip.contact = 0.3f;
          clip.down = 0.5f;
          clip.duration = 1.2f;
          clip.reverse = true;
          QCOMPARE( clip.timeAt( 0.0f ), 0.8f );
          QVERIFY( std::fabs( clip.timeAt( 0.25f ) - 0.5f ) < 1.0e-6f );
          QVERIFY( std::fabs( clip.timeAt( 1.0f ) - ( 0.8f - 1.2f ) ) < 1.0e-6f );
          // the bundled jog played backward: its left foot down from the phase 0 to its time down
          const GaitClip & g = M_figures.wayClips( GaitWays::Backward )[2];
          QVERIFY( g.reverse );
          const GltfModel & m = M_figures.motionModel();
          auto leftLower = [&]( const float phase ) {
              std::vector< NodeTransform > local = m.rest;
              m.sample( m.clips[g.clip], g.timeAt( phase ), local );
              std::vector< QMatrix4x4 > global;
              m.globals( local, global );
              return global[m.nodeIndex( "foot_l" )].column( 3 ).y() < global[m.nodeIndex( "foot_r" )].column( 3 ).y();
          };
          QVERIFY( leftLower( 0.5f * g.down / g.duration ) );
          QVERIFY( ! leftLower( 0.5f * g.down / g.duration + 0.5f ) );
      }

    /*!
      with clips of other ways, the feet do not slide: going straight each
      way at the speed of each of its clips (and of the forward ones played
      backward), for a figure of a person's height and a taller one, the
      left foot stays where it came down in the middle half of its time
      down; going diagonally, mixed, it slides a little
    */
    void feetStayWays()
      {
          const GaitWays ways = M_figures.gaitWays();
          const float body = 30.0f;
          auto spread = [&]( const float toward,
                             const float speed,
                             const float height,
                             const double from,
                             const double to ) {
              const float rad = ( body + toward ) * float( std::numbers::pi ) / 180.0f;
              const QVector3D way( std::cos( rad ), 0.0f, std::sin( rad ) );
              const float stride = ways.mixAt( speed, toward * float( std::numbers::pi ) / 180.0f ).stride;
              const float scale = height / SceneBuilder::PERSON_HEIGHT;
              QVector3D low( 1.0e9f, 0.0f, 1.0e9f ), high( -1.0e9f, 0.0f, -1.0e9f );
              for ( int k = 0; k <= 10; ++k )
              {
                  const double phase = from + ( to - from ) * k / 10.0;
                  const double gait = phase * scale;
                  const float along = float( gait ) * stride;
                  FigureInstance f = figureAt( 0, 3.0f + along * way.x(), -2.0f + along * way.z(), body, height );
                  f.motion.gait = gait;
                  f.motion.vx = way.x() * speed;
                  f.motion.vy = way.z() * speed;
                  const QVector3D foot = leftFoot( M_figures, f );
                  const float a = foot.x() * way.x() + foot.z() * way.z(); // along the way
                  const float c = foot.z() * way.x() - foot.x() * way.z(); // across it
                  low = QVector3D( std::min( low.x(), a ), 0.0f, std::min( low.z(), c ) );
                  high = QVector3D( std::max( high.x(), a ), 0.0f, std::max( high.z(), c ) );
              }
              return std::max( high.x() - low.x(), high.z() - low.z() );
          };
          const float toward[4] = { 0.0f, 90.0f, 180.0f, -90.0f };
          for ( int w = 1; w < 4; ++w )
          {
              for ( const GaitClip & g : M_figures.wayClips( w ) )
              {
                  for ( const float height : { SceneBuilder::PERSON_HEIGHT, 2.22f } )
                  {
                      const double from = 0.25 * g.down / g.duration;
                      const double to = 0.75 * g.down / g.duration;
                      const float d = spread( toward[w], g.speed, height, from, to );
                      QVERIFY2( d < 0.03f * height / SceneBuilder::PERSON_HEIGHT,
                                qPrintable( M_figures.motionModel().clips[g.clip].name
                                            + QString( " way %1 height %2: %3 m" ).arg( w ).arg( height ).arg( d ) ) );
                  }
              }
          }
          // diagonally: between the two ways, by the speed; the left foot
          // down where it is low in the mix (two cycles, the middle of the
          // longest time low)
          for ( const float t : { 45.0f, 135.0f, -45.0f, -135.0f } )
          {
              for ( const float speed : { 0.8f, 1.5f, 3.0f } )
              {
                  std::vector< float > y;
                  for ( int k = 0; k < 200; ++k )
                  {
                      const double gait = 2.0 * k / 200;
                      const float rad = ( body + t ) * float( std::numbers::pi ) / 180.0f;
                      const float along = float( gait ) * ways.mixAt( speed, t * float( std::numbers::pi ) / 180.0f ).stride;
                      FigureInstance f = figureAt( 0, along * std::cos( rad ), along * std::sin( rad ), body, SceneBuilder::PERSON_HEIGHT );
                      f.motion.gait = gait;
                      f.motion.vx = std::cos( rad ) * speed;
                      f.motion.vy = std::sin( rad ) * speed;
                      y.push_back( leftFoot( M_figures, f ).y() );
                  }
                  const float lowest = *std::min_element( y.begin(), y.end() );
                  int best = 0, first = 0;
                  for ( int k = 1; k < 200; ++k )
                  {
                      if ( y[k] >= lowest + 0.015f || y[k - 1] < lowest + 0.015f ) continue;
                      int n = 0;
                      while ( k + n < 200 && y[k + n] < lowest + 0.015f ) ++n;
                      if ( k + n < 200 && n > best ) { best = n; first = k; }
                  }
                  QVERIFY( best > 8 );
                  const float d = spread( t, speed, SceneBuilder::PERSON_HEIGHT,
                                          2.0 * ( first + 0.25 * best ) / 200, 2.0 * ( first + 0.75 * best ) / 200 );
                  // (most at 135 degrees at 1.5 m/s, 11 cm: the backward jog and
                  // the forward jog played backward mixed, of other times down)
                  QVERIFY2( d < 0.12f, qPrintable( QString( "%1 at %2 m/s: %3 m" ).arg( t ).arg( speed ).arg( d ) ) );
              }
          }
      }

    /*!
      the same through the gait table: a player going steadily backward at
      the backward jog's speed, and to its left at the walk's, drawn
      between the frames; its gait going on, not back
    */
    void feetStayWaysOnTheLog()
      {
          for ( const int w : { int( GaitWays::Backward ), int( GaitWays::Left ) } )
          {
              const GaitClip & g = M_figures.wayClips( w )[w == GaitWays::Backward ? 1 : 0];
              // facing +x; backward -x, to the left (the field's -y)
              const float vx = ( w == GaitWays::Backward ? -g.speed : 0.0f );
              const float vy = ( w == GaitWays::Backward ? 0.0f : -g.speed );
              DispCont frames;
              for ( int i = 0; i < 80; ++i )
              {
                  auto d = std::make_shared< rcss::rcg::DispInfoT >();
                  rcss::rcg::PlayerT & p = d->show_.player_[0];
                  p.side_ = 'l';
                  p.unum_ = 1;
                  p.state_ = 1;
                  p.x_ = vx * 0.1f * i;
                  p.y_ = vy * 0.1f * i;
                  p.body_ = 0.0f;
                  frames.push_back( d );
              }
              GaitTable table;
              table.setWays( M_figures.gaitWays() );
              table.update( frames, 0.1 );
              QVERIFY( table.motion( 0, 60, 60, 0.0 ).gait > table.motion( 0, 20, 20, 0.0 ).gait + 1.0 );

              float low = 1.0e9f, high = -1.0e9f;
              int down = 0;
              for ( int k = 200; k < 1200; ++k )
              {
                  const std::size_t index = k / 20;
                  const double alpha = ( k % 20 ) / 20.0;
                  FigureInstance f = figureAt( 0, vx * 0.1f * float( index + alpha ), vy * 0.1f * float( index + alpha ),
                                               0.0f, SceneBuilder::PERSON_HEIGHT );
                  f.motion = table.motion( 0, index, index + 1, alpha );
                  const double phase = ( f.motion.gait - std::floor( f.motion.gait ) ) * g.duration;
                  const bool in = ( phase > 0.3 * g.down && phase < 0.7 * g.down );
                  if ( ! in )
                  {
                      if ( down > 0 ) break;
                      continue;
                  }
                  ++down;
                  const QVector3D foot = leftFoot( M_figures, f );
                  const float along = ( w == GaitWays::Backward ? foot.x() : foot.z() );
                  low = std::min( low, along );
                  high = std::max( high, along );
              }
              QVERIFY( down > 3 );
              QVERIFY2( high - low < 0.04f, qPrintable( QString( "way %1: %2" ).arg( w ).arg( high - low ) ) );
          }
      }

    /*!
      with sideways clips, the hips turn toward the way gone as the gait
      table takes it (GaitWays::twistAt()), the chest keeping the body
      direction; the clips of the two ways are mixed for the rest, as the
      gait table mixes their strides
    */
    void waysMixed()
      {
          const float speed = 1.2f;
          auto at = [&]( const float toward, const char * node ) {
              FigureInstance f = figureAt( 0, 0.0f, 0.0f, 20.0f );
              f.motion.gait = 0.3;
              const float rad = ( 20.0f + toward ) * float( std::numbers::pi ) / 180.0f;
              f.motion.vx = speed * std::cos( rad );
              f.motion.vy = speed * std::sin( rad );
              return nodeAt( M_figures, f, 0.0, node );
          };
          for ( const float toward : { 60.0f, -60.0f, 120.0f } )
          {
              FigureInstance f = figureAt( 0, 0.0f, 0.0f, 20.0f );
              const float rad = ( 20.0f + toward ) * float( std::numbers::pi ) / 180.0f;
              f.motion.vx = speed * std::cos( rad );
              f.motion.vy = speed * std::sin( rad );
              const float twist = M_figures.gaitWays().twistAt( toward * float( std::numbers::pi ) / 180.0f ) * 180.0f / float( std::numbers::pi );
              QVERIFY( std::fabs( twist ) > 5.0f );
              QVERIFY( std::fabs( M_figures.twistOf( f ) - twist ) < 1.0e-3f );
              const Figures3D::Gait gait = M_figures.gaitOf( f );
              const GaitWays::Mix ways = M_figures.gaitWays().mixAt( speed, toward * float( std::numbers::pi ) / 180.0f );
              QCOMPARE( gait.ways.a, ways.a );
              QCOMPARE( gait.ways.b, ways.b );
              QCOMPARE( gait.ways.t, ways.t );
              QVERIFY( gait.ways.t > 0.1f && gait.ways.t < 0.9f );
              QCOMPARE( gait.moving, 1.0f );
              // the hips turned, the chest keeping the body direction
              // (the clips turn them a little: compared with straight forward)
              const float hips = facing( at( toward, "thigh_l" ), at( toward, "thigh_r" ) );
              const float chest = facing( at( toward, "upperarm_l" ), at( toward, "upperarm_r" ) );
              QVERIFY2( std::fabs( angleBetween( hips, 20.0f + twist ) ) < 12.0f, qPrintable( QString( "%1: %2" ).arg( toward ).arg( hips ) ) );
              QVERIFY2( std::fabs( angleBetween( chest, 20.0f ) ) < 12.0f, qPrintable( QString( "%1: %2" ).arg( toward ).arg( chest ) ) );
              // the left foot between the two ways' (each alone)
              const float a = ( ways.a == GaitWays::Forward ? 0.0f : ( toward > 0.0f ? 90.0f : -90.0f ) );
              const float b = ( ways.b == GaitWays::Backward ? 180.0f : ( toward > 0.0f ? 90.0f : -90.0f ) );
              const QVector3D mixed = at( toward, "foot_l" );
              QVERIFY( ( mixed - at( a, "foot_l" ) ).length() > 0.01f );
              QVERIFY( ( mixed - at( b, "foot_l" ) ).length() > 0.01f );
          }
          // standing mixed in below the slowest way's walk
          FigureInstance slow = figureAt( 0, 0.0f, 0.0f, 0.0f );
          const float back_walk = M_figures.wayClips( GaitWays::Backward )[0].speed;
          slow.motion.vx = -0.5f * Figures3D::MOVING_FULL * back_walk;
          QVERIFY( std::fabs( M_figures.gaitOf( slow ).moving - 0.5f ) < 1.0e-4f );
          slow.motion.vx = -back_walk;
          QCOMPARE( M_figures.gaitOf( slow ).moving, 1.0f );
          // forward only, the forward clips' walk (as mixAt())
          slow.motion.vx = 0.3f;
          QCOMPARE( M_forward.gaitOf( slow ).moving, M_forward.mixAt( 0.3f ).moving );
          QCOMPARE( M_forward.gaitOf( slow ).ways.b, int( GaitWays::Forward ) );
      }

    /*!
      leaning toward the acceleration about the feet: forward when speeding
      up, back when slowing down, to the side when turning; upright going
      steadily
    */
    void lean()
      {
          FigureInstance upright = figureAt( 0, 5.0f, 5.0f, 90.0f ); // facing the field's +y, the world's +z
          const QVector3D head0 = nodeAt( M_figures, upright, 0.0, "Head" );
          const QVector3D foot0 = M_figures.modelMatrix( upright ).map( QVector3D( 0.0f, M_figures.model().min_y, 0.0f ) );
          const float most = Figures3D::TILT_MAX * std::tanh( 1.0f ) * float( std::numbers::pi ) / 180.0f;
          struct Case {
              float ax, ay; //!< on the field
              QVector3D toward; //!< the head goes (world)
          };
          for ( const Case & c : { Case{ 0.0f, 15.0f, QVector3D( 0.0f, 0.0f, 1.0f ) }, // speeding up
                                   Case{ 0.0f, -15.0f, QVector3D( 0.0f, 0.0f, -1.0f ) }, // slowing down
                                   Case{ 15.0f, 0.0f, QVector3D( 1.0f, 0.0f, 0.0f ) } } ) // turning to the right
          {
              FigureInstance f = upright;
              f.motion.ax = c.ax;
              f.motion.ay = c.ay;
              const QVector3D moved = nodeAt( M_figures, f, 0.0, "Head" ) - head0;
              // as far as the head's height leaned by the angle, toward the acceleration
              const float expected = ( head0.y() ) * std::sin( most );
              QVERIFY2( std::fabs( QVector3D::dotProduct( moved, c.toward ) - expected ) < 0.02f,
                        qPrintable( QString( "%1 %2: %3" ).arg( c.ax ).arg( c.ay ).arg( QVector3D::dotProduct( moved, c.toward ) ) ) );
              // the feet stay on the ground where they were
              const QVector3D foot = M_figures.modelMatrix( f ).map( QVector3D( 0.0f, M_figures.model().min_y, 0.0f ) );
              QVERIFY( ( foot - foot0 ).length() < 1.0e-4f );
          }
          // more acceleration, more lean, up to TILT_MAX
          FigureInstance f = upright;
          f.motion.ay = 1000.0f;
          const float y = ( nodeAt( M_figures, f, 0.0, "Head" ) - foot0 ).y();
          QVERIFY( std::fabs( y - head0.y() * std::cos( Figures3D::TILT_MAX * float( std::numbers::pi ) / 180.0f ) ) < 0.01f );
      }

    //! through points, eased between them, flat beyond
    void curve()
      {
          QCOMPARE( Figures3D::curve( { { 0.0f, 1.0f }, { 2.0f, 3.0f } }, -1.0f ), 1.0f );
          QCOMPARE( Figures3D::curve( { { 0.0f, 1.0f }, { 2.0f, 3.0f } }, 5.0f ), 3.0f );
          QCOMPARE( Figures3D::curve( { { 0.0f, 1.0f }, { 2.0f, 3.0f } }, 1.0f ), 2.0f ); // halfway
          const float early = Figures3D::curve( { { 0.0f, 0.0f }, { 1.0f, 1.0f } }, 0.1f );
          QVERIFY( early > 0.0f && early < 0.05f ); // eased: slow from the point
          QCOMPARE( Figures3D::curve( { { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 2.0f, -1.0f } }, 1.5f ), 0.0f );
      }

    /*!
      the weights of the actions: none before the lead, full at the moment
      (a touch keeping some running), none after the tail
    */
    void weights()
      {
          using namespace FigureActionLog;
          FigureActions a;
          QCOMPARE( Figures3D::weightsOf( a ).kick, 0.0f );
          a.kick.on = true;
          for ( const KickKind kind : { KickKind::Tap, KickKind::Pass, KickKind::Shot } )
          {
              a.kick.kind = kind;
              const int k = int( kind );
              a.kick.phase = -KICK_LEAD[k];
              QCOMPARE( Figures3D::weightsOf( a ).kick, 0.0f );
              a.kick.phase = 0.0f;
              QCOMPARE( Figures3D::weightsOf( a ).kick, kind == KickKind::Tap ? Figures3D::KICK_TAP_WEIGHT : 1.0f );
              a.kick.phase = KICK_TAIL[k];
              QCOMPARE( Figures3D::weightsOf( a ).kick, 0.0f );
          }
          a = FigureActions();
          a.tackle = FigureRun{ true, 0.0f, 9.0f };
          QCOMPARE( Figures3D::weightsOf( a ).tackle, 1.0f );
          a.tackle.phase = 10.0f; // still held by the server
          QCOMPARE( Figures3D::weightsOf( a ).tackle, 1.0f );
          a.tackle.phase = 9.0f + TACKLE_TAIL;
          QCOMPARE( Figures3D::weightsOf( a ).tackle, 0.0f );
          a.fouled = FigureRun{ true, FOULED_START, 4.0f };
          QCOMPARE( Figures3D::weightsOf( a ).fouled, 0.0f );
          a.fouled.phase = 5.0f;
          QCOMPARE( Figures3D::weightsOf( a ).fouled, 1.0f );
          a.caught.on = true;
          a.caught.hold = 5.0f;
          a.caught.phase = 5.5f;
          QCOMPARE( Figures3D::weightsOf( a ).caught, 1.0f );
          a.caught.phase = 5.0f + CATCH_TAIL;
          QCOMPARE( Figures3D::weightsOf( a ).caught, 0.0f );
      }

    /*!
      the neck: the head turns as far, the chest a fifth of it, the hips
      not at all
    */
    void neck()
      {
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f );
          const GltfModel & m = M_figures.model();
          auto turned = [&]( const float neck, const char * name )
              {
                  f.actions.neck = neck;
                  std::vector< NodeTransform > local;
                  M_figures.localPose( f, 0.0, local );
                  std::vector< QMatrix4x4 > g;
                  m.globals( local, g );
                  // where the node's +z goes, turned about the vertical (the model's angle)
                  const QVector3D z = g[m.nodeIndex( name )].mapVector( QVector3D( 0.0f, 0.0f, 1.0f ) );
                  return std::atan2( z.x(), z.z() ) * 180.0f / float( std::numbers::pi );
              };
          // a field angle is the model's the other way
          QVERIFY2( std::fabs( angleBetween( turned( 0.0f, "Head" ), turned( 40.0f, "Head" ) ) - 40.0f ) < 2.0f,
                    qPrintable( QString::number( angleBetween( turned( 0.0f, "Head" ), turned( 40.0f, "Head" ) ) ) ) );
          QVERIFY( std::fabs( angleBetween( turned( 0.0f, "spine_03" ), turned( 40.0f, "spine_03" ) ) - 8.0f ) < 2.0f );
          QVERIFY( std::fabs( angleBetween( turned( 0.0f, "pelvis" ), turned( 40.0f, "pelvis" ) ) ) < 0.1f );
      }

    /*!
      the kick: the foot on the ball's side behind and up in the backswing,
      ahead at the moment, high ahead after it; the other foot stays; a pass
      turns the foot outward; the way turns the swing
    */
    void kick()
      {
          // facing the field's +x, the world's +x; its right is the world's +z
          // (the ball 0.5 m ahead, 0.15 m to the side of the foot)
          auto kickOf = []( const float phase,
                            const KickKind kind,
                            const bool right,
                            const float way )
              {
                  FigureKick k{ true, phase, kind, right, way };
                  k.ball_x = 0.5f;
                  k.ball_y = ( right ? 0.15f : -0.15f );
                  k.ball_radius = 0.11f;
                  return k;
              };
          auto footAt = [&]( const KickKind kind,
                             const bool right,
                             const float phase,
                             const float way = 0.0f,
                             const char * name = nullptr )
              {
                  FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
                  f.actions.kick = kickOf( phase, kind, right, way );
                  return nodeAt( M_figures, f, 0.0, name ? name : ( right ? "foot_r" : "foot_l" ) );
              };
          for ( const bool right : { true, false } )
          {
              const QVector3D back = footAt( KickKind::Shot, right, -0.45f );
              QVERIFY2( back.x() < -0.3f && back.y() > 0.4f, qPrintable( QString( "%1 %2" ).arg( back.x() ).arg( back.y() ) ) );
              const QVector3D moment = footAt( KickKind::Shot, right, 0.0f );
              QVERIFY2( moment.x() > 0.1f && moment.y() < 0.4f, qPrintable( QString( "%1 %2" ).arg( moment.x() ).arg( moment.y() ) ) );
              const QVector3D after = footAt( KickKind::Shot, right, 0.6f );
              QVERIFY2( after.x() > 0.5f && after.y() > 0.5f, qPrintable( QString( "%1 %2" ).arg( after.x() ).arg( after.y() ) ) );
              // the other foot on the ground
              const QVector3D other = nodeAt( M_figures, [&]() { FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
                                                                  f.actions.kick = kickOf( 0.0f, KickKind::Shot, right, 0.0f );
                                                                  return f; }(), 0.0, right ? "foot_l" : "foot_r" );
              QVERIFY( other.y() < 0.2f );
          }
          // sprinting into the kick: the other foot under the body, wherever the gait had it
          for ( const double gait : { 0.0, 0.25, 0.5, 0.75 } )
          {
              FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
              f.motion.vx = M_figures.gaitClips().back().speed;
              f.motion.gait = gait;
              f.actions.kick = kickOf( 0.0f, KickKind::Shot, true, 0.0f );
              const float x = nodeAt( M_figures, f, 0.0, "foot_l" ).x() - nodeAt( M_figures, f, 0.0, "pelvis" ).x();
              QVERIFY2( std::fabs( x ) < 0.25f, qPrintable( QString( "%1: %2" ).arg( gait ).arg( x ) ) );
          }
          // a shot swings farther than a pass, a pass than a touch
          QVERIFY( footAt( KickKind::Shot, true, 0.6f ).y() > footAt( KickKind::Pass, true, 0.5f ).y() );
          QVERIFY( footAt( KickKind::Pass, true, 0.5f ).y() > footAt( KickKind::Tap, true, 0.3f ).y() );
          // a pass with the inside of the right foot: its toes turned to the right (+z)
          const QVector3D toes = footAt( KickKind::Pass, true, 0.0f, 0.0f, "ball_r" ) - footAt( KickKind::Pass, true, 0.0f );
          const QVector3D shot_toes = footAt( KickKind::Shot, true, 0.0f, 0.0f, "ball_r" ) - footAt( KickKind::Shot, true, 0.0f );
          const float turn = std::atan2( toes.z(), toes.x() ) - std::atan2( shot_toes.z(), shot_toes.x() );
          QVERIFY2( std::fabs( turn * 180.0f / float( std::numbers::pi ) - 30.0f ) < 10.0f, qPrintable( QString::number( turn * 180.0f / float( std::numbers::pi ) ) ) );
          // kicked to the left: the follow-through to the left (-z)
          QVERIFY( footAt( KickKind::Shot, true, 0.6f, -30.0f ).z() < footAt( KickKind::Shot, true, 0.6f ).z() - 0.2f );
      }

    //! the tackle: the hips low, the right leg ahead; the fall after a foul: sitting, leaning back on the hands
    void downs()
      {
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          const float hips = nodeAt( M_forward, f, 0.0, "pelvis" ).y();
          f.actions.tackle = FigureRun{ true, 1.0f, 5.0f };
          QVERIFY( nodeAt( M_forward, f, 0.0, "pelvis" ).y() < 0.6f * hips );
          QVERIFY( nodeAt( M_forward, f, 0.0, "foot_r" ).x() > 0.5f );
          QVERIFY( nodeAt( M_forward, f, 0.0, "Head" ).x() < nodeAt( M_forward, f, 0.0, "pelvis" ).x() ); // leaning back

          f.actions.fouled = FigureRun{ true, 3.0f, 5.0f }; // over the tackle, down
          const QVector3D pelvis = nodeAt( M_forward, f, 0.0, "pelvis" );
          QVERIFY( pelvis.y() < 0.25f );
          QVERIFY( nodeAt( M_forward, f, 0.0, "Head" ).x() < pelvis.x() - 0.2f );
          for ( const char * name : { "foot_l", "foot_r" } )
          {
              const QVector3D foot = nodeAt( M_forward, f, 0.0, name );
              QVERIFY2( foot.x() > pelvis.x() + 0.4f && std::fabs( foot.y() ) < 0.1f, name );
          }
          for ( const char * name : { "hand_l", "hand_r" } )
          {
              const QVector3D hand = nodeAt( M_forward, f, 0.0, name );
              QVERIFY2( hand.x() < pelvis.x() && std::fabs( hand.y() ) < 0.1f, name );
          }
      }

    /*!
      the catch: bending down with the hands ahead for a low ball, the hands
      over the head for a high one, toward the ball's way, leaning to a ball
      to the side; the right arm pointing
    */
    void arms()
      {
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          const float head = nodeAt( M_figures, f, 0.0, "Head" ).y();
          f.actions.caught = FigureCatch{ true, 1.0f, 5.0f, 0.0f, 0.0f, 0.0f };
          for ( const char * name : { "hand_l", "hand_r" } )
          {
              // ahead, near the ground, where a rolling ball is
              const QVector3D hand = nodeAt( M_figures, f, 0.0, name );
              QVERIFY2( hand.x() > 0.3f && hand.y() < 0.3f, qPrintable( QString( "%1 %2" ).arg( hand.x() ).arg( hand.y() ) ) );
          }
          // bending the knees, the feet on the ground under the hips
          for ( const char * name : { "foot_l", "foot_r" } )
          {
              const QVector3D foot = nodeAt( M_figures, f, 0.0, name );
              QVERIFY2( foot.y() > 0.0f && foot.y() < 0.15f && std::fabs( foot.x() ) < 0.3f,
                        qPrintable( QString( "%1: %2 %3" ).arg( name ).arg( foot.x() ).arg( foot.y() ) ) );
          }
          QVERIFY( nodeAt( M_figures, f, 0.0, "pelvis" ).y() < 0.9f * nodeAt( M_figures, figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f ), 0.0, "pelvis" ).y() );
          f.actions.caught.height = 2.0f;
          for ( const char * name : { "hand_l", "hand_r" } )
          {
              QVERIFY( nodeAt( M_figures, f, 0.0, name ).y() > head );
          }
          // toward the ball on the right (+z)
          f.actions.caught.height = 0.0f;
          f.actions.caught.way = 40.0f;
          QVERIFY( nodeAt( M_figures, f, 0.0, "hand_l" ).z() > 0.2f );
          // a ball 2 m to the right: leaning to it, most
          QCOMPARE( M_figures.rollOf( f ), 0.0f );
          const float upright = nodeAt( M_figures, f, 0.0, "Head" ).z();
          f.actions.caught.side = 2.0f;
          QCOMPARE( M_figures.rollOf( f ), Figures3D::CATCH_ROLL );
          QVERIFY( nodeAt( M_figures, f, 0.0, "Head" ).z() > upright + 0.3f );
          f.actions.caught.side = -1.25f;
          QCOMPARE( M_figures.rollOf( f ), -0.5f * Figures3D::CATCH_ROLL );
          f.actions.fouled = FigureRun{ true, 1.0f, 5.0f }; // down: not catching
          QCOMPARE( M_figures.rollOf( f ), 0.0f );

          // pointing far to the right: the right hand near the shoulder's height, to the right
          FigureInstance p = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          p.actions.pointing = true;
          p.actions.point_way = 90.0f;
          p.actions.point_distance = 20.0f;
          const QVector3D shoulder = nodeAt( M_figures, p, 0.0, "upperarm_r" );
          const QVector3D hand = nodeAt( M_figures, p, 0.0, "hand_r" );
          QVERIFY2( hand.z() - shoulder.z() > 0.45f && std::fabs( hand.y() - shoulder.y() ) < 0.15f,
                    qPrintable( QString( "%1 %2" ).arg( hand.z() - shoulder.z() ).arg( hand.y() - shoulder.y() ) ) );
          // where it points whatever the neck turns the chest by (the head's way)
          for ( const float neck : { 0.0f, 80.0f, -80.0f } )
          {
              FigureInstance q = p;
              q.actions.point_way = 30.0f;
              q.actions.neck = neck;
              const QVector3D arm = nodeAt( M_figures, q, 0.0, "hand_r" ) - nodeAt( M_figures, q, 0.0, "upperarm_r" );
              const float way = std::atan2( arm.z(), arm.x() ) * 180.0f / float( std::numbers::pi ); // facing +x, the right is +z
              QVERIFY2( std::fabs( way - 30.0f ) < 6.0f, qPrintable( QString( "%1: %2" ).arg( neck ).arg( way ) ) );
          }
          // near the feet: the arm lower
          p.actions.point_distance = 1.0f;
          QVERIFY( nodeAt( M_figures, p, 0.0, "hand_r" ).y() < shoulder.y() - 0.3f );
          p.actions.point_distance = 20.0f;
          // to the left: the left arm, the right one down
          p.actions.point_way = -90.0f;
          QVERIFY( nodeAt( M_figures, p, 0.0, "hand_l" ).z() - nodeAt( M_figures, p, 0.0, "upperarm_l" ).z() < -0.45f );
          QVERIFY( nodeAt( M_figures, p, 0.0, "hand_r" ).y() < shoulder.y() - 0.3f );
          // behind on the right: the chest turned toward it, the head not, the hand behind
          auto facingOf = [&]( const FigureInstance & g, const char * name )
              {
                  std::vector< NodeTransform > local;
                  M_figures.localPose( g, 0.0, local );
                  std::vector< QMatrix4x4 > gl;
                  M_figures.model().globals( local, gl );
                  const QVector3D z = gl[M_figures.model().nodeIndex( name )].mapVector( QVector3D( 0.0f, 0.0f, 1.0f ) );
                  return std::atan2( z.x(), z.z() ) * 180.0f / float( std::numbers::pi );
              };
          FigureInstance still = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          p.actions.point_way = 170.0f;
          const float turn = std::min( Figures3D::POINT_TURN_MAX, ( 170.0f - Figures3D::POINT_TURN_FROM ) * 0.5f );
          QVERIFY2( std::fabs( angleBetween( facingOf( still, "spine_03" ), facingOf( p, "spine_03" ) ) - turn ) < 2.0f,
                    qPrintable( QString::number( angleBetween( facingOf( still, "spine_03" ), facingOf( p, "spine_03" ) ) ) ) );
          QVERIFY( std::fabs( angleBetween( facingOf( still, "Head" ), facingOf( p, "Head" ) ) ) < 1.0f );
          QVERIFY( nodeAt( M_figures, p, 0.0, "hand_r" ).x() < nodeAt( M_figures, p, 0.0, "pelvis" ).x() - 0.3f );
          // not while kicking
          p.actions.point_way = 90.0f;
          p.actions.kick = FigureKick{ true, 0.0f, KickKind::Shot, true, 0.0f };
          QVERIFY( nodeAt( M_figures, p, 0.0, "hand_r" ).z() - shoulder.z() < 0.3f );
      }

    /*!
      the kicking foot to the ball: the toes at the ball's back at the
      moment, for either foot and any kind; not before or after the window
    */
    void footToBall()
      {
          using namespace FigureActionLog;
          FigureActions a;
          a.kick = FigureKick{ true, 0.0f, KickKind::Shot, true, 0.0f };
          QCOMPARE( Figures3D::reachOf( a ), 1.0f );
          a.kick.phase = -Figures3D::REACH_BEFORE;
          QCOMPARE( Figures3D::reachOf( a ), 0.0f );
          a.kick.phase = Figures3D::REACH_AFTER;
          QCOMPARE( Figures3D::reachOf( a ), 0.0f );
          a.kick.phase = 0.0f;
          a.tackle = FigureRun{ true, 0.0f, 3.0f };
          QCOMPARE( Figures3D::reachOf( a ), 0.0f ); // tackling, not kicking

          for ( const KickKind kind : { KickKind::Tap, KickKind::Pass, KickKind::Shot } )
          {
              for ( const bool right : { true, false } )
              {
                  // the figure at (2, 1) facing the field's +y; the ball 0.5 m ahead, 0.15 m to the side
                  FigureInstance f = figureAt( 0, 2.0f, 1.0f, 90.0f, 1.85f );
                  FigureKick kick{ true, 0.0f, kind, right, 0.0f };
                  kick.ball_x = 2.0f + ( right ? -0.15f : 0.15f ); // the right of facing +y is -x
                  kick.ball_y = 1.5f;
                  kick.dir_x = 0.0f;
                  kick.dir_y = 1.0f;
                  kick.ball_radius = 0.11f;
                  f.actions.kick = kick;
                  const QVector3D target = Figures3D::kickTarget( kick );
                  QVERIFY( ( target - QVector3D( kick.ball_x, 0.11f, 1.39f ) ).length() < 1.0e-5f );
                  const QVector3D toes = nodeAt( M_figures, f, 0.0, right ? "ball_r" : "ball_l" );
                  QVERIFY2( ( toes - target ).length() < 0.03f,
                            qPrintable( QString( "%1 %2: %3" ).arg( int( kind ) ).arg( right ).arg( ( toes - target ).length() ) ) );
                  // the knee bends forward, not back (not behind the line from the hip to the ankle)
                  const QVector3D hip = nodeAt( M_figures, f, 0.0, right ? "thigh_r" : "thigh_l" );
                  const QVector3D knee = nodeAt( M_figures, f, 0.0, right ? "calf_r" : "calf_l" );
                  const QVector3D ankle = nodeAt( M_figures, f, 0.0, right ? "foot_r" : "foot_l" );
                  const float t = QVector3D::dotProduct( knee - hip, ( ankle - hip ).normalized() ) / ( ankle - hip ).length();
                  const QVector3D line = hip + ( ankle - hip ) * t;
                  QVERIFY2( knee.z() - line.z() > -0.02f, qPrintable( QString::number( knee.z() - line.z() ) ) );
              }
          }
          // a ball too far: the leg stretched toward it, nearer than without
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          FigureKick kick{ true, 0.0f, KickKind::Pass, true, 0.0f };
          kick.ball_x = 1.6f;
          kick.ball_y = 0.2f;
          kick.ball_radius = 0.11f;
          f.actions.kick = kick;
          const QVector3D target = Figures3D::kickTarget( kick );
          const float reached = ( nodeAt( M_figures, f, 0.0, "ball_r" ) - target ).length();
          f.actions.kick.ball_radius = 0.11f;
          FigureInstance g = f;
          g.actions.kick.phase = -0.39f; // hardly reaching
          QVERIFY( reached < 0.9f * ( nodeAt( M_figures, g, 0.0, "ball_r" ) - target ).length() );
      }

    //! halfway in: the pose between the clips' and the action's
    void actionMixed()
      {
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          const float standing = nodeAt( M_forward, f, 0.0, "pelvis" ).y();
          f.actions.fouled = FigureRun{ true, 3.0f, 5.0f };
          const float down = nodeAt( M_forward, f, 0.0, "pelvis" ).y();
          // halfway down
          f.actions.fouled.phase = FigureActionLog::FOULED_START + 0.5f * FigureActionLog::FOULED_FALL;
          const float half = nodeAt( M_forward, f, 0.0, "pelvis" ).y();
          QVERIFY( std::fabs( half - 0.5f * ( standing + down ) ) < 0.02f );
          // still standing at the foul's moment, while the tackler slides in
          f.actions.fouled.phase = 0.5f;
          QVERIFY( std::fabs( nodeAt( M_forward, f, 0.0, "pelvis" ).y() - standing ) < 1.0e-4f );
      }

    /*!
      when a clip of getting up plays: at its own speed as late as it can,
      ending with the action; faster when the time is short; at most
      UP_SPEED_MAX times as fast, its start left out then; no time, none
    */
    void upSchedule()
      {
          const auto ends = []( const Figures3D::UpSchedule & s,
                                const float duration,
                                const float end ) {
              return std::fabs( s.offset + s.speed * Figures3D::CYCLE_TIME * ( end - s.start ) - duration ) < 1.0e-4f;
          };
          // the slide's getting up (0.5 s) after a tackle held 10 cycles
          Figures3D::UpSchedule s = Figures3D::upSchedule( 0.5f, 0.0f, 11.5f );
          QCOMPARE( s.speed, 1.0f );
          QVERIFY( std::fabs( s.start - 6.5f ) < 1.0e-4f );
          QCOMPARE( s.offset, 0.0f );
          QVERIFY( ends( s, 0.5f, 11.5f ) );
          // not the time: faster, from the body down
          s = Figures3D::upSchedule( 0.5f, 0.0f, 3.5f );
          QVERIFY( std::fabs( s.speed - 5.0f / 3.5f ) < 1.0e-4f );
          QVERIFY( std::fabs( s.start ) < 1.0e-4f );
          QCOMPARE( s.offset, 0.0f );
          QVERIFY( ends( s, 0.5f, 3.5f ) );
          // far from the time: twice as fast, its start left out
          s = Figures3D::upSchedule( 1.5f, 1.8f, 6.8f );
          QCOMPARE( s.speed, Figures3D::UP_SPEED_MAX );
          QCOMPARE( s.start, 1.8f );
          QVERIFY( std::fabs( s.offset - 0.5f ) < 1.0e-4f );
          QVERIFY( ends( s, 1.5f, 6.8f ) );
          // no time
          s = Figures3D::upSchedule( 0.5f, 3.0f, 2.0f );
          QCOMPARE( s.start, 2.0f );
          QCOMPARE( s.offset, 0.5f );
      }

    /*!
      turning on the spot (9-5b): the legs lagging behind the body
      direction, the hips turned back toward them by the lag (to
      TURN_TWIST_MAX), the chest keeping the body direction; not moving;
      the legs stepping as they turn, by how fast they turn, standing; by
      the walk's steps (GaitTable's steps, two a cycle of the walk), smaller
      than walking; without turning, as before
    */
    void turning()
      {
          const auto facings = [&]( const FigureInstance & f,
                                    float * hips,
                                    float * chest ) {
              *hips = facing( nodeAt( M_forward, f, 0.0, "thigh_l" ), nodeAt( M_forward, f, 0.0, "thigh_r" ) );
              *chest = facing( nodeAt( M_forward, f, 0.0, "upperarm_l" ), nodeAt( M_forward, f, 0.0, "upperarm_r" ) );
          };
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 20.0f, 1.85f );
          float hips0, chest0;
          facings( f, &hips0, &chest0 );
          // the legs 30 degrees behind a body turned to the right
          for ( const float lag : { 30.0f, -30.0f, 80.0f } )
          {
              f.motion.lag = lag;
              float hips, chest;
              facings( f, &hips, &chest );
              const float expected = std::max( -Figures3D::TURN_TWIST_MAX, std::min( Figures3D::TURN_TWIST_MAX, lag ) );
              QVERIFY2( std::fabs( angleBetween( hips0, hips ) - expected ) < 1.0f,
                        qPrintable( QString( "%1: hips %2" ).arg( lag ).arg( angleBetween( hips0, hips ) ) ) );
              QVERIFY2( std::fabs( angleBetween( chest, chest0 ) ) < 1.0f, qPrintable( QString( "%1: chest" ).arg( lag ) ) );
          }
          // running: the gait's (no lag)
          FigureInstance run = f;
          run.motion.vx = 6.0f * std::cos( 20.0f * float( std::numbers::pi ) / 180.0f );
          run.motion.vy = 6.0f * std::sin( 20.0f * float( std::numbers::pi ) / 180.0f );
          float run_hips, run_chest;
          facings( run, &run_hips, &run_chest );
          run.motion.lag = 0.0f;
          float plain_hips, plain_chest;
          facings( run, &plain_hips, &plain_chest );
          QVERIFY( std::fabs( angleBetween( run_hips, plain_hips ) ) < 1.0e-3f );

          // stepping: by how fast the legs turn, standing
          FigureInstance s = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          QCOMPARE( M_forward.turnStepOf( s ), 0.0f );
          s.motion.turn_rate = -0.5f * Figures3D::TURN_RATE_FULL;
          QVERIFY( std::fabs( M_forward.turnStepOf( s ) - 0.5f ) < 1.0e-4f );
          s.motion.turn_rate = 2.0f * Figures3D::TURN_RATE_FULL;
          QCOMPARE( M_forward.turnStepOf( s ), 1.0f );
          FigureInstance moving = s;
          moving.motion.vx = 3.0f;
          QCOMPARE( M_forward.turnStepOf( moving ), 0.0f );
          // without turning, as before: the gait going on does not step
          FigureInstance still = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          FigureInstance turned = still;
          turned.motion.steps = 0.5;
          QVERIFY( ( nodeAt( M_forward, still, 0.0, "foot_l" ) - nodeAt( M_forward, turned, 0.0, "foot_l" ) ).length() < 1.0e-5f );

          // the walk's steps by the steps taken (a cycle two), smaller than
          // walking: the left foot's range back and forth over a cycle
          const GaitClip & walk = M_forward.gaitClips().front();
          float step_min = 1.0e9f, step_max = -1.0e9f, walk_min = 1.0e9f, walk_max = -1.0e9f;
          for ( int k = 0; k < 16; ++k )
          {
              s.motion.steps = 2.0 * k / 16.0;
              const float x = leftFoot( M_forward, s ).x();
              step_min = std::min( step_min, x );
              step_max = std::max( step_max, x );
              FigureInstance w = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
              w.motion.vx = walk.speed;
              w.motion.gait = k / 16.0;
              const float wx = leftFoot( M_forward, w ).x();
              walk_min = std::min( walk_min, wx );
              walk_max = std::max( walk_max, wx );
          }
          const float ratio = ( step_max - step_min ) / ( walk_max - walk_min );
          QVERIFY2( ratio > 0.3f && ratio < 0.7f, qPrintable( QString( "%1 of %2 m" ).arg( ratio ).arg( walk_max - walk_min ) ) );
          // a step on, the other foot; two steps on (a cycle), the same
          s.motion.steps = 0.0;
          const QVector3D at0 = leftFoot( M_forward, s );
          s.motion.steps = 1.0;
          QVERIFY( ( leftFoot( M_forward, s ) - at0 ).length() > 0.05f );
          s.motion.steps = 2.0;
          QVERIFY( ( leftFoot( M_forward, s ) - at0 ).length() < 1.0e-3f );
          s.motion.steps = 0.11;
          const QVector3D at = leftFoot( M_forward, s );
          s.motion.steps = 2.11;
          QVERIFY( ( leftFoot( M_forward, s ) - at ).length() < 1.0e-3f );
      }

    /*!
      the bundled clips of the actions (Universal Animation Library 2): the
      sliding tackle, down on the ground from its moment, getting up by the
      slide's clip to end with the action; a fall after a foul as the pose
      made here (sitting down), getting up by the clip from the ground
    */
    void bundledActions()
      {
          const ActionClips & a = M_figures.actionClips();
          QVERIFY( a.tackle.valid() );
          QVERIFY( a.tackle_up.valid() );
          QVERIFY( a.get_up.valid() );
          QVERIFY( ! a.fall.valid() );
          QVERIFY( ! a.catch_low.valid() && ! a.catch_high.valid() && ! a.dive.valid() );
          for ( const ActionClip & k : a.kick ) QVERIFY( ! k.valid() );
          QVERIFY2( a.tackle.moment > 0.15f && a.tackle.moment < 0.35f, qPrintable( QString::number( a.tackle.moment ) ) );
          QCOMPARE( a.tackle.down, a.tackle.moment );
          QVERIFY( std::fabs( a.tackle_up.duration - 0.5f ) < 0.01f );
          QVERIFY( std::fabs( a.get_up.duration - 1.533f ) < 0.01f );
          QVERIFY( ! M_forward.actionClips().tackle.valid() );

          // a tackle held 10 cycles: sliding feet first from the moment, up by its end
          FigureInstance f = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          const float standing = nodeAt( M_figures, f, 0.0, "pelvis" ).y();
          f.actions.tackle = FigureRun{ true, 0.5f, 9.0f };
          QVERIFY( nodeAt( M_figures, f, 0.0, "pelvis" ).y() < 0.3f * standing );
          QVERIFY( nodeAt( M_figures, f, 0.0, "foot_r" ).x() > 0.4f ); // facing +x
          const float end = 9.0f + FigureActionLog::TACKLE_TAIL;
          const Figures3D::UpSchedule up = Figures3D::upSchedule( a.tackle_up.duration, 0.0f, end );
          f.actions.tackle.phase = up.start - 0.5f;
          QVERIFY( nodeAt( M_figures, f, 0.0, "pelvis" ).y() < 0.3f * standing ); // still sliding
          f.actions.tackle.phase = end - 1.2f;
          QVERIFY2( nodeAt( M_figures, f, 0.0, "pelvis" ).y() > 0.55f * standing,
                    qPrintable( QString::number( nodeAt( M_figures, f, 0.0, "pelvis" ).y() ) ) );
          // a foul's tackle (one cycle): getting up at once, faster
          f.actions.tackle = FigureRun{ true, 0.3f, 0.0f };
          const float slid = nodeAt( M_figures, f, 0.0, "pelvis" ).y();
          f.actions.tackle.phase = 1.8f;
          QVERIFY2( nodeAt( M_figures, f, 0.0, "pelvis" ).y() > slid + 0.3f,
                    qPrintable( QString( "%1 %2" ).arg( slid ).arg( nodeAt( M_figures, f, 0.0, "pelvis" ).y() ) ) );

          // fouled: standing while the tackler slides in, sitting, getting up by the clip
          FigureInstance g = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          g.actions.fouled = FigureRun{ true, 0.5f, 4.0f };
          QVERIFY( std::fabs( nodeAt( M_figures, g, 0.0, "pelvis" ).y() - standing ) < 1.0e-4f );
          g.actions.fouled.phase = FigureActionLog::FOULED_START + FigureActionLog::FOULED_FALL;
          const float seated = nodeAt( M_figures, g, 0.0, "pelvis" ).y();
          QVERIFY( seated < 0.25f );
          QVERIFY( std::fabs( seated - nodeAt( M_forward, g, 0.0, "pelvis" ).y() ) < 1.0e-4f ); // the pose made here
          g.actions.fouled.phase = 4.0f + FigureActionLog::FOULED_TAIL - 1.3f;
          QVERIFY2( nodeAt( M_figures, g, 0.0, "pelvis" ).y() > seated + 0.3f,
                    qPrintable( QString::number( nodeAt( M_figures, g, 0.0, "pelvis" ).y() ) ) );
      }

    /*!
      the human body (the Universal Base Characters): the motion's clips
      on another skeleton of the same bones, of its own height, standing
      on the ground; its feet not sliding with its longer legs; the
      kicking foot to the ball; back to the Mannequin
    */
    void humanBody()
      {
          Figures3D human;
          QVERIFY2( human.load(), qPrintable( human.error() ) );
          QCOMPARE( human.pack().id, QString( "mannequin" ) );
          QCOMPARE( human.bodyStride(), 1.0f );
          const FigurePack * pack = FigurePacks::builtin( "human" );
          QVERIFY( pack );
          QVERIFY2( human.setPack( *pack ), qPrintable( human.error() ) );
          QCOMPARE( human.pack().id, QString( "human" ) );
          const GltfModel * first = &human.model();
          QVERIFY( human.setPack( *pack ) ); // read once
          QCOMPARE( &human.model(), first );
          const GltfModel & body = human.model();
          QCOMPARE( body.jointCount(), human.motionModel().jointCount() );
          QVERIFY( body.clips.empty() ); // the motion's clips play on it
          QVERIFY( ! human.motionModel().clips.empty() );
          QVERIFY2( body.height() > 1.8f && body.height() < 1.9f, qPrintable( QString::number( body.height() ) ) );
          QVERIFY( human.jerseyMaterials().isEmpty() );
          QCOMPARE( human.uniformMaterials(), QStringList( { "Body" } ) );
          // longer strides than the Mannequin's (its legs are longer): the
          // gait clips read on the body, of their speeds on the Mannequin
          float sum = 0.0f;
          for ( const GaitClip & g : human.gaitClips() )
          {
              GaitClip on_body;
              QVERIFY( Figures3D::analyzeGait( human.motionModel(), human.motionRig(), g.clip, &on_body,
                                               &human.model(), &human.rig() ) );
              QCOMPARE( on_body.duration, g.duration );
              sum += on_body.speed / g.speed;
          }
          QVERIFY( std::fabs( human.bodyStride() - sum / human.gaitClips().size() ) < 1.0e-5f );
          QVERIFY2( human.bodyStride() > 1.01f && human.bodyStride() < 1.1f, qPrintable( QString::number( human.bodyStride() ) ) );

          // standing at its height on the ground, the head high
          const FigureInstance f = figureAt( 3, 10.0f, -5.0f, 30.0f, 1.85f );
          QVERIFY( std::fabs( human.modelMatrix( f ).map( QVector3D( 0.0f, body.min_y, 0.0f ) ).y() ) < 1.0e-4f );
          QVERIFY( std::fabs( human.modelMatrix( f ).map( QVector3D( 0.0f, body.max_y, 0.0f ) ).y() - 1.85f ) < 1.0e-3f );
          const QVector3D head = nodeAt( human, f, 0.0, "Head" );
          QVERIFY2( head.y() > 1.45f && head.y() < 1.75f, qPrintable( QString::number( head.y() ) ) );
          QVERIFY( nodeAt( human, f, 0.0, "foot_l" ).y() < 0.2f );
          // as the Mannequin moves: the hand at the same height of the body in the idle clip
          const float hand = nodeAt( human, f, 1.0, "hand_l" ).y();
          const float mannequin_hand = nodeAt( M_figures, f, 1.0, "hand_l" ).y();
          QVERIFY2( std::fabs( hand - mannequin_hand ) < 0.1f, qPrintable( QString( "%1 %2" ).arg( hand ).arg( mannequin_hand ) ) );

          // walking and running: the left foot stays in the middle of its time
          // down, with the body's strides (backward the classic way)
          Figures3D human_forward;
          QVERIFY2( human_forward.setPack( forwardOnly( "human" ) ), qPrintable( human_forward.error() ) );
          QCOMPARE( human_forward.bodyStride(), human.bodyStride() );
          for ( const GaitClip & g : human_forward.gaitClips() )
          {
              for ( const float way : { 1.0f, -1.0f } )
              {
                  float low = 1.0e9f, high = -1.0e9f;
                  for ( int k = 0; k <= 10; ++k )
                  {
                      const float phase = ( 0.25f + 0.05f * k ) * g.down / g.duration;
                      // the body's own stride: the gait walked for the motion's is longer by it
                      const double gait = ( way > 0.0f ? phase : phase - 1.0f ) * human.bodyStride();
                      const float along = float( gait ) * g.stride();
                      FigureInstance w = figureAt( 0, along, 0.0f, 0.0f, 1.85f );
                      w.motion.gait = gait;
                      w.motion.vx = way * g.speed; // the clip alone (the mix is by the speed)
                      const float d = leftFoot( human_forward, w ).x();
                      low = std::min( low, d );
                      high = std::max( high, d );
                  }
                  // (closer than the Mannequin's own 6 cm: without the body's stride, 3.5 cm)
                  QVERIFY2( high - low < 0.025f,
                            qPrintable( human.motionModel().clips[g.clip].name + QString( " way %1: %2 m" ).arg( way ).arg( high - low ) ) );
              }
          }

          // the kicking foot to the ball
          FigureInstance k = figureAt( 0, 2.0f, 1.0f, 90.0f, 1.85f );
          FigureKick kick{ true, 0.0f, KickKind::Shot, true, 0.0f };
          kick.ball_x = 1.85f;
          kick.ball_y = 1.5f;
          kick.dir_x = 0.0f;
          kick.dir_y = 1.0f;
          kick.ball_radius = 0.11f;
          k.actions.kick = kick;
          QVERIFY( ( nodeAt( human, k, 0.0, "ball_r" ) - Figures3D::kickTarget( kick ) ).length() < 0.03f );

          // sitting after a foul (the pose made by Figures3D): the hands and the feet near the ground, as the Mannequin
          FigureInstance s = figureAt( 0, 0.0f, 0.0f, 0.0f, 1.85f );
          s.actions.fouled = FigureRun{ true, 3.0f, 5.0f };
          for ( const char * name : { "hand_l", "hand_r", "foot_l", "foot_r" } )
          {
              const float y = nodeAt( human_forward, s, 0.0, name ).y();
              QVERIFY2( y > -0.08f && y < 0.25f, qPrintable( QString( "%1 %2" ).arg( name ).arg( y ) ) );
          }

          // the skin matrices of its joints
          SceneContent content;
          content.figures.push_back( f );
          human.pose( content, 1.0 );
          QCOMPARE( content.figure_joints.size(), std::size_t( body.jointCount() * 16 ) );

          // the woman's body too: of its own model, rig and strides
          QCOMPARE( human.bodyCount(), 2 );
          FigureInstance woman = figureAt( 3, 10.0f, -5.0f, 30.0f, 1.85f );
          woman.look.body = 1; // the Human pack's second body
          QCOMPARE( human.bodyOf( woman ), 1 );
          QCOMPARE( human.bodyOf( f ), 0 );
          FigureInstance odd = woman;
          odd.look.body = 7;
          QCOMPARE( human.bodyOf( odd ), 1 ); // kept within the bodies
          const GltfModel & female = human.model( 1 );
          QVERIFY( &female != &body );
          QCOMPARE( female.jointCount(), body.jointCount() );
          QVERIFY2( female.height() > 1.7f && female.height() < 1.85f, qPrintable( QString::number( female.height() ) ) );
          QCOMPARE( human.uniformMaterials( 1 ), QStringList( { "Body" } ) );
          float female_sum = 0.0f;
          for ( const GaitClip & g : human.gaitClips() )
          {
              GaitClip on_body;
              QVERIFY( Figures3D::analyzeGait( human.motionModel(), human.motionRig(), g.clip, &on_body,
                                               &female, &human.rig( 1 ) ) );
              female_sum += on_body.speed / g.speed;
          }
          QVERIFY( std::fabs( human.bodyStride( 1 ) - female_sum / human.gaitClips().size() ) < 1.0e-5f );
          QVERIFY( human.bodyStride( 1 ) != human.bodyStride( 0 ) );
          QVERIFY2( human.bodyStride( 1 ) > 0.95f && human.bodyStride( 1 ) < 1.1f, qPrintable( QString::number( human.bodyStride( 1 ) ) ) );
          QVERIFY( std::fabs( human.modelMatrix( woman ).map( QVector3D( 0.0f, female.max_y, 0.0f ) ).y() - 1.85f ) < 1.0e-3f );
          QVERIFY( nodeAt2( human, woman, 0.0, "foot_l" ).y() < 0.2f );
          for ( const GaitClip & g : human.gaitClips() )
          {
              float low = 1.0e9f, high = -1.0e9f;
              for ( int k = 0; k <= 10; ++k )
              {
                  const float phase = ( 0.25f + 0.05f * k ) * g.down / g.duration;
                  const double gait = phase * human.bodyStride( 1 );
                  FigureInstance w = woman;
                  w.x = float( gait ) * g.stride();
                  w.y = 0.0f;
                  w.body = 0.0f;
                  w.motion.gait = gait;
                  w.motion.vx = g.speed;
                  const float d = ( nodeAt2( human, w, 0.0, "foot_l" ) + nodeAt2( human, w, 0.0, "ball_l" ) ).x() * 0.5f;
                  low = std::min( low, d );
                  high = std::max( high, d );
              }
              QVERIFY2( high - low < 0.025f, qPrintable( human.motionModel().clips[g.clip].name + QString( ": %1 m" ).arg( high - low ) ) );
          }
          // the parts: the body in the uniform, the eyebrows and the hairstyles in the hair's color
          for ( int b = 0; b < 2; ++b )
          {
              const std::vector< FigureUniform::Paint > paints = human.paints( b );
              QCOMPARE( paints.size(), human.model( b ).primitives.size() );
              std::uint32_t styles = 0;
              for ( std::size_t i = 0; i < paints.size(); ++i )
              {
                  const QString & material = human.model( b ).primitives[i].material;
                  if ( material == "Body" ) QCOMPARE( paints[i].kind, int( FigureUniform::Paint::Uniform ) );
                  else if ( material == "Eyes" ) QCOMPARE( paints[i].kind, int( FigureUniform::Paint::Own ) );
                  else
                  {
                      QCOMPARE( paints[i].kind, int( FigureUniform::Paint::Hair ) );
                      QCOMPARE( paints[i].show, human.pack().bodies[b].bitOf( material ) );
                      styles |= paints[i].show;
                  }
              }
              QCOMPARE( styles, std::uint32_t( 1 | 2 | 4 ) ); // the hairstyles and the beard, each of its own
          }
          // the figures of both, each of its body
          content.figures = { f, woman };
          human.pose( content, 1.0 );
          QCOMPARE( content.figure_bodies, std::vector< int >( { 0, 1 } ) );
          QCOMPARE( content.figure_joints.size(), std::size_t( 2 * body.jointCount() * 16 ) );

          // back to the Mannequin (read before)
          QVERIFY( human.setPack( *FigurePacks::builtin( "mannequin" ) ) );
          QCOMPARE( human.bodyCount(), 1 );
          QCOMPARE( human.bodyOf( woman ), 0 );
          QCOMPARE( human.pack().id, QString( "mannequin" ) );
          QCOMPARE( human.jerseyMaterials(), QStringList( { "M_Main" } ) );
          QVERIFY( std::fabs( nodeAt( human, f, 1.0, "hand_l" ).y() - mannequin_hand ) < 1.0e-5f );
      }
};

QTEST_MAIN( TestFigures3D )

#include "test_figures_3d.moc"
