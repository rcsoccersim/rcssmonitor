// -*-c++-*-

/*!
  \file log_player.cpp
  \brief log player class Header File.
*/

/*
 *Copyright:

 Copyright (C) The RoboCup Soccer Server Maintenance Group.
 Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2, or (at your option)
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <QApplication>
#include <QTimer>

#include "disp_holder.h"
#include "log_player.h"
#include "options.h"

#include <algorithm>
#include <cmath>
#include <iostream>

/*-------------------------------------------------------------------*/
/*!

*/
LogPlayer::LogPlayer( DispHolder & disp_holder,
                      QObject * parent )
    : QObject( parent ),
      M_disp_holder( disp_holder ),
      M_timer( new QTimer( this ) ),
      M_live_mode( false ),
      M_delay_timer( new QTimer( this ) )
{
    connect( M_timer, SIGNAL( timeout() ),
             this, SLOT( handleTimer() ) );

    M_timer->setInterval( Options::instance().timerInterval() );

    // a quarter of the default simulation step: the shown frame moves on
    // soon after its time
    M_delay_timer->setInterval( 25 );
    connect( M_delay_timer, SIGNAL( timeout() ),
             this, SLOT( handleDelayTimer() ) );
}

/*-------------------------------------------------------------------*/
/*!

*/
LogPlayer::~LogPlayer()
{

}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::clear()
{
    if ( M_timer->isActive() )
    {
        M_timer->stop();
    }

    M_live_mode = false;
    M_delay_timer->stop();
    M_newest_clock.invalidate();

    M_timer->setInterval( Options::instance().timerInterval() );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::handleTimer()
{
    M_step_clock.start();
    stepForwardImpl();
}

/*-------------------------------------------------------------------*/
/*!

*/
bool
LogPlayer::isPlaying() const
{
    return M_timer->isActive();
}

/*-------------------------------------------------------------------*/
/*!

*/
double
LogPlayer::alpha() const
{
    if ( ! M_timer->isActive()
         || ! M_step_clock.isValid()
         || M_timer->interval() <= 0 )
    {
        return 0.0;
    }
    const double a = M_step_clock.nsecsElapsed() * 1.0e-6 / M_timer->interval();
    return a < 1.0 ? a : 1.0;
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::stepBackwardImpl()
{
    if ( M_disp_holder.setIndexStepBack() )
    {
        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
    else
    {
        M_timer->stop();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::stepForwardImpl()
{
    if ( M_disp_holder.setIndexStepForward() )
    {
        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
    else
    {
        M_timer->stop();
    }

    if ( Options::instance().autoReconnectMode() )
    {

    }
    else if ( Options::instance().autoQuitMode() )
    {
        DispConstPtr disp = M_disp_holder.currentDisp();
        if ( disp
             && disp->pmode_ == rcss::rcg::PM_TimeOver )
        {
            emit quitRequested();
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::stepBackward()
{
    M_live_mode = false;
    M_timer->stop();

    stepBackwardImpl();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::stepForward()
{
    M_live_mode = false;
    M_timer->stop();

    stepForwardImpl();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::playOrStop( bool play )
{
    M_live_mode = false;

    if ( play )
    {
        playForward();
    }
    else
    {
        if ( M_timer->isActive() )
        {
            M_timer->stop();
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::stop()
{
    M_live_mode = false;
    M_timer->stop();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::playBackward()
{
    M_live_mode = false;

    if ( ! M_timer->isActive()
         || M_timer->interval() != Options::instance().timerInterval() )
    {
        M_timer->start( Options::instance().timerInterval() );
        M_step_clock.start();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::playForward()
{
    M_live_mode = false;

    if ( ! M_timer->isActive()
         || M_timer->interval() != Options::instance().timerInterval() )
    {
        M_timer->start( Options::instance().timerInterval() );
        M_step_clock.start();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToPreviousScore()
{
    M_live_mode = false;

    const std::size_t cur_idx = M_disp_holder.currentIndex();


    for ( std::vector< std::size_t >::const_reverse_iterator it = M_disp_holder.scoreChangedIndex().rbegin(), rend = M_disp_holder.scoreChangedIndex().rend();
          it != rend;
          ++it )
    {
        if ( *it < cur_idx )
        {
            std::size_t new_idx = ( *it < 50
                                    ? 0
                                    : *it - 50 );
            goToIndex( new_idx );
            return;
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToNextScore()
{
    M_live_mode = false;

    const std::size_t cur_idx = M_disp_holder.currentIndex();

    for ( std::vector< std::size_t >::const_iterator it = M_disp_holder.scoreChangedIndex().begin(), end = M_disp_holder.scoreChangedIndex().end();
          it != end;
          ++it )
    {
        if ( cur_idx < *it - 50 )
        {
            std::size_t new_idx = ( *it < 50
                                    ? 0
                                    : *it - 50 );
            goToIndex( new_idx );
            return;
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToFirst()
{
    if ( M_disp_holder.setIndexFirst() )
    {
        M_live_mode = false;
        M_timer->stop();

        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToLast()
{
    if ( M_disp_holder.setIndexLast() )
    {
        M_live_mode = false;
        M_timer->stop();

        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
}

/*-------------------------------------------------------------------*/
int
LogPlayer::interval() const
{
    return ( M_timer->isActive() ? M_timer->interval() : Options::instance().timerInterval() );
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::decelerate()
{
    if ( M_timer->isActive() )
    {
        const int interval = std::min( 5000, M_timer->interval() * 2 );
        M_timer->start( interval );
        M_step_clock.start();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::accelerate()
{
    if ( M_timer->isActive() )
    {
        const int interval = std::max( 5, M_timer->interval() / 2 );
        M_timer->start( interval );
        M_step_clock.start();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToIndex( int index )
{
    if ( M_disp_holder.setIndex( index ) )
    {
        M_live_mode = false;
        //M_timer->stop();

        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::goToCycle( int cycle )
{
    if ( M_disp_holder.setCycle( cycle ) )
    {
        M_live_mode = false;
        //M_timer->stop();

        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::showLive()
{
    if ( liveDelayFrames() > 0 )
    {
        showDelayedLive( false );
        return;
    }

    if ( M_disp_holder.setIndexLast() )
    {
        M_timer->stop();

        emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        //emit updated();
    }

    if ( M_disp_holder.playmode() == rcss::rcg::PM_TimeOver )
    {
        if ( Options::instance().autoReconnectMode() )
        {

        }
        else if ( Options::instance().autoQuitMode() )
        {
            emit quitRequested();
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::setLiveMode()
{
    M_live_mode = true;
    M_timer->stop();
    emit livePositionReset();

    if ( liveDelayFrames() > 0 )
    {
        showDelayedLive( true );
        return;
    }

    M_delay_timer->stop();
    M_disp_holder.setIndexLast();

    //emit updated();
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::applyLiveDelay()
{
    if ( ! M_live_mode )
    {
        return;
    }

    emit livePositionReset();
    if ( liveDelayFrames() > 0 )
    {
        showDelayedLive( true );
    }
    else
    {
        M_delay_timer->stop();
        showLive();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::receivedFrame()
{
    M_newest_clock.start();

    if ( M_live_mode )
    {
        showLive();
    }
}

/*-------------------------------------------------------------------*/
std::size_t
LogPlayer::liveDelayFrames() const
{
    const Options & opt = Options::instance();
    if ( ! opt.liveDelay() )
    {
        return 0;
    }
    const int step = std::max( 1, M_disp_holder.serverParam().simulator_step_ );
    return static_cast< std::size_t >( std::lround( opt.liveDelaySeconds() * 1000.0 / step ) );
}

/*-------------------------------------------------------------------*/
std::size_t
LogPlayer::liveIndex( const std::size_t frame_count,
                      const std::size_t delay,
                      const double since_newest )
{
    if ( frame_count == 0
         || ( delay > 0 && frame_count <= delay ) )
    {
        // no frame, or waiting for more frames than the delay
        return 0;
    }
    const std::size_t latest = frame_count - 1;
    const std::size_t from = latest - delay;
    const double on = std::max( 0.0, std::min( static_cast< double >( delay ), since_newest ) );
    return std::min( latest, from + static_cast< std::size_t >( std::floor( on ) ) );
}

/*-------------------------------------------------------------------*/
double
LogPlayer::stepsSinceNewest() const
{
    if ( ! M_newest_clock.isValid() )
    {
        return 0.0;
    }
    const int step = std::max( 1, M_disp_holder.serverParam().simulator_step_ );
    return M_newest_clock.nsecsElapsed() * 1.0e-6 / step;
}

/*-------------------------------------------------------------------*/
void
LogPlayer::showDelayedLive( const bool jump )
{
    const std::size_t count = M_disp_holder.dispCont().size();
    if ( count > 0 )
    {
        const std::size_t index = liveIndex( count, liveDelayFrames(), stepsSinceNewest() );
        const std::size_t current = M_disp_holder.currentIndex();
        if ( ( jump
               || current == DispHolder::INVALID_INDEX
               || current < index )
             && M_disp_holder.setIndex( index ) )
        {
            emit indexUpdated( M_disp_holder.currentIndex(), M_disp_holder.dispCont().size() );
        }
    }

    if ( ! M_delay_timer->isActive() )
    {
        M_delay_timer->start();
    }
}

/*-------------------------------------------------------------------*/
void
LogPlayer::handleDelayTimer()
{
    if ( ! M_live_mode
         || liveDelayFrames() == 0 )
    {
        M_delay_timer->stop();
        return;
    }

    showDelayedLive( false );
}


/*-------------------------------------------------------------------*/
/*!

*/
void
LogPlayer::startTimer()
{
    if ( ! M_disp_holder.dispCont().empty()
         && ! M_timer->isActive() )
    {
        M_timer->start( Options::instance().timerInterval() );
        M_step_clock.start();
    }
}
