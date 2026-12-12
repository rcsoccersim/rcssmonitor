// -*-c++-*-

/*!
  \file main_window.cpp
  \brief main application window class Source File.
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

#include <QtWidgets>

#include "main_window.h"

#include "config_dialog.h"
#include "connect_dialog.h"
#include "export_dialog.h"
#include "export_range_list.h"
#include "field_canvas.h"
#include "game_log_file.h"
#include "log_browser_dialog.h"
#include "log_downloader.h"
#include "log_player.h"
#include "log_player_slider.h"
#include "log_url.h"
#include "monitor_client.h"
#include "monitor_transport.h"
#include "open_url_dialog.h"
#include "play_mode_position.h"
#include "player_type_dialog.h"
#include "referee_menu.h"
#include "options.h"
#include "rcg_handler.h"
#include "ui_icon.h"
#include "ui_palette.h"
#include "ui_style.h"
#include "whistle.h"
#ifdef HAVE_3D_VIEW
#include "field_view_3d.h"
#include "offscreen_view_3d.h"
#include "popup_closer.h"
#endif

#include <rcss/rcg/util.h>
#include <rcss/rcg/parser.h>

#include <algorithm>
#include <string>
#include <iostream>
#include <fstream>
#include <cstring>

#include <cstdio>


// #ifndef PACKAGE_STRING
// #define PACKAGE_STRING "rcssmonitor x.x.x"
// #endif

namespace {

/*-------------------------------------------------------------------*/
/*!
  \brief the key sequence of a modifier and a key.

  Qt 5 combines Qt::Modifier and Qt::Key as two enums, which C++20
  deprecates (-Wdeprecated-enum-enum-conversion), so they are combined as
  int. Qt 6 combines them as a QKeyCombination
  (docs/plan/2026-12-12-00_windows-wsl2.md S3).
*/
QKeySequence
key_sequence( const Qt::Modifier modifier,
              const Qt::Key key )
{
#if QT_VERSION < QT_VERSION_CHECK( 6, 0, 0 )
    return QKeySequence( static_cast< int >( modifier ) | static_cast< int >( key ) );
#else
    return QKeySequence( modifier | key );
#endif
}

}

/*-------------------------------------------------------------------*/
/*!

 */
MainWindow::MainWindow()
    : QMainWindow( /* parent, flags */ ),
      M_window_style(),
      // before the color scheme is set (init()): the desktop's, which
      // Qt6 makes dark with a dark desktop
      M_system_palette( QApplication::palette() ),
      M_player_type_dialog( static_cast< PlayerTypeDialog * >( 0 ) ),
      M_config_dialog( static_cast< ConfigDialog * >( 0 ) ),
      M_field_canvas( static_cast< FieldCanvas * >( 0 ) ),
      M_view_stack( nullptr ),
      M_field_view_3d( nullptr ),
      M_monitor_client( static_cast< MonitorClient * >( 0 ) ),
      M_log_player( new LogPlayer( M_disp_holder, this ) ),
      M_whistle( new Whistle( M_disp_holder, *M_log_player, &Whistle::createSound, this ) ),
      M_export_ranges( new ExportRangeList( this ) )
{
    this->setWindowIcon( UIIcon::appIcon( "rcssmonitor" ) );
    this->setWindowTitle( tr( PACKAGE_NAME ) + tr( " " ) + tr( VERSION ) );
    this->setMinimumSize( 280, 220 );

    readSettings();

    createActions();
    createMenus();
    createToolBars();
    createStatusBar();
    createFieldCanvas();

    createConfigDialog();

    // game logs from URLs, and dropped game logs (files and URLs)
    M_log_downloader = new LogDownloader( this );
    connect( M_log_downloader, &LogDownloader::progress,
             this, &MainWindow::showDownloadProgress );
    connect( M_log_downloader, &LogDownloader::finished,
             this, &MainWindow::openDownloadedLog );
    connect( M_log_downloader, &LogDownloader::failed,
             this, &MainWindow::showDownloadError );
    this->setAcceptDrops( true );

    connect( M_field_canvas, SIGNAL( focusChanged( const QPoint & ) ),
             this, SLOT( setFocusPoint( const QPoint & ) ) );
    // connect( M_log_player, SIGNAL( updated() ),
    //          this, SIGNAL( viewUpdated() ) );
    connect( M_log_player, SIGNAL( indexUpdated( size_t, size_t ) ),
             this, SIGNAL( viewUpdated() ) );
    connect( M_log_player, SIGNAL( quitRequested() ),
             this, SLOT( setQuitTimer() ) );
    // the referee's whistle at the changes of the play mode of the frame shown
    connect( M_log_player, &LogPlayer::indexUpdated,
             M_whistle, &Whistle::handleIndexUpdated );

    this->resize( Options::instance().windowWidth() > 0
                  ? Options::instance().windowWidth()
                  : 640,
                  Options::instance().windowHeight() > 0
                  ? Options::instance().windowHeight()
                  : 480 );
    this->move( Options::instance().windowX() >= 0
                ? Options::instance().windowX()
                : this->x(),
                Options::instance().windowY() >= 0
                ? Options::instance().windowY()
                : this->y() );
}

/*-------------------------------------------------------------------*/
/*!

 */
MainWindow::~MainWindow()
{
    // the whistle's audio output closed while the widgets are whole
    // (Whistle::releaseSound())
    M_whistle->releaseSound();

    writeSettings();

#ifdef HAVE_3D_VIEW
    // the 3D images' context deleted while the frames are there (an export
    // stopped first: the progress dialog is modal, but to be sure)
    if ( M_export_dialog )
    {
        M_export_dialog->abortExport();
    }
    delete M_offscreen_3d;
    M_offscreen_3d = nullptr;
#endif
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::init()
{
    // the referee's whistle, if on: its audio output opened now, not at the
    // first frame shown, so that the output device is awake by the first
    // whistle (a display's speakers on HDMI take some seconds to start)
    M_whistle->updateHold();

    if ( Options::instance().fullScreen() )
    {
        this->showFullScreen();
    }
    else if ( Options::instance().maximize() )
    {
        this->showMaximized();
    }

    // the style chosen in View > Window Style, or the platform's (or the
    // one given by -style) when none is chosen or it is unknown (e.g.
    // "plastique" saved by an older version), wrapped to emphasize the
    // checked tool buttons
    QString style_key = QApplication::style()->objectName();
    if ( ! M_window_style.isEmpty() )
    {
        if ( QStyle * style = QStyleFactory::create( M_window_style ) )
        {
            delete style;
            style_key = M_window_style;
        }
        else
        {
            M_window_style.clear();
        }
    }
    QApplication::setStyle( new UIStyle( style_key ) );
    Q_FOREACH( QAction * action, M_style_act_group->actions() )
    {
        if ( action->data().toString().toLower() == QApplication::style()->objectName().toLower() )
        {
            action->setChecked( true );
            break;
        }
    }

    // The command line options have been parsed at this point. This is
    // called before the event loop starts, so the window is never painted
    // in the desktop's palette when another scheme is chosen.
    applyUIColorScheme();

    toggleMenuBar( Options::instance().showMenuBar() );
    toggleStatusBar( Options::instance().showStatusBar() );
    if ( Options::instance().view3D() )
    {
        M_toggle_view_3d_act->setChecked( true );
    }


    if ( ! Options::instance().gameLogFile().empty() )
    {
        std::cerr << "open game log " << Options::instance().gameLogFile() << std::endl;
        const QString log = QString::fromStdString( Options::instance().gameLogFile() );
        if ( LogUrl::isUrl( log ) )
        {
            // an http:// or https:// URL: downloaded (docs/plan/2026-11-22-02_remote-logs.md 4.1)
            QTimer::singleShot( 100, this, [this, log]() { openGameLogUrl( log ); } );
        }
        else
        {
            QTimer::singleShot( 100, this, [this, log]() { openGameLogFile( log ); } );
        }
    }
    else if ( Options::instance().connect() )
    {
        connectMonitor();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::readSettings()
{
    QSettings settings( Options::CONF_FILE,
                        QSettings::IniFormat );

    settings.beginGroup( "MainWindow" );

    QVariant val;

    M_window_style = settings.value( "window_style", QString() ).toString();

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::writeSettings()
{
    QSettings settings( Options::CONF_FILE,
                        QSettings::IniFormat );

    settings.beginGroup( "MainWindow" );

    settings.setValue( "window_style", M_window_style );

//         settings.setValue( "window_width", this->width() );
//         settings.setValue( "window_height", this->height() );
//         settings.setValue( "window_x", this->pos().x() );
//         settings.setValue( "window_y", this->pos().y() );
//         settings.setValue( "maximize", this->isMaximized() );
//         settings.setValue( "full_screen", this->isFullScreen() );
//         settings.setValue( "hide_menu_bar", this->menuBar()->isHidden() );
//         settings.setValue( "hide_tool_bar", ( M_log_player_tool_bar->isHidden()
//                                               && M_log_slider_tool_bar->isHidden() ) );
//         settings.setValue( "hide_status_bar", this->statusBar()->isHidden() );

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActions()
{
    createActionsFile();
    createActionsMonitor();
    createActionsReferee();
    createActionsLogPlayer();
    createActionsView();
    createActionsHelp();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsFile()
{
    M_open_act = new QAction( tr( "Open Game Log") , this );
    M_open_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_O ) );
    M_open_act->setStatusTip( tr( "Open a game log file." ) );
    M_open_act->setToolTip( tr( "Open a game log (" ) + M_open_act->shortcut().toString() + tr( ")" ) );
    M_open_act->setIcon( UIIcon::fromName( "open" ) );
    connect( M_open_act, SIGNAL( triggered() ),
             this, SLOT( openGameLogFile() ) );
    this->addAction( M_open_act );

    // a game log from a URL (docs/plan/2026-11-22-02_remote-logs.md 4.1)
    M_open_url_act = new QAction( tr( "Open Game Log from &URL..." ), this );
    M_open_url_act->setObjectName( "open_url" );
    M_open_url_act->setShortcut( Qt::CTRL | Qt::SHIFT | Qt::Key_O );
    M_open_url_act->setStatusTip( tr( "Download a game log from a URL (http:// or https://, e.g. a file page on GitHub), and open it." ) );
    connect( M_open_url_act, &QAction::triggered,
             this, [this]() { openGameLogUrl(); } );
    this->addAction( M_open_url_act );

    // the lists of game logs on GitHub (docs/plan/2026-11-22-02_remote-logs.md 4.2)
    M_browse_logs_act = new QAction( tr( "&Browse Game Logs..." ), this );
    M_browse_logs_act->setObjectName( "browse_logs" );
    M_browse_logs_act->setShortcut( Qt::CTRL | Qt::SHIFT | Qt::Key_B );
    M_browse_logs_act->setStatusTip( tr( "Browse the game logs on GitHub (e.g. those of RoboCup 2026), and open them." ) );
    connect( M_browse_logs_act, &QAction::triggered,
             this, &MainWindow::showLogBrowser );
    this->addAction( M_browse_logs_act );

    // the file of the game log open, e.g. one downloaded
    M_save_copy_act = new QAction( tr( "Save a &Copy of Game Log..." ), this );
    M_save_copy_act->setObjectName( "save_copy" );
    M_save_copy_act->setShortcut( Qt::CTRL | Qt::SHIFT | Qt::Key_S );
    M_save_copy_act->setStatusTip( tr( "Save a copy of the file of the game log open, e.g. one downloaded from a URL." ) );
    M_save_copy_act->setEnabled( false );
    connect( M_save_copy_act, &QAction::triggered,
             this, [this]() { saveGameLogCopy(); } );
    this->addAction( M_save_copy_act );

    // the frame shown, as an image (docs/plan/2026-11-22-03_frame-export.md
    // 4.6, D5): the 2D view; disabled while the 3D view is shown
    M_save_image_act = new QAction( tr( "Save &Image of This Frame..." ), this );
    M_save_image_act->setObjectName( "save_image" );
    M_save_image_act->setShortcut( Qt::CTRL | Qt::SHIFT | Qt::Key_I );
    connect( M_save_image_act, &QAction::triggered,
             this, [this]() { saveImage(); } );
    this->addAction( M_save_image_act );
    updateSaveImageAction();

    // a range of frames as images (docs/plan/2026-11-22-03_frame-export.md
    // 4.6, D6): the dialog, modeless
    M_export_act = new QAction( tr( "Open the Export &Dialog..." ), this );
    M_export_act->setObjectName( "export" );
    M_export_act->setShortcut( Qt::CTRL | Qt::SHIFT | Qt::Key_E );
    M_export_act->setStatusTip( tr( "Choose the ranges of the frames of the game log, and export them as images." ) );
    M_export_act->setToolTip( M_export_act->statusTip() );
    connect( M_export_act, &QAction::triggered,
             this, &MainWindow::showExportDialog );
    this->addAction( M_export_act );

    // the marks of the range to export at the position shown (4.4, D7)
    M_mark_start_act = new QAction( tr( "&Start the Range Here" ), this );
    M_mark_start_act->setObjectName( "mark_start" );
    M_mark_start_act->setShortcut( Qt::Key_BracketLeft );
    M_mark_start_act->setStatusTip( tr( "Make the frame shown the start of the range to export (Start of the export dialog)." ) );
    M_mark_start_act->setToolTip( M_mark_start_act->statusTip() );
    connect( M_mark_start_act, &QAction::triggered,
             this, [this]() {
                 const DispConstPtr disp = M_disp_holder.currentDisp();
                 if ( ! disp ) return;
                 const QString pos = ExportRange::positionText( disp->show_ );
                 M_export_ranges->setStart( pos );
                 this->statusBar()->showMessage( tr( "The start of the range to export: %1" ).arg( pos ), 3000 );
             } );
    this->addAction( M_mark_start_act );

    M_mark_end_act = new QAction( tr( "&End the Range Here" ), this );
    M_mark_end_act->setObjectName( "mark_end" );
    M_mark_end_act->setShortcut( Qt::Key_BracketRight );
    M_mark_end_act->setStatusTip( tr( "Make the frame shown the end of the range to export (End of the export dialog)." ) );
    M_mark_end_act->setToolTip( M_mark_end_act->statusTip() );
    connect( M_mark_end_act, &QAction::triggered,
             this, [this]() {
                 const DispConstPtr disp = M_disp_holder.currentDisp();
                 if ( ! disp ) return;
                 // the frame shown, not the last one stopped in its cycle (docs/plan/2026-11-28-00_goal-scene-length.md D3)
                 const QString pos = ExportRange::endText( M_disp_holder.dispCont(), M_disp_holder.currentIndex() );
                 M_export_ranges->setEnd( pos );
                 this->statusBar()->showMessage( tr( "The end of the range to export: %1" ).arg( pos ), 3000 );
             } );
    this->addAction( M_mark_end_act );

    M_clear_marks_act = new QAction( tr( "&Clear the Range" ), this );
    M_clear_marks_act->setObjectName( "clear_marks" );
    M_clear_marks_act->setStatusTip( tr( "Clear the start and the end of the range to export: the whole log." ) );
    M_clear_marks_act->setToolTip( M_clear_marks_act->statusTip() );
    connect( M_clear_marks_act, &QAction::triggered,
             this, [this]() {
                 M_export_ranges->setStart( QString() );
                 M_export_ranges->setEnd( QString() );
             } );
    this->addAction( M_clear_marks_act );

    updateExportAction();

    //
    M_exit_act = new QAction( tr( "&Quit" ), this );
    M_exit_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_Q ) );
    M_exit_act->setStatusTip( tr( "Exit the application." ) );
    connect( M_exit_act, SIGNAL( triggered() ),
             this, SLOT( close() ) );
    this->addAction( M_exit_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsMonitor()
{
    //
    // connect again: the host, the transport and the port of the last time
    // (the options; localhost by default)
    M_connect_monitor_act = new QAction( tr( "&Connect" ), this );
    M_connect_monitor_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_C ) );
    M_connect_monitor_act->setStatusTip( tr( "Connect to the rcssserver again (the last host, transport and port; localhost by default)" ) );
    M_connect_monitor_act->setToolTip( tr( "Connect to the rcssserver again (" ) + M_connect_monitor_act->shortcut().toString()
                                       + tr( "; Monitor > Connect to ... for another server)" ) );
    M_connect_monitor_act->setIcon( UIIcon::fromName( "connect" ) );
    M_connect_monitor_act->setEnabled( true );
    connect( M_connect_monitor_act, SIGNAL( triggered() ),
             this, SLOT( connectMonitor() ) );
    this->addAction( M_connect_monitor_act );
    // the dialog of the host, the transport and the port: the tool bar's
    // button, as the web version's
    M_connect_monitor_to_act = new QAction( tr( "Connect &to ..." ), this );
    M_connect_monitor_to_act->setStatusTip( tr( "Connect to a rcssserver: choose its host, transport and port." ) );
    M_connect_monitor_to_act->setToolTip( tr( "Connect to a server... (" ) + M_connect_monitor_act->shortcut().toString()
                                          + tr( ": connect again)" ) );
    M_connect_monitor_to_act->setIcon( UIIcon::fromName( "connect" ) );
    M_connect_monitor_to_act->setEnabled( true );
    connect( M_connect_monitor_to_act, SIGNAL( triggered() ),
             this, SLOT( connectMonitorTo() ) );
    this->addAction( M_connect_monitor_to_act );
    //
    M_disconnect_monitor_act = new QAction( tr( "&Disconnect" ), this );
    M_disconnect_monitor_act->setStatusTip( tr( "Disonnect from rcssserver." ) );
    M_disconnect_monitor_act->setToolTip( tr( "Disconnect from the rcssserver" ) );
    M_disconnect_monitor_act->setIcon( UIIcon::fromName( "disconnect" ) );
    M_disconnect_monitor_act->setEnabled( false );
    connect( M_disconnect_monitor_act, SIGNAL( triggered() ),
             this, SLOT( disconnectMonitor() ) );
    this->addAction( M_disconnect_monitor_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsLogPlayer()
{
    {
        QAction * act = new QAction( tr( "Live Mode" ), this );
        act->setIcon( UIIcon::fromName( "live_mode" ) );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_L ) );
        act->setStatusTip( tr( "Set monitor to live mode.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( setLiveMode() ) );
        this->addAction( act );

        M_live_mode_act = act;
        M_live_mode_act->setEnabled( false );
    }
    {
        // the delayed live view (docs/plan/2026-11-11_3d-view.md §5.10): set at
        // any time, used when live
        QAction * act = new QAction( tr( "Live Delay" ), this );
        act->setCheckable( true );
        act->setChecked( Options::instance().liveDelay() );
        act->setIcon( UIIcon::fromName( "live_delay" ) );
        connect( act, SIGNAL( toggled( bool ) ),
                 this, SLOT( toggleLiveDelay( bool ) ) );
        this->addAction( act );

        M_live_delay_act = act;
        updateLiveDelayTips();
    }
    {
        QAction * act = new QAction( tr( "Play/Stop" ), this );
        act->setIcon( UIIcon::fromName( "play" ) );
        act->setShortcut( Qt::Key_Space );
        act->setStatusTip( tr( "Play/Stop the log player. (" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        act->setCheckable( true );
        connect( act, SIGNAL( triggered( bool ) ),
                 M_log_player, SLOT( playOrStop( bool ) ) );
        connect( act, SIGNAL( toggled( bool ) ),
                 this, SLOT( togglePlayOrStopIcon( bool ) ) );
        this->addAction( act );

        M_log_player_play_or_stop_act = act;
    }
    {
        QAction * act = new QAction( tr( "Step Backward" ), this );
        act->setIcon( UIIcon::fromName( "step_back" ) );
        act->setShortcut( Qt::Key_Left );
        act->setStatusTip( tr( "One step backward the log player.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( stepBackward() ) );
        connect( act, SIGNAL( triggered( bool ) ),
                 M_log_player_play_or_stop_act, SLOT( setChecked( bool ) ) );
        this->addAction( act );

        M_log_player_step_backward_act = act;
    }
    {
        QAction * act = new QAction( tr( "Step Forward" ), this );
        act->setIcon( UIIcon::fromName( "step_forward" ) );
        act->setShortcut( Qt::Key_Right );
        act->setStatusTip( tr( "One step forward the log player.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( stepForward() ) );
        connect( act, SIGNAL( triggered( bool ) ),
                 M_log_player_play_or_stop_act, SLOT( setChecked( bool ) ) );
        this->addAction( act );

        M_log_player_step_forward_act = act;
    }
    {
       QAction * act = new QAction( tr( "Decelerate" ), this );
        act->setIcon( UIIcon::fromName( "slower" ) );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_Down ) );
        act->setStatusTip( tr( "Decelerate the replaying speed.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( decelerate() ) );
        this->addAction( act );

        M_log_player_decelerate_act = act;
    }
    {
        QAction * act = new QAction( tr( "Accelerate" ), this );
        act->setIcon( UIIcon::fromName( "faster" ) );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_Up ) );
        act->setStatusTip( tr( "Accelerate the replaying speed.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( accelerate() ) );
        this->addAction( act );

        M_log_player_accelerate_act = act;
    }
    {
        QAction * act = new QAction( tr( "Previous score" ), this );
        act->setIcon( UIIcon::fromName( "prev_score" ) );
        act->setShortcut( tr( "Ctrl+G" ) );
        act->setStatusTip( tr( "Go to the previous goal scene.(" )
                           + act->shortcut().toString() + tr(")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( goToPreviousScore() ) );
        this->addAction( act );

        M_log_player_previous_score_act = act;
    }
    {
        QAction * act = new QAction( tr( "Next score" ), this );
        act->setIcon( UIIcon::fromName( "next_score" ) );
        act->setShortcut( Qt::Key_G );
        act->setStatusTip( tr( "Go to the next goal scene.(" )
                           + act->shortcut().toString() + tr( ")" ) );
        act->setToolTip( act->statusTip() );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( goToNextScore() ) );
        this->addAction( act );

        M_log_player_next_score_act = act;
    }
    {
        QAction * act = new QAction( tr( "Go First" ), this );
        act->setShortcut( Qt::Key_Home );
        act->setVisible( false );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( goToFirst() ) );
        this->addAction( act );

        M_log_player_go_to_first_act = act;
    }
    {
        QAction * act = new QAction( tr( "Go Last" ), this );
        act->setShortcut( Qt::Key_End );
        act->setVisible( false );
        connect( act, SIGNAL( triggered() ),
                 M_log_player, SLOT( goToLast() ) );
        this->addAction( act );

        M_log_player_go_to_last_act = act;
    }
    {
        QAction * act = new QAction( tr( "Loop Playback" ), this );
        act->setCheckable( true );
        act->setChecked( Options::instance().autoLoopMode() );
        act->setIcon( UIIcon::fromName( "loop" ) );
        act->setStatusTip( tr( "Play the log again from the start at its end." ) );
        act->setToolTip( tr( "Loop playback" ) );
        connect( act, SIGNAL( toggled( bool ) ),
                 this, SLOT( toggleLoop( bool ) ) );
        this->addAction( act );

        M_loop_act = act;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsReferee()
{
    // kick off
    M_kick_off_act = new QAction( tr( "&KickOff" ), this );
    M_kick_off_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_K ) );
    M_kick_off_act->setStatusTip( tr( "Send kick-off command." ) );
    M_kick_off_act->setToolTip( tr( "Kick off (" ) + M_kick_off_act->shortcut().toString() + tr( "; when connected)" ) );
    M_kick_off_act->setIcon( UIIcon::fromName( "kick_off" ) );
    M_kick_off_act->setEnabled( false ); // until connected
    connect( M_kick_off_act, SIGNAL( triggered() ),
             this, SLOT( kickOff() ) );
    this->addAction( M_kick_off_act );

    // yellow card
    M_yellow_card_act = new QAction( tr( "Yellow Card" ), this );
    {
        QPixmap icon( 16, 16 );
        icon.fill( Qt::yellow );
        M_yellow_card_act->setIcon( QIcon( icon ) );
    }
    M_yellow_card_act->setStatusTip( tr( "Call yellow card." ) );
    connect( M_yellow_card_act, SIGNAL( triggered() ),
             this, SLOT( yellowCard() ) );
    this->addAction( M_yellow_card_act );
    // red card
    M_red_card_act = new QAction( tr( "Red Card" ), this );
    {
        QPixmap icon( 16, 16 );
        icon.fill( Qt::red );
        M_red_card_act->setIcon( QIcon( icon ) );
    }
    M_red_card_act->setStatusTip( tr( "Call red card." ) );
    connect( M_red_card_act, SIGNAL( triggered() ),
             this, SLOT( redCard() ) );
    this->addAction( M_red_card_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsView()
{
    // 2D or 3D
    M_toggle_view_3d_act = new QAction( tr( "3D View" ), this );
    M_toggle_view_3d_act->setIconText( tr( "3D" ) );
    M_toggle_view_3d_act->setShortcut( Qt::Key_D );
    M_toggle_view_3d_act->setCheckable( true );
#ifdef HAVE_3D_VIEW
    M_toggle_view_3d_act->setStatusTip( tr( "Show the 3D view or the 2D view. (" )
                                        + M_toggle_view_3d_act->shortcut().toString() + tr( ")" ) );
#else
    M_toggle_view_3d_act->setEnabled( false );
    M_toggle_view_3d_act->setStatusTip( tr( "This rcssmonitor is built without the 3D view." ) );
#endif
    M_toggle_view_3d_act->setToolTip( M_toggle_view_3d_act->statusTip() );
    connect( M_toggle_view_3d_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleView3D( bool ) ) );
    this->addAction( M_toggle_view_3d_act );

    // the cameras of the 3D view
    M_camera_3d_act_group = new QActionGroup( this );
    M_camera_3d_act_group->setExclusive( true );
    for ( const CameraModeInfo & m : cameraModes() )
    {
        QAction * act = new QAction( tr( m.label ), this );
        act->setCheckable( true );
        act->setData( static_cast< int >( m.mode ) );
        act->setStatusTip( tr( "Use this camera in the 3D view." ) );
        act->setChecked( m.mode == Options::instance().camera3D() );
        M_camera_3d_act_group->addAction( act );
    }
    connect( M_camera_3d_act_group, SIGNAL( triggered( QAction * ) ),
             this, SLOT( selectCamera3D( QAction * ) ) );

    M_next_camera_3d_act = new QAction( tr( "Next 3D Camera" ), this );
    M_next_camera_3d_act->setShortcut( Qt::Key_E );
    M_next_camera_3d_act->setStatusTip( tr( "Use the next camera in the 3D view. (" )
                                        + M_next_camera_3d_act->shortcut().toString() + tr( ")" ) );
    connect( M_next_camera_3d_act, SIGNAL( triggered() ),
             this, SLOT( nextCamera3D() ) );
    this->addAction( M_next_camera_3d_act );

    // the viewpoints of the whole pitch, for the free camera of the 3D view
    M_viewpoint_act_group = new QActionGroup( this );
    M_viewpoint_act_group->setExclusive( false );
    for ( const ViewpointInfo & v : viewpoints() )
    {
        QAction * act = new QAction( tr( v.label ), this );
        act->setData( static_cast< int >( v.viewpoint ) );
        act->setStatusTip( tr( "Put the free camera of the 3D view where it sees the whole pitch." ) );
        M_viewpoint_act_group->addAction( act );
    }
    // I (the action of Fit Field Size): the text of the shortcut only, as
    // one key cannot be the shortcut of two actions
    M_viewpoint_act_group->actions().front()->setText( M_viewpoint_act_group->actions().front()->text() + "\tI" );
    connect( M_viewpoint_act_group, &QActionGroup::triggered,
             this, [this]( QAction * act ) { viewFrom( static_cast< Viewpoint >( act->data().toInt() ) ); } );

    M_next_viewpoint_act = new QAction( tr( "Next Viewpoint" ), this );
    M_next_viewpoint_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_I ) );
    M_next_viewpoint_act->setStatusTip( tr( "Put the free camera of the 3D view at the next viewpoint of the whole pitch. (" )
                                        + M_next_viewpoint_act->shortcut().toString() + tr( ")" ) );
    connect( M_next_viewpoint_act, SIGNAL( triggered() ),
             this, SLOT( nextViewpoint3D() ) );
    this->addAction( M_next_viewpoint_act );
#ifndef HAVE_3D_VIEW
    enableCamera3D( false );
#endif

    // menu bar
    M_toggle_menu_bar_act = new QAction( tr( "Menu Bar" ), this );
    M_toggle_menu_bar_act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_M ) );
    M_toggle_menu_bar_act->setCheckable( true );
    M_toggle_menu_bar_act->setChecked( Options::instance().showMenuBar() );
    M_toggle_menu_bar_act->setStatusTip( tr( "Show/Hide menu bar." ) );
    connect( M_toggle_menu_bar_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleMenuBar( bool ) ) );
    this->addAction( M_toggle_menu_bar_act );

    // tool bar
    M_toggle_tool_bar_act = new QAction( tr( "Tool Bar" ) , this );
    M_toggle_tool_bar_act->setCheckable( true );
    M_toggle_tool_bar_act->setChecked( Options::instance().showToolBar() );
    M_toggle_tool_bar_act->setStatusTip( tr( "Show/Hide tool bar." ) );
    connect( M_toggle_tool_bar_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleToolBar( bool ) ) );
    this->addAction( M_toggle_tool_bar_act );

    // status bar
    M_toggle_status_bar_act = new QAction( tr( "Status Bar" ), this );
    M_toggle_status_bar_act->setCheckable( true );
    M_toggle_status_bar_act->setChecked( Options::instance().showStatusBar() );
    M_toggle_status_bar_act->setStatusTip( tr( "Show/Hide status bar." ) );
    connect( M_toggle_status_bar_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleStatusBar( bool ) ) );
    this->addAction( M_toggle_status_bar_act );

    // the referee's whistle (docs/plan/2026-11-22-00_v20-features.md §C):
    // off by default, saved when chosen
    M_toggle_whistle_act = new QAction( tr( "Referee's &Whistle" ), this );
    M_toggle_whistle_act->setObjectName( "toggle_whistle" );
    M_toggle_whistle_act->setCheckable( true );
    if ( Whistle::isAvailable() )
    {
        M_toggle_whistle_act->setChecked( Options::instance().whistle() );
        M_toggle_whistle_act->setStatusTip( tr( "Blow the referee's whistle at the kick-offs, the fouls, the goals "
                                                "and the ends of the halves (the volume in the settings)." ) );
    }
    else
    {
        M_toggle_whistle_act->setEnabled( false );
        M_toggle_whistle_act->setStatusTip( tr( "This rcssmonitor is built without the sound (Qt Multimedia)." ) );
    }
    M_toggle_whistle_act->setToolTip( M_toggle_whistle_act->statusTip() );
    connect( M_toggle_whistle_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleWhistle( bool ) ) );
    this->addAction( M_toggle_whistle_act );

    // full screen
    M_full_screen_act = new QAction( tr( "&Full Screen" ), this );
    M_full_screen_act->setShortcut( tr( "F11" ) );
    //M_full_screen_act->setShortcut( tr( "Alt+Enter" ) );
    //M_full_screen_act->setShortcut( Qt::ALT | Qt::Key_Return );
    //M_full_screen_act->setShortcut( Qt::ALT | Qt::Key_Enter );
    M_full_screen_act->setStatusTip( tr( "Toggle full screen." ) );
    connect( M_full_screen_act, SIGNAL( triggered() ),
             this, SLOT( toggleFullScreen() ) );
    this->addAction( M_full_screen_act );
    //(void) new QShortcut( Qt::ALT | Qt::Key_Enter, this, SLOT( toggleFullScreen() ) );
    (void) new QShortcut( key_sequence( Qt::ALT, Qt::Key_Return ),
                          this, SLOT( toggleFullScreen() ) );
    (void) new QShortcut( key_sequence( Qt::ALT, Qt::Key_Enter ),
                          this, SLOT( toggleFullScreen() ) );

    // qt style menu group
    M_style_act_group = new QActionGroup( this );
    Q_FOREACH ( QString style_name, QStyleFactory::keys() )
    {
        QAction * subaction = new QAction( M_style_act_group );
        subaction->setText( style_name );
        subaction->setData( style_name );
        subaction->setCheckable( true );
        if ( style_name.toLower() == QApplication::style()->objectName().toLower() )
        {
            subaction->setChecked( true );
        }
        connect( subaction, SIGNAL( triggered( bool ) ),
                 this, SLOT( changeStyle( bool ) ) );
    }

    // the color scheme of the widgets: checked by applyUIColorScheme()
    M_ui_color_scheme_act_group = new QActionGroup( this );
    {
        const struct {
            UIColorScheme scheme;
            const char * text;
            const char * tip;
        } schemes[] = {
            { UIColorScheme::System, QT_TR_NOOP( "System" ), QT_TR_NOOP( "Use the color scheme of the desktop for the menus, the tool bars and the dialogs." ) },
            { UIColorScheme::Light, QT_TR_NOOP( "Light" ), QT_TR_NOOP( "Use the light color scheme for the menus, the tool bars and the dialogs." ) },
            { UIColorScheme::Dark, QT_TR_NOOP( "Dark" ), QT_TR_NOOP( "Use the dark color scheme for the menus, the tool bars and the dialogs." ) },
        };
        for ( const auto & s : schemes )
        {
            QAction * act = new QAction( tr( s.text ), M_ui_color_scheme_act_group );
            act->setObjectName( "ui_color_scheme_" + uiColorSchemeName( s.scheme ) );
            act->setStatusTip( tr( s.tip ) );
            act->setData( uiColorSchemeName( s.scheme ) );
            act->setCheckable( true );
        }
    }
    connect( M_ui_color_scheme_act_group, &QActionGroup::triggered,
             this, &MainWindow::changeUIColorScheme );

    // show/hide player type dialog
    M_show_player_type_dialog_act = new QAction( tr( "Player Type List" ), this );
    M_show_player_type_dialog_act->setShortcut( tr( "Ctrl+H" ) );
    M_show_player_type_dialog_act->setStatusTip( tr( "Show player type list dialog." ) );
    connect( M_show_player_type_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showPlayerTypeDialog() ) );
    this->addAction( M_show_player_type_dialog_act );

    // show/hide config dialog
    M_show_config_dialog_act = new QAction( tr( "Preference" ), this );
    M_show_config_dialog_act->setShortcut( tr( "Ctrl+V" ) );
    M_show_config_dialog_act->setStatusTip( tr( "Show view config dialog." ) );
    connect( M_show_config_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showConfigDialog() ) );
    this->addAction( M_show_config_dialog_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsHelp()
{

}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenus()
{
    createMenuFile();
    createMenuMonitor();
    createMenuReferee();
    createMenuView();
    createMenuHelp();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuFile()
{
    QMenu * menu = menuBar()->addMenu( tr( "&File" ) );

    menu->addAction( M_open_act );
    menu->addSeparator();
    menu->addAction( M_open_url_act );
    menu->addAction( M_browse_logs_act );
    menu->addSeparator();
    menu->addAction( M_save_copy_act );
    menu->addSeparator();
    menu->addAction( M_save_image_act );
    {
        // the export: its dialog, and the range to export marked here
        // (D11 of docs/plan/2026-11-22-03_frame-export.md)
        QMenu * submenu = menu->addMenu( tr( "&Export Images / Video" ) );
        submenu->setObjectName( "export_menu" );
        submenu->setToolTipsVisible( true );
        submenu->addAction( M_export_act );
        submenu->addSeparator();
        submenu->addAction( M_mark_start_act );
        submenu->addAction( M_mark_end_act );
        submenu->addAction( M_clear_marks_act );
    }

    menu->addSeparator();

    menu->addAction( M_exit_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuMonitor()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Monitor" ) );

    menu->addAction( M_connect_monitor_act );
    menu->addAction( M_connect_monitor_to_act );
    menu->addAction( M_disconnect_monitor_act );

    menu->addSeparator();

    menu->addAction( M_live_mode_act );
    menu->addAction( M_live_delay_act );
    menu->addAction( M_loop_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuReferee()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Referee" ) );

    menu->addAction( M_kick_off_act );

    menu->addSeparator();

    menu->addAction( M_yellow_card_act );
    menu->addAction( M_red_card_act );

    menu->addSeparator();

    {
        QMenu * submenu = menu->addMenu( tr( "Change Playmode" ) );

        const char * playmode_strings[] = PLAYMODE_STRINGS;
        for ( const rcss::rcg::PlayMode mode : changePlayModeModes() )
        {
            QAction * act = submenu->addAction( QString::fromLatin1( playmode_strings[mode] ) );
            connect( act, &QAction::triggered,
                     this, [this, mode]() { changePlayMode( mode ); } );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuView()
{
    QMenu * menu = menuBar()->addMenu( tr( "&View" ) );

    menu->addAction( M_toggle_menu_bar_act );
    menu->addAction( M_toggle_tool_bar_act );
    menu->addAction( M_toggle_status_bar_act );

    menu->addSeparator();

    menu->addAction( M_toggle_view_3d_act );
    {
        QMenu * camera_menu = menu->addMenu( tr( "3D Camera" ) );
        camera_menu->addActions( M_camera_3d_act_group->actions() );
        camera_menu->addSeparator();
        camera_menu->addAction( M_next_camera_3d_act );
        camera_menu->addSeparator();
        camera_menu->addActions( M_viewpoint_act_group->actions() );
        camera_menu->addAction( M_next_viewpoint_act );
    }

    menu->addSeparator();

    menu->addAction( M_toggle_whistle_act );

    menu->addSeparator();

    menu->addAction( M_show_player_type_dialog_act );

    menu->addSeparator();

    menu->addAction( M_full_screen_act );

    {
        QMenu * submenu = menu->addMenu( tr( "Window &Style" ) );
        Q_FOREACH ( QAction * action, M_style_act_group->actions() )
        {
            submenu->addAction( action );
        }
    }
    {
        QMenu * submenu = menu->addMenu( tr( "UI &Color Scheme" ) );
        submenu->addActions( M_ui_color_scheme_act_group->actions() );
    }
    menu->addAction( M_show_config_dialog_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuHelp()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Help" ) );
    //menu->addAction( M_about_act );
    {
        QAction * act = menu->addAction( tr( "About" ), this, SLOT( about() ) );
        act->setStatusTip( tr( "Show the about dialog." ) );
    }
    {
        QAction * act = menu->addAction( tr( "Shortcut Keys" ), this, SLOT( printShortcutKeys() ) );
        act->setStatusTip( tr( "Print available shortcut keys." ) );
    }

    menu->addSeparator();

    menu->addAction( tr( "About Qt" ), qApp, SLOT( aboutQt() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createToolBars()
{
    M_log_player_tool_bar = this->addToolBar( tr( "LogPlayer" ) );
    M_log_player_tool_bar->setAllowedAreas( Qt::TopToolBarArea | Qt::BottomToolBarArea );

    //
    // create log player control panel
    //

    QFrame * control_panel = new QFrame();
    QHBoxLayout * button_layout = new QHBoxLayout();
    button_layout->setContentsMargins( 4, 4, 12, 4 );
    button_layout->setSpacing( 4 );

    // the file and the server, as the web version's tool bar
    for ( QAction * act : { M_open_act, M_connect_monitor_to_act, M_disconnect_monitor_act, M_kick_off_act } )
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( act );
        button->setFocusPolicy( Qt::NoFocus );
        button_layout->addWidget( button );
    }
    button_layout->addSpacing( 8 );

    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 24, 24 ) );
        button->setDefaultAction( M_live_mode_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_live_delay_act );
        button->setFocusPolicy( Qt::NoFocus );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 24, 24 ) );
        button->setDefaultAction( M_log_player_play_or_stop_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_step_backward_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_step_forward_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_decelerate_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_accelerate_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_previous_score_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_log_player_next_score_act );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setIconSize( QSize( 16, 16 ) );
        button->setDefaultAction( M_loop_act );
        button->setFocusPolicy( Qt::NoFocus );
        button_layout->addWidget( button );
    }
    {
        QToolButton * button = new QToolButton();
        button->setToolButtonStyle( Qt::ToolButtonTextOnly );
        button->setDefaultAction( M_toggle_view_3d_act );
        button_layout->addWidget( button );
    }
    {
        // the cameras of the 3D view, shown with it. It takes no focus, so
        // that the keys stay with the view.
        M_camera_3d_combo = new QComboBox();
        M_camera_3d_combo->setFocusPolicy( Qt::NoFocus );
        M_camera_3d_combo->setToolTip( tr( "The camera of the 3D view. (" )
                                       + M_next_camera_3d_act->shortcut().toString() + tr( ": next)" ) );
        for ( QAction * act : M_camera_3d_act_group->actions() )
        {
            M_camera_3d_combo->addItem( act->text(), act->data() );
        }
        M_camera_3d_combo->setCurrentIndex( M_camera_3d_combo->findData( static_cast< int >( Options::instance().camera3D() ) ) );
        M_camera_3d_combo->setVisible( false );
        connect( M_camera_3d_combo, QOverload< int >::of( &QComboBox::activated ),
                 this, [this]( int index ) {
                     setCamera3D( static_cast< CameraMode >( M_camera_3d_combo->itemData( index ).toInt() ) );
                 } );
        button_layout->addWidget( M_camera_3d_combo );
    }
    {
        // the viewpoints of the whole pitch, shown with the 3D view
        M_viewpoint_button = new QToolButton();
        M_viewpoint_button->setText( tr( "Whole Pitch" ) );
        M_viewpoint_button->setToolTip( tr( "Viewpoints of the whole pitch (I: from the side, " )
                                        + M_next_viewpoint_act->shortcut().toString() + tr( ": the next)" ) );
        M_viewpoint_button->setFocusPolicy( Qt::NoFocus );
        M_viewpoint_button->setPopupMode( QToolButton::InstantPopup );
        QMenu * menu = new QMenu( M_viewpoint_button );
        menu->addActions( M_viewpoint_act_group->actions() );
        M_viewpoint_button->setMenu( menu );
        M_viewpoint_button->setVisible( false );
        M_viewpoint_button->setEnabled( M_viewpoint_act_group->isEnabled() );
        button_layout->addWidget( M_viewpoint_button );
    }

    control_panel->setLayout( button_layout );
    M_log_player_tool_bar->addWidget( control_panel );

    // the position in the log: after the buttons, or in a second row below
    // them when the window is too narrow for both (updateToolBarRows())
    M_position_tool_bar = this->addToolBar( tr( "Position" ) );
    M_position_tool_bar->setAllowedAreas( Qt::TopToolBarArea | Qt::BottomToolBarArea );


    //
    //
    //

    LogPlayerSlider * log_player_slider = new LogPlayerSlider();
    M_log_player_slider = log_player_slider;
    M_position_tool_bar->addWidget( log_player_slider );
    // the ranges to export on it
    connect( M_export_ranges, &ExportRangeList::changed,
             this, &MainWindow::updateRangeMarks );

    connect( log_player_slider, SIGNAL( valueChanged( int ) ),
             M_log_player, SLOT( goToIndex( int ) ) );
    connect( M_log_player, SIGNAL( indexUpdated( size_t, size_t ) ),
             log_player_slider, SLOT( updateIndex( size_t, size_t ) ) );

    //
    // after the slider, as the web version's tool bar: the cycle and the
    // frame, a cycle to go to, and the time per frame
    //

    QFrame * info_panel = new QFrame();
    QHBoxLayout * info_layout = new QHBoxLayout();
    info_layout->setContentsMargins( 8, 4, 4, 4 );
    info_layout->setSpacing( 8 );

    M_frame_label = new QLabel();
    M_frame_label->setObjectName( "frame_label" );
    M_frame_label->setToolTip( tr( "The cycle (with the stopped time after a dot), and the frame of the frames" ) );
    M_frame_label->setMinimumWidth( M_frame_label->fontMetrics().horizontalAdvance( "6000.10 (88888 / 88888)" ) );
    info_layout->addWidget( M_frame_label );

    M_cycle_edit = new QLineEdit();
    M_cycle_edit->setObjectName( "cycle_edit" );
    M_cycle_edit->setPlaceholderText( tr( "cycle" ) );
    M_cycle_edit->setToolTip( tr( "Go to a cycle: its first frame, or the next one after it (Enter; Esc: back to the field)" ) );
    M_cycle_edit->setValidator( new QIntValidator( 0, 999999, M_cycle_edit ) );
    M_cycle_edit->setMaximumWidth( M_cycle_edit->fontMetrics().horizontalAdvance( "8888888" ) + 12 );
    connect( M_cycle_edit, &QLineEdit::returnPressed,
             this, &MainWindow::goToTypedCycle );
    connect( M_cycle_edit, &QLineEdit::textEdited,
             this, [this]( const QString & ) { UIPalette::markWrongField( M_cycle_edit, false ); } );
    M_cycle_edit->installEventFilter( this );
    info_layout->addWidget( M_cycle_edit );

    M_interval_label = new QLabel();
    M_interval_label->setObjectName( "interval_label" );
    M_interval_label->setToolTip( tr( "Time per frame while playing; live, how far behind the newest frame when delayed" ) );
    M_interval_label->setMinimumWidth( std::max( M_interval_label->fontMetrics().horizontalAdvance( "5000 ms" ),
                                                 M_interval_label->fontMetrics().horizontalAdvance( tr( "LIVE -7.0 s" ) ) ) );
    info_layout->addWidget( M_interval_label );

    info_panel->setLayout( info_layout );
    M_position_tool_bar->addWidget( info_panel );

    connect( M_log_player, SIGNAL( indexUpdated( size_t, size_t ) ),
             this, SLOT( updatePlayerLabels() ) );
    for ( QAction * act : { M_log_player_play_or_stop_act, M_log_player_decelerate_act, M_log_player_accelerate_act } )
    {
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( updatePlayerLabels() ) );
    }
    updatePlayerLabels();


    M_log_player_tool_bar->setVisible( Options::instance().showToolBar() );
    M_position_tool_bar->setVisible( Options::instance().showToolBar() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createStatusBar()
{
    this->statusBar()->showMessage( tr( "Ready" ) );

    int min_width = 0;

    //

    M_position_label = new QLabel( tr( "(0.0, 0.0)" ) );

    min_width
        =
        M_position_label->fontMetrics().horizontalAdvance( tr( "(-60.0, -30.0)" ) )
        + 16;

    M_position_label->setMinimumWidth( min_width );
    M_position_label->setAlignment( Qt::AlignRight );

    this->statusBar()->addPermanentWidget( M_position_label );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createFieldCanvas()
{
    M_field_canvas = new FieldCanvas( M_disp_holder );

    createRefereeMenu();
    connect( M_field_canvas, &FieldCanvas::refereeMenuRequested,
             M_referee_menu, &RefereeMenu::exec );

    // the 2D view, and the 3D view when it is first shown
    M_view_stack = new QStackedWidget();
    M_view_stack->addWidget( M_field_canvas );
    this->setCentralWidget( M_view_stack );
    M_field_canvas->setFocus();
    // its size and place: the pixel below the 3D view or not (updateViewMargins()),
    // black when shown
    M_view_stack->installEventFilter( this );
    {
        QPalette palette = M_view_stack->palette();
        palette.setColor( QPalette::Window, Qt::black );
        M_view_stack->setPalette( palette );
        M_view_stack->setAutoFillBackground( true );
    }

    // kept while the 3D view is shown: update() does nothing on a hidden widget
    connect( this, SIGNAL( viewUpdated() ),
             M_field_canvas, SLOT( update() ) );

    connect( M_field_canvas, SIGNAL( mouseMoved( const QPoint & ) ),
             this, SLOT( updatePositionLabel( const QPoint & ) ) );
}

/*-------------------------------------------------------------------*/
/*!
  The menu of a right click on the field. The 2D view and the 3D view tell
  where the click aims at, and the items send the commands from there.
 */
void
MainWindow::createRefereeMenu()
{
    M_referee_menu = new RefereeMenu( this );

    connect( M_referee_menu, &RefereeMenu::dropBall,
             this, [this]( double x, double y ) { dropBall( x, y ); } );
    connect( M_referee_menu, &RefereeMenu::freeKickLeft,
             this, [this]( double x, double y ) { freeKickLeft( x, y ); } );
    connect( M_referee_menu, &RefereeMenu::freeKickRight,
             this, [this]( double x, double y ) { freeKickRight( x, y ); } );
    connect( M_referee_menu, &RefereeMenu::yellowCard,
             this, [this]( const RefereeTarget & target ) { yellowCard( target ); } );
    connect( M_referee_menu, &RefereeMenu::redCard,
             this, [this]( const RefereeTarget & target ) { redCard( target ); } );
    connect( M_referee_menu, &RefereeMenu::playModeChanged,
             this, [this]( int mode, const RefereeTarget & target )
                   {
                       // without a point (3D: above the horizon), from the ball
                       if ( target.has_point_ )
                       {
                           changePlayMode( mode, target.x_, target.y_ );
                       }
                       else
                       {
                           changePlayMode( mode );
                       }
                   } );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createConfigDialog()
{
    if ( M_config_dialog )
    {
        return;
    }

    M_config_dialog = new ConfigDialog( this, M_disp_holder );

    M_config_dialog->hide();

    connect( M_config_dialog, SIGNAL( configured() ),
             this, SIGNAL( viewUpdated() ) );

    connect( M_config_dialog, SIGNAL( canvasResized( const QSize & ) ),
             this, SLOT( resizeCanvas( const QSize & ) ) );

    connect( M_config_dialog, SIGNAL( liveDelayChanged() ),
             this, SLOT( applyLiveDelay() ) );

    connect( M_config_dialog, SIGNAL( whistleChanged() ),
             this, SLOT( applyWhistle() ) );
    connect( M_config_dialog, SIGNAL( whistleTried() ),
             this, SLOT( tryWhistle() ) );

    // register short cut keys
    {
        // z
        QAction * act = new QAction( tr( "ZoomIn" ), this );
        act->setShortcut( Qt::Key_Z );
        act->setStatusTip( tr( "Zoom in." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( zoomIn() ) );
    }
    {
        // x
        QAction * act = new QAction( tr( "ZoomOut" ), this );
        act->setShortcut( Qt::Key_X );
        act->setStatusTip( tr( "Zoom out." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( zoomOut() ) );
    }
    {
        // Ctrl + z
        QAction * act = new QAction( tr( "ZoomOut" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_Z ) );
        act->setStatusTip( tr( "Zoom out." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( zoomOut() ) );
    }
    {
        // i
        QAction * act = new QAction( tr( "Fit Field Size" ), this );
        act->setShortcut( Qt::Key_I );
        act->setStatusTip( tr( "Fit field size to the screen. In 3D, the whole pitch from the side." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( fitToScreen() ) );
    }

    // field style
//     {
//         QAction * act = new QAction( tr( "Show Keepaway Area" ), this );
//         act->setStatusTip( tr( "Show keepaway area." ) );
//         this->addAction( act );
//         connect( act, SIGNAL( triggered() ),
//                  M_config_dialog, SLOT( toggleShowKeepawayArea() ) );
//     }

    // player detail
    {
        // n
        QAction * act = new QAction( tr( "Show Player Number" ), this );
        act->setShortcut( Qt::Key_N );
        act->setStatusTip( tr( "Show/Hide player number." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowPlayerNumber() ) );
    }
    {
        // h
        QAction * act = new QAction( tr( "Show Player Type Id" ), this );
        act->setShortcut( Qt::Key_H );
        act->setStatusTip( tr( "Show/Hide player type id." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowPlayerType() ) );
    }
    {
        // s
        QAction * act = new QAction( tr( "Show Stamina" ), this );
        act->setShortcut( Qt::Key_S );
        act->setStatusTip( tr( "Show/Hide player's stamina." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowStamina() ) );
    }
    {
        // v
        QAction * act = new QAction( tr( "Show View Area" ), this );
        act->setShortcut( Qt::Key_V );
        act->setStatusTip( tr( "Show/Hide player's view area." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowViewArea() ) );
    }
    {
        // c
        QAction * act = new QAction( tr( "Show Catch Area" ), this );
        act->setShortcut( Qt::Key_C );
        act->setStatusTip( tr( "Show/Hide goalie's catchable area." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowCatchArea() ) );
    }
    {
        // k
        QAction * act = new QAction( tr( "Show Tackle Area" ), this );
        act->setShortcut( Qt::Key_T );
        act->setStatusTip( tr( "Show/Hide player's tackle area if player can tackle the ball." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowTackleArea() ) );
    }
    {
        // k
        QAction * act = new QAction( tr( "Show Kick Accel Area" ), this );
        act->setShortcut( Qt::Key_K );
        act->setStatusTip( tr( "Show/Hide player's kick accel area if player can kick the ball." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowKickAccelArea() ) );
    }
    {
        // Ctrl + a
        QAction * act = new QAction( tr( "Show Pointto" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_A ) );
        act->setStatusTip( tr( "Show/Hide player's pointing position." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowPointto() ) );
    }

    // show/hide
    {
        // Ctrl + s
        QAction * act = new QAction( tr( "Show Score Board" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_S ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowScoreBoard() ) );
    }
    {
        // Ctrl + b
        QAction * act = new QAction( tr( "Show Ball" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_B ) );
        act->setStatusTip( tr( "Show/Hide ball." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowBall() ) );
    }
    {
        // Ctrl + p
        QAction * act = new QAction( tr( "Show Players" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_P ) );
        act->setStatusTip( tr( "Show/Hide players." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowPlayer() ) );
    }
    {
        // Ctrl + f
        QAction * act = new QAction( tr( "Show Flags" ), this );
        act->setShortcut( key_sequence( Qt::CTRL, Qt::Key_F ) );
        act->setStatusTip( tr( "Show/Hide flags." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowFlag() ) );
    }
    {
        // o
        QAction * act = new QAction( tr( "Show Offside Line" ), this );
        act->setShortcut( Qt::Key_O );
        act->setStatusTip( tr( "Show/Hide offside lines." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleShowOffsideLine() ) );
    }

    // 1-9, 0 (10) and - (11) select a left player, and with Ctrl a right
    // player. The action has the number of the player (1-11 left, 12-22
    // right) as its data.
    for ( int unum = 1; unum <= 11; ++unum )
    {
        const Qt::Key key = ( unum == 11 ? Qt::Key_Minus
                              : unum == 10 ? Qt::Key_0
                              : static_cast< Qt::Key >( Qt::Key_0 + unum ) );
        {
            QAction * act = new QAction( QString( "Select Left %1" ).arg( unum ), this );
            act->setShortcut( QKeySequence( key ) );
            act->setData( unum );
            act->setStatusTip( QString( "Select left player %1" ).arg( unum ) );
            this->addAction( act );
            connect( act, SIGNAL( triggered() ),
                     M_config_dialog, SLOT( selectPlayerWithKey() ) );
        }
        {
            QAction * act = new QAction( QString( "Select Right %1" ).arg( unum ), this );
            act->setShortcut( key_sequence( Qt::CTRL, key ) );
            act->setData( unum + 11 );
            act->setStatusTip( QString( "Select right player %1" ).arg( unum ) );
            this->addAction( act );
            connect( act, SIGNAL( triggered() ),
                     M_config_dialog, SLOT( selectPlayerWithKey() ) );
        }
    }
    // b
    {
        QAction * act = new QAction( tr( "Focus Ball" ), this );
        act->setShortcut( Qt::Key_B );
        act->setStatusTip( tr( "Toggle automatic ball focus mode." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleFocusBall() ) );
    }
    // p
    {
        QAction * act = new QAction( tr( "Focus selected player" ), this );
        act->setShortcut( Qt::Key_P );
        act->setStatusTip( tr( "Toggle automatic player focus mode." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleFocusPlayer() ) );
    }
    // a
    {
        QAction * act = new QAction( tr( "Select the ball nearest player automatically" ), this );
        act->setShortcut( Qt::Key_A );
        act->setStatusTip( tr( "Toggle automatic player selection from all players." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleSelectAutoAll() ) );
    }
    // l
    {
        QAction * act = new QAction( tr( "Select the ball nearest left player automatically" ), this );
        act->setShortcut( Qt::Key_L );
        act->setStatusTip( tr( "Toggle automatic player selection from left team." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleSelectAutoLeft() ) );
    }
    // r
    {
        QAction * act = new QAction( tr( "Select the ball nearest right player automatically" ), this );
        act->setShortcut( Qt::Key_R );
        act->setStatusTip( tr( "Toggle automatic player selection from right team." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( toggleSelectAutoRight() ) );
    }
    // u
    {
        QAction * act = new QAction( tr( "Unselect player" ), this );
        act->setShortcut( Qt::Key_U );
        act->setStatusTip( tr( "Unselect the player." ) );
        this->addAction( act );
        connect( act, SIGNAL( triggered() ),
                 M_config_dialog, SLOT( setUnselect() ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::resizeEvent( QResizeEvent * event )
{
    QMainWindow::resizeEvent( event );
    updateToolBarRows();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::updateToolBarRows()
{
    if ( ! M_log_player_tool_bar
         || ! M_position_tool_bar )
    {
        return;
    }
    // only for the two in one area, as they are made (the user may move them)
    if ( M_log_player_tool_bar->isHidden()
         || M_position_tool_bar->isHidden()
         || M_log_player_tool_bar->isFloating()
         || M_position_tool_bar->isFloating()
         || toolBarArea( M_log_player_tool_bar ) != toolBarArea( M_position_tool_bar ) )
    {
        return;
    }
    // The buttons as wide as they want, and the position as narrow as it
    // can be with all its parts shown: its widgets' least widths, not the
    // tool bar's minimumSizeHint(), which hides them behind its extension
    // button.
    const QStyle * style = M_position_tool_bar->style();
    int position = style->pixelMetric( QStyle::PM_ToolBarHandleExtent, nullptr, M_position_tool_bar )
        + 2 * ( style->pixelMetric( QStyle::PM_ToolBarFrameWidth, nullptr, M_position_tool_bar )
                + style->pixelMetric( QStyle::PM_ToolBarItemMargin, nullptr, M_position_tool_bar ) );
    for ( QAction * act : M_position_tool_bar->actions() )
    {
        if ( const QWidget * w = M_position_tool_bar->widgetForAction( act ) )
        {
            position += std::max( w->minimumWidth(), w->minimumSizeHint().width() )
                + style->pixelMetric( QStyle::PM_ToolBarItemSpacing, nullptr, M_position_tool_bar );
        }
    }
    const int margin = 8;
    const bool wrap = ( M_log_player_tool_bar->sizeHint().width() + position + margin > width() );
    if ( wrap != toolBarBreak( M_position_tool_bar ) )
    {
        if ( wrap ) insertToolBarBreak( M_position_tool_bar );
        else removeToolBarBreak( M_position_tool_bar );
    }
}

/*-------------------------------------------------------------------*/
/*!
  the tool bar's frame label ("cycle (frame / frames)", the stopped time
  after a dot) and the time per frame while playing
 */
void
MainWindow::updatePlayerLabels()
{
    if ( ! M_frame_label ) return;

    const DispConstPtr disp = M_disp_holder.currentDisp();
    const std::size_t count = M_disp_holder.dispCont().size();
    if ( ! disp || count == 0 )
    {
        M_frame_label->clear();
        M_interval_label->clear();
        M_cycle_edit->setEnabled( false );
        return;
    }
    const rcss::rcg::ShowInfoT & show = disp->show_;
    const QString cycle = ( show.stime_ > 0
                            ? QString( "%1.%2" ).arg( show.time_ ).arg( show.stime_ )
                            : QString::number( show.time_ ) );
    M_frame_label->setText( QString( "%1 (%2 / %3)" ).arg( cycle ).arg( M_disp_holder.currentIndex() + 1 ).arg( count ) );
    if ( M_log_player->isDelayedLive() )
    {
        // the delayed live view: how far behind the newest frame (§5.10)
        M_interval_label->setText( tr( "LIVE -%1 s" ).arg( Options::instance().liveDelaySeconds(), 0, 'f', 1 ) );
    }
    else
    {
        M_interval_label->setText( QString( "%1 ms" ).arg( M_log_player->interval() ) );
    }
    M_cycle_edit->setEnabled( true );
}

/*-------------------------------------------------------------------*/
/*!
  go to the cycle typed in the tool bar, and give the keys back to the
  field; the field turns red if the log has no such cycle
 */
void
MainWindow::goToTypedCycle()
{
    bool ok = false;
    const int cycle = M_cycle_edit->text().trimmed().toInt( &ok );
    if ( ! ok
         || M_disp_holder.getIndex( cycle ) == DispHolder::INVALID_INDEX )
    {
        UIPalette::markWrongField( M_cycle_edit, true );
        return;
    }
    M_log_player->goToCycle( cycle );
    UIPalette::markWrongField( M_cycle_edit, false );
    M_cycle_edit->clear();
    focusView();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleLoop( bool on )
{
    Options::instance().setAutoLoopMode( on );
}

/*-------------------------------------------------------------------*/
/*!
  the delayed live view on or off from the tool bar or the menu: live, the
  view jumps back by the delay or on to the newest frame (§5.10)
 */
void
MainWindow::toggleLiveDelay( bool on )
{
    Options & opt = Options::instance();
    opt.setLiveDelay( on );
    M_log_player->applyLiveDelay();
    if ( M_config_dialog )
    {
        M_config_dialog->updateLiveDelay();
    }
    updatePlayerLabels();
    this->statusBar()->showMessage( on
                                    ? tr( "Live delay: %1 s" ).arg( opt.liveDelaySeconds(), 0, 'f', 1 )
                                    : tr( "Live delay: off" ),
                                    3000 );
}

/*-------------------------------------------------------------------*/
/*!
  the options of the delayed live view changed in the settings dialog: the
  action follows them, and the view if live
 */
void
MainWindow::applyLiveDelay()
{
    {
        const QSignalBlocker blocker( M_live_delay_act );
        M_live_delay_act->setChecked( Options::instance().liveDelay() );
    }
    updateLiveDelayTips();
    M_log_player->applyLiveDelay();
    updatePlayerLabels();
}

/*-------------------------------------------------------------------*/
/*!
  the referee's whistle on or off from the menu: saved now (not the one
  given by the command line, as the color scheme)
 */
void
MainWindow::toggleWhistle( bool on )
{
    Options & opt = Options::instance();
    opt.setWhistle( on );
    opt.writeWhistle();
    if ( ! on )
    {
        M_whistle->stop();
    }
    M_whistle->updateHold();
    if ( M_config_dialog )
    {
        M_config_dialog->updateWhistle();
    }
    this->statusBar()->showMessage( on
                                    ? tr( "Referee's whistle: on" )
                                    : tr( "Referee's whistle: off" ),
                                    3000 );
}

/*-------------------------------------------------------------------*/
/*!
  the whistle's options changed in the settings dialog (saved there): the
  action follows them
 */
void
MainWindow::applyWhistle()
{
    {
        const QSignalBlocker blocker( M_toggle_whistle_act );
        M_toggle_whistle_act->setChecked( Options::instance().whistle() );
    }
    if ( ! Options::instance().whistle() )
    {
        M_whistle->stop();
    }
    M_whistle->updateHold();
}

/*-------------------------------------------------------------------*/
/*!
  the settings dialog's Test (while the whistle is on): the short whistle
  at the volume
 */
void
MainWindow::tryWhistle()
{
    M_whistle->blow( WhistleKind::Short );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::updateLiveDelayTips()
{
    if ( ! M_live_delay_act ) return;
    const QString seconds = QString::number( Options::instance().liveDelaySeconds(), 'f', 1 );
    M_live_delay_act->setStatusTip( tr( "Draw a live game %1 s behind its newest frame, so that the 3D view knows "
                                        "the touches ahead (the seconds in the settings). The referee's operations "
                                        "reach the server at once." ).arg( seconds ) );
    M_live_delay_act->setToolTip( tr( "Live delay (%1 s)" ).arg( seconds ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
MainWindow::eventFilter( QObject * watched,
                         QEvent * event )
{
    if ( watched == M_view_stack
         && ( event->type() == QEvent::Resize
              || event->type() == QEvent::Move ) )
    {
        updateViewMargins();
    }
    if ( watched == M_cycle_edit
         && event->type() == QEvent::KeyPress
         && static_cast< QKeyEvent * >( event )->key() == Qt::Key_Escape )
    {
        M_cycle_edit->clear();
        UIPalette::markWrongField( M_cycle_edit, false );
        focusView();
        return true;
    }
#ifdef HAVE_3D_VIEW
    // a game log dragged over the 3D view, a window of its own: as over the
    // widgets (if the platform gives the drag to that window)
    if ( watched != nullptr
         && watched == M_view_3d
         && ( event->type() == QEvent::DragEnter
              || event->type() == QEvent::DragMove
              || event->type() == QEvent::Drop ) )
    {
        if ( event->type() == QEvent::Drop )
        {
            dropEvent( static_cast< QDropEvent * >( event ) );
        }
        else
        {
            dragMoveEvent( static_cast< QDragMoveEvent * >( event ) );
        }
        return true;
    }
#endif
    return QMainWindow::eventFilter( watched, event );
}

/*-------------------------------------------------------------------*/
/*!
  The palette changes, e.g. when the desktop changes to a dark theme.
 */
void
MainWindow::changeEvent( QEvent * event )
{
    if ( event->type() == QEvent::PaletteChange )
    {
        // the wrong fields in this window and its dialogs, in the new colors
        UIPalette::updateWrongMarks( this );
    }
    // full screen or not (the views' stack may keep its size)
    if ( event->type() == QEvent::WindowStateChange )
    {
        updateViewMargins();
    }

    QMainWindow::changeEvent( event );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::closeEvent( QCloseEvent * event )
{
    event->ignore();

    qApp->quit();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::wheelEvent( QWheelEvent * event )
{
    stepByWheel( event->angleDelta().y() );
    event->accept();
}

/*-------------------------------------------------------------------*/
/*!
  down: a frame forward; up: back
 */
void
MainWindow::stepByWheel( const int delta )
{
    if ( delta < 0 )
    {
        M_log_player_step_forward_act->trigger();
    }
    else
    {
        M_log_player_step_backward_act->trigger();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openGameLogFile( const QString & filepath )
{
    if ( ! QFile::exists( filepath ) )
    {
        qDebug().nospace() << "File: " << filepath << " does not exist.";
        return;
    }

    // a download going on is not opened after this one
    cancelDownload();

    M_log_player->stop();
    disconnectMonitor();

    // the game log shown is gone, whether this one opens or not
    M_game_log_path.clear();
    M_save_copy_act->setEnabled( false );

    if ( ! openGameLogFileImpl( filepath ) )
    {
        updateExportAction();
        QString err_msg = tr( "Failed to read [" );
        err_msg += filepath;
        err_msg += tr( "]" );
        if ( Options::instance().autoQuitMode() )
        {
            err_msg += tr( "\nQuit the application...");
        }

        QMessageBox::critical( this,
                               tr( "Error" ),
                               err_msg,
                               QMessageBox::Ok, QMessageBox::NoButton );
        this->setWindowTitle( tr( PACKAGE_NAME ) );
        this->statusBar()->showMessage( tr( "Ready" ) );

        if ( Options::instance().autoQuitMode() )
        {
            QTimer::singleShot( 100, qApp, SLOT( quit() ) );
        }

        return;
    }

    if ( M_disp_holder.dispCont().empty() )
    {
        QString err_msg = tr( "Empty log file [" );
        err_msg += filepath;
        err_msg += tr( "]" );
        if ( Options::instance().autoQuitMode() )
        {
            err_msg += tr( "\nQuit the application...");
        }

        QMessageBox::critical( this,
                               tr( "Error" ),
                               err_msg,
                               QMessageBox::Ok, QMessageBox::NoButton );
        this->setWindowTitle( tr( PACKAGE_NAME ) );
        this->statusBar()->showMessage( tr( "Ready" ) );

        if ( Options::instance().autoQuitMode() )
        {
            QTimer::singleShot( 100, qApp, SLOT( quit() ) );
        }

        return;
    }

    if ( M_player_type_dialog
         && M_player_type_dialog->isVisible() )
    {
        M_player_type_dialog->updateData();
    }

    if ( M_config_dialog )
    {
        M_config_dialog->fitToScreen();
    }

    // set window title
    QFileInfo fileinfo( filepath );
    QString name = fileinfo.fileName();
    if ( name.length() > 128 )
    {
        name.replace( 125, name.length() - 125, tr( "..." ) );
    }
    this->setWindowTitle( name + tr( " - " ) + tr( PACKAGE_NAME ) );
    this->statusBar()->showMessage( name );

    //M_log_player_slider->updateIndex( 0, M_disp_holder.dispCont().size() );
    M_log_player->goToFirst();

    M_game_log_path = QFileInfo( filepath ).absoluteFilePath();
    M_save_copy_act->setEnabled( true );
    updateExportAction();

    M_toggle_tool_bar_act->setChecked( true );

    if ( Options::instance().autoQuitMode() )
    {
        M_log_player->playForward();
    }

    emit viewUpdated();
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
MainWindow::openGameLogFileImpl( const QString & filepath )
{
    M_disp_holder.clear();
    M_whistle->clear();
    // the ranges to export were of the log before
    M_export_ranges->clear();

    RCGHandler handler( this, M_disp_holder );
    // // show progress dialog
    // QProgressDialog progress_dialog( this );
    // progress_dialog.setWindowTitle( QObject::tr( "parsing a game log file..." ) );
    // progress_dialog.setRange( 0, 6000 );
    // progress_dialog.setValue( 0 );
    // progress_dialog.setLabelText( QObject::tr( "Time: 0" ) );
    // progress_dialog.setCancelButton( 0 ); // no cancel button
    // progress_dialog.setMinimumDuration( 0 ); // no duration

    QElapsedTimer timer;
    timer.start();

    // read the whole file into memory and parse it there (game_log_file.h)
    if ( ! loadGameLogFile( QFile::encodeName( filepath ).toStdString(), handler ) )
    {
        return false;
    }
    // int count = 0;
    // while ( parser->parse( fin, M_disp_holder ) )
    // {
    //     ++count;
    //     if ( count % 32 == 1 )
    //     {
    //         if ( ! M_disp_holder.dispCont().empty() )
    //         {
    //             int time = M_disp_holder.dispCont().back()->show_.time_;
    //             if ( time > progress_dialog.maximum() )
    //             {
    //                 progress_dialog.setMaximum( progress_dialog.maximum() + 6000 );
    //             }
    //             progress_dialog.setValue( time );
    //             progress_dialog.setLabelText( QString( "Time: %1" ).arg( time ) );
    //         }
    //     }

    //     if ( count % 512 == 1 )
    //     {
    //         qApp->processEvents();
    //         std::fprintf( stdout, "parsing... %d\r", count );
    //         std::fflush( stdout );
    //     }
    // }

    std::cerr << "parsing elapsed " << timer.elapsed() << " [ms]" << std::endl;

    // if ( ! fin.eof() )
    // {
    //     std::cerr << "Failed to parse the rcg file [" << filepath.toStdString() << "]."
    //               << std::endl;
    //     fin.close();
    //     return false;
    // }

    std::cerr << "opened rcg file [" << filepath.toStdString()
              << "]. data size = "
              << M_disp_holder.dispCont().size()
              << std::endl;

    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitorTo( const char * hostname )
{
    if ( std::strlen( hostname ) == 0 )
    {
        std::cerr << "Empty host name. Connection failed." << std::endl;
        this->statusBar()->showMessage( tr( "Empty host name." ), 5000 );
        return;
    }

    disconnectMonitor();

    QString error;
    MonitorTransport * transport = create_monitor_transport( Options::instance().serverTransport(),
                                                             QString::fromStdString( Options::instance().serverWSPath() ),
                                                             this,
                                                             &error );
    if ( ! transport )
    {
        std::cerr << "Connection failed. " << error.toStdString() << std::endl;
        this->statusBar()->showMessage( tr( "Connection failed. %1" ).arg( error ), 5000 );
        return;
    }

    M_monitor_client = new MonitorClient( this,
                                          M_disp_holder,
                                          transport,
                                          Options::instance().clientVersion() );

    connect( M_monitor_client, SIGNAL( received() ),
             this, SLOT( receiveMonitorPacket() ) );
    connect( M_monitor_client, SIGNAL( disconnectRequested() ),
             this, SLOT( disconnectMonitor() ) );
    connect( M_monitor_client, SIGNAL( reconnectRequested() ),
             this, SLOT( reconnectMonitor() ) );
    connect( M_monitor_client, SIGNAL( errorMessage( const QString & ) ),
             this, SLOT( showMonitorError( const QString & ) ) );

    if ( ! M_monitor_client->start( QString::fromLatin1( hostname ),
                                    static_cast< quint16 >( Options::instance().serverPort() ),
                                    &error ) )
    {
        std::cerr << "Connection failed. " << error.toStdString() << std::endl;
        this->statusBar()->showMessage( tr( "Connection failed. %1" ).arg( error ), 5000 );
        delete M_monitor_client;
        M_monitor_client = static_cast< MonitorClient * >( 0 );
        return;
    }

    std::cerr << "Connect to [" << M_monitor_client->peerName().toStdString() << "] ..." << std::endl;
    this->statusBar()->showMessage( tr( "Connect to %1 ..." ).arg( M_monitor_client->peerName() ),
                                    5000 );

    // reset all data
    cancelDownload();
    M_disp_holder.clear();
    M_log_player->clear();
    M_whistle->clear();
    M_export_ranges->clear();
    M_game_log_path.clear();
    M_save_copy_act->setEnabled( false );

    if ( M_player_type_dialog )
    {
        M_player_type_dialog->hide();
    }

    if ( M_config_dialog )
    {
        M_config_dialog->fitToScreen();
    }

    Options::instance().setServerHost( hostname );

//     M_save_image_act->setEnabled( false );
//     M_open_output_act->setEnabled( true );

    M_live_mode_act->setEnabled( true );
    M_kick_off_act->setEnabled( true );
    M_connect_monitor_act->setEnabled( false );
    M_connect_monitor_to_act->setEnabled( false );
    M_disconnect_monitor_act->setEnabled( true );
    updateExportAction();

    M_log_player->setLiveMode();

    if ( ! Options::instance().showToolBar() )
    {
        M_log_player_tool_bar->hide();
        M_position_tool_bar->hide();
    }

    if ( QApplication::overrideCursor() )
    {
        QApplication::restoreOverrideCursor();
    }

}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::about()
{
    QString msg( tr( PACKAGE_NAME ) + tr( "-" ) + tr( VERSION ) + tr( "\n\n" ) );
    msg += tr( "The RoboCup Soccer Simulator Monitor (rcssmonitor) is used to view\n"
               "the simulation as it takes place by connecting to the rcssserver or\n"
               "to view the playback of a simulation by loading a game log file.\n"
               "\n"
               "The RoboCup Soccer Simulator Official Web Page:\n"
               "  http://rcsoccersim.github.io/\n"
               "Author:\n"
               "  The RoboCup Soccer Simulator Maintenance Committee." );

    QMessageBox::about( this,
                        tr( "About " ) + tr( PACKAGE_NAME ),
                        msg );

    // from Qt 4.1 documents
    /*
      about() looks for a suitable icon in four locations:

      1. It prefers parent->icon() if that exists.
      2. If not, it tries the top-level widget containing parent.
      3. If that fails, it tries the active window.
      4. As a last resort it uses the Information icon.

      The about box has a single button labelled "OK".
    */
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::printShortcutKeys()
{
    static QDialog * dialog = static_cast< QDialog * >( 0 );

    if ( ! dialog )
    {
        dialog = new QDialog( this );
        dialog->setWindowTitle( tr( "Shortcut Keys" ) );

        QVBoxLayout * layout = new QVBoxLayout();

        QTableWidget * table_widget = new QTableWidget( dialog );
        table_widget->insertColumn( 0 );
        table_widget->insertColumn( 1 );

        QStringList header;
        header.push_back( tr( "key" ) );
        header.push_back( tr( "action" ) );
        table_widget->setHorizontalHeaderLabels( header );

        table_widget->horizontalHeader()->setStretchLastSection( true );
        table_widget->horizontalHeader()->setSectionResizeMode( QHeaderView::ResizeToContents );
        table_widget->verticalHeader()->hide();

        int row = 0;

        Q_FOREACH( QAction * act, this->actions() )
        {
            if ( ! act->shortcut().isEmpty() )
            {
                table_widget->insertRow( row );
                table_widget->setItem ( row, 0, new QTableWidgetItem( act->shortcut().toString() ) );
                table_widget->setItem ( row, 1, new QTableWidgetItem( QString( act->statusTip() ).remove( QChar( '&' ) ) ) );
                ++row;
            }
        }

        table_widget->setSortingEnabled( true );
        //     std::cout <<  "table row_count = " << table_widget->rowCount()
        //               <<  "table col_count = " << table_widget->columnCount()
        //               << std::endl;

        layout->addWidget( table_widget );
        dialog->setLayout( layout );
    }

    if ( dialog )
    {
        dialog->show();
    }

#if 0
    Q_FOREACH( QAction * act, this->actions() )
    {
        if ( ! act->shortcut().isEmpty() )
        {
            std::cout << act->shortcut().toString().toStdString() << ", "
                      << QString( act->text() ).remove( QChar( '&' ) ).toStdString()
                      << '\n';
        }
    }
    std::cout << std::flush;
#endif
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::setQuitTimer()
{
    int wait_msec = ( Options::instance().autoQuitWait() > 0
                      ? Options::instance().autoQuitWait() * 1000
                      : 100 );
    QTimer::singleShot( wait_msec,
                        qApp, SLOT( quit() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openGameLogFile()
{
    static QString s_last_path;

#if defined(HAVE_LIBZ) || defined(HAVE_LIBDEFLATE)
    QString filter( tr( "Game Log files (*.rcg *.rcg.gz);;"
                        "All files (*)" ) );
#else
    QString filter( tr( "Game Log files (*.rcg);;"
                        "All files (*)" ) );
#endif
    if ( s_last_path.isEmpty() )
    {
        if ( ! Options::instance().gameLogFile().empty()
             && ! LogUrl::isUrl( QString::fromStdString( Options::instance().gameLogFile() ) ) )
        {
            s_last_path = QString::fromStdString( Options::instance().gameLogFile() );
        }
        else
        {
            s_last_path = QDir::homePath();
        }
    }

    std::cerr << "the last path [" << s_last_path.toStdString() << ']' << std::endl;

    QString file_path = QFileDialog::getOpenFileName( this,
                                                      tr( "Choose a game log file to open" ),
                                                      s_last_path,
                                                      filter );

    if ( file_path.isEmpty() )
    {
        return;
    }

    std::cerr << "open file = [" << file_path.toStdString() << ']' << std::endl;

    s_last_path = QFileInfo( file_path ).absolutePath();

    std::cerr << "update the last path [" << s_last_path.toStdString() << ']' << std::endl;

    openGameLogFile( file_path );
}

/*-------------------------------------------------------------------*/
void
MainWindow::showLogBrowser()
{
    if ( ! M_log_browser )
    {
        M_log_browser = new LogBrowserDialog( this );
        // those of the settings (the defaults at first; the first one read now,
        // the others when chosen)
        M_log_browser->setSources( Options::instance().logSources() );
        connect( M_log_browser, &LogBrowserDialog::sourcesChanged,
                 this, []( const QStringList & sources ) {
                     Options::instance().setLogSources( sources );
                     Options::instance().writeLogSources();
                 } );
        connect( M_log_browser, &LogBrowserDialog::openRequested,
                 this, [this]( const QUrl & url ) { openGameLogUrl( url.toString() ); } );
    }
    M_log_browser->show();
    M_log_browser->raise();
    M_log_browser->activateWindow();
}

/*-------------------------------------------------------------------*/
void
MainWindow::openGameLogUrl()
{
    OpenUrlDialog dialog( this, Options::instance().recentLogUrls(), M_log_cache );
    if ( dialog.exec() != QDialog::Accepted )
    {
        return;
    }
    openGameLogUrl( dialog.text() );
}

/*-------------------------------------------------------------------*/
void
MainWindow::openGameLogUrl( const QString & text )
{
    QString error;
    const QUrl url = LogUrl::parse( text, &error );
    if ( ! url.isValid() )
    {
        std::cerr << "cannot open a game log: " << error.toStdString() << std::endl;
        QMessageBox::warning( this, tr( "Open Game Log from URL" ), error );
        if ( Options::instance().autoQuitMode() )
        {
            QTimer::singleShot( 100, qApp, SLOT( quit() ) );
        }
        return;
    }
    Options::instance().addRecentLogUrl( text );
    Options::instance().writeRecentLogUrls();

    // downloaded before: from the cache
    const QString path = M_log_cache.pathOf( url );
    if ( M_log_cache.contains( url ) )
    {
        std::cerr << "open game log " << url.toString().toStdString()
                  << " from the cache " << path.toStdString() << std::endl;
        openGameLogFile( path );
        return;
    }

    cancelDownload();
    std::cerr << "download game log " << url.toString().toStdString() << std::endl;
    M_log_downloader->start( url, path );

    M_download_dialog = new QProgressDialog( this );
    M_download_dialog->setWindowTitle( tr( "Open Game Log from URL" ) );
    M_download_dialog->setLabelText( tr( "Downloading %1 ..." ).arg( LogUrl::name( url ) ) );
    M_download_dialog->setRange( 0, 0 ); // busy until the size is known
    M_download_dialog->setAutoClose( false );
    M_download_dialog->setAutoReset( false );
    M_download_dialog->setMinimumDuration( 0 );
    // not modal: a modal one runs the events in setValue(), where the end
    // of the download closed it under the call (a crash). The window stays
    // usable; opening another log or connecting stops the download.
    M_download_dialog->setWindowModality( Qt::NonModal );
    connect( M_download_dialog, &QProgressDialog::canceled,
             this, [this]() {
                 cancelDownload();
                 this->statusBar()->showMessage( tr( "The download was canceled." ), 5000 );
             } );
    M_download_dialog->show();
}

/*-------------------------------------------------------------------*/
void
MainWindow::cancelDownload()
{
    M_log_downloader->abort();
    if ( M_download_dialog )
    {
        // closing it would tell canceled() again
        QProgressDialog * dialog = M_download_dialog;
        M_download_dialog = nullptr;
        dialog->disconnect( this );
        dialog->hide();
        dialog->deleteLater();
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::showDownloadProgress( qint64 received,
                                  qint64 total )
{
    // the dialog may be gone after a call that runs the events
    const QPointer< QProgressDialog > dialog( M_download_dialog );
    if ( ! dialog ) return;

    const QString name = LogUrl::name( M_log_downloader->url() );
    if ( total > 0 )
    {
        dialog->setLabelText( tr( "Downloading %1 ...\n%2 of %3" )
                              .arg( name,
                                    OpenUrlDialog::formatBytes( received ),
                                    OpenUrlDialog::formatBytes( total ) ) );
        // in KB: the range is int. setValue() last
        dialog->setRange( 0, static_cast< int >( total / 1024 ) );
        if ( dialog ) dialog->setValue( static_cast< int >( std::min( received, total ) / 1024 ) );
    }
    else
    {
        dialog->setLabelText( tr( "Downloading %1 ...\n%2" )
                              .arg( name, OpenUrlDialog::formatBytes( received ) ) );
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::openDownloadedLog( const QString & path )
{
    cancelDownload(); // the dialog
    // opened after the downloader's call returns, out of its signal
    QTimer::singleShot( 0, this, [this, path]() { openGameLogFile( path ); } );
}

/*-------------------------------------------------------------------*/
void
MainWindow::showDownloadError( const QString & message )
{
    const QString url = M_log_downloader->url().toDisplayString();
    cancelDownload(); // the dialog

    std::cerr << "cannot download a game log: " << message.toStdString() << std::endl;
    this->statusBar()->showMessage( tr( "Cannot open the game log from the URL." ), 5000 );

    // told after the downloader's call returns: a message box runs the events
    QTimer::singleShot( 0, this, [this, url, message]() {
        QMessageBox::warning( this,
                              tr( "Open Game Log from URL" ),
                              url.isEmpty()
                              ? message
                              : tr( "Cannot open the game log from\n%1\n\n%2" ).arg( url, message ) );
        if ( Options::instance().autoQuitMode() )
        {
            QTimer::singleShot( 100, qApp, SLOT( quit() ) );
        }
    } );
}

/*-------------------------------------------------------------------*/
bool
MainWindow::saveGameLogCopy( const QString & path )
{
    if ( M_game_log_path.isEmpty()
         || ! QFile::exists( M_game_log_path ) )
    {
        return false;
    }
    if ( QFileInfo( path ).absoluteFilePath() == M_game_log_path )
    {
        return true;
    }
    if ( QFile::exists( path )
         && ! QFile::remove( path ) )
    {
        return false;
    }
    return QFile::copy( M_game_log_path, path );
}

/*-------------------------------------------------------------------*/
OffscreenView3D *
MainWindow::offscreenView3D() const
{
#ifdef HAVE_3D_VIEW
    if ( ! M_offscreen_3d )
    {
        M_offscreen_3d = new OffscreenView3D( const_cast< DispHolder & >( M_disp_holder ) );
    }
    return M_offscreen_3d;
#else
    return nullptr;
#endif
}

/*-------------------------------------------------------------------*/
QImage
MainWindow::renderImage() const
{
    if ( ! M_disp_holder.currentDisp() )
    {
        return QImage();
    }
#ifdef HAVE_3D_VIEW
    // the 3D view: drawn offscreen with its camera as it is, as large as the view
    if ( const FieldView3D * view = shownView3D() )
    {
        OffscreenView3D * offscreen = offscreenView3D();
        QString error;
        if ( ! offscreen->initialize( &error ) )
        {
            std::cerr << error.toStdString() << std::endl;
            return QImage();
        }
        const qreal ratio = view->devicePixelRatio();
        const QSize view_pixels( static_cast< int >( std::lround( view->width() * ratio ) ),
                                 static_cast< int >( std::lround( view->height() * ratio ) ) );
        return offscreen->renderStill( M_disp_holder.currentIndex(), view->camera(), view_pixels, ratio );
    }
#endif
    const qreal dpr = M_field_canvas->devicePixelRatioF();
    const QSize pixels( static_cast< int >( std::lround( M_field_canvas->width() * dpr ) ),
                        static_cast< int >( std::lround( M_field_canvas->height() * dpr ) ) );
    return M_field_canvas->renderFrame( M_disp_holder.currentIndex(), pixels, dpr );
}

/*-------------------------------------------------------------------*/
QString
MainWindow::defaultImageName() const
{
    // the game log's name without .rcg(.gz), or the program's in live
    QString name = QFileInfo( M_game_log_path ).fileName();
    if ( name.endsWith( QLatin1String( ".gz" ) ) ) name.chop( 3 );
    if ( name.endsWith( QLatin1String( ".rcg" ) ) ) name.chop( 4 );
    if ( name.isEmpty() ) name = QString::fromLatin1( PACKAGE_NAME );

    const DispConstPtr disp = M_disp_holder.currentDisp();
    if ( disp )
    {
        // the cycle as shown in the status bar: 1234, or 1234.3 when stopped
        const rcss::rcg::ShowInfoT & show = disp->show_;
        name += QLatin1Char( '-' ) + ( show.stime_ > 0
                                       ? QString( "%1.%2" ).arg( show.time_ ).arg( show.stime_ )
                                       : QString::number( show.time_ ) );
    }
    return name + QStringLiteral( ".png" );
}

/*-------------------------------------------------------------------*/
namespace {

//! write an image, PNG if the path has no extension
bool
write_image( const QImage & image,
             const QString & path,
             QString * error )
{
    if ( image.isNull() )
    {
        if ( error ) *error = QObject::tr( "There is no frame to save." );
        return false;
    }
    const QString file = ( QFileInfo( path ).suffix().isEmpty()
                           ? path + QStringLiteral( ".png" )
                           : path );
    QImageWriter writer( file );
    if ( ! writer.write( image ) )
    {
        if ( error ) *error = QObject::tr( "Could not write the image to %1:\n%2" )
                         .arg( QDir::toNativeSeparators( file ), writer.errorString() );
        return false;
    }
    if ( error ) error->clear();
    return true;
}

}

/*-------------------------------------------------------------------*/
bool
MainWindow::saveImage( const QString & path,
                       QString * error ) const
{
    return write_image( renderImage(), path, error );
}

/*-------------------------------------------------------------------*/
void
MainWindow::saveImage()
{
    static QString s_last_dir;

    // the frame shown now: the log may go on playing behind the dialog
    const QImage image = renderImage();
    if ( image.isNull() )
    {
        this->statusBar()->showMessage( tr( "There is no frame to save." ), 5000 );
        return;
    }
    if ( s_last_dir.isEmpty() )
    {
        s_last_dir = QDir::homePath();
    }

    const QString path = QFileDialog::getSaveFileName( this,
                                                       tr( "Save Image of This Frame" ),
                                                       QDir( s_last_dir ).filePath( defaultImageName() ),
                                                       tr( "PNG (*.png);;JPEG (*.jpg *.jpeg);;All files (*)" ) );
    if ( path.isEmpty() )
    {
        return;
    }
    s_last_dir = QFileInfo( path ).absolutePath();

    QString error;
    if ( write_image( image, path, &error ) )
    {
        this->statusBar()->showMessage( tr( "Saved the image to %1" ).arg( QDir::toNativeSeparators( path ) ), 5000 );
    }
    else
    {
        QMessageBox::warning( this, tr( "Save Image of This Frame" ), error );
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::saveGameLogCopy()
{
    static QString s_last_dir;

    if ( M_game_log_path.isEmpty() )
    {
        return;
    }
    if ( ! QFile::exists( M_game_log_path ) )
    {
        QMessageBox::warning( this,
                              tr( "Save a Copy of Game Log" ),
                              tr( "The file of the game log is not there any more (e.g. the cache was cleared):\n%1" )
                              .arg( QDir::toNativeSeparators( M_game_log_path ) ) );
        return;
    }
    if ( s_last_dir.isEmpty() )
    {
        s_last_dir = QDir::homePath();
    }

    const QString path = QFileDialog::getSaveFileName( this,
                                                       tr( "Save a copy of the game log" ),
                                                       QDir( s_last_dir ).filePath( QFileInfo( M_game_log_path ).fileName() ),
                                                       tr( "Game Log files (*.rcg *.rcg.gz);;All files (*)" ) );
    if ( path.isEmpty() )
    {
        return;
    }
    s_last_dir = QFileInfo( path ).absolutePath();

    if ( saveGameLogCopy( path ) )
    {
        this->statusBar()->showMessage( tr( "Saved a copy of the game log to %1" ).arg( QDir::toNativeSeparators( path ) ), 5000 );
    }
    else
    {
        QMessageBox::warning( this,
                              tr( "Save a Copy of Game Log" ),
                              tr( "Cannot save a copy of the game log to\n%1" ).arg( QDir::toNativeSeparators( path ) ) );
    }
}

/*-------------------------------------------------------------------*/
QString
MainWindow::droppedGameLog( const QMimeData * data )
{
    if ( ! data )
    {
        return QString();
    }
    if ( data->hasUrls() )
    {
        for ( const QUrl & url : data->urls() )
        {
            if ( url.isLocalFile() )
            {
                const QString path = url.toLocalFile();
                if ( QFileInfo( path ).isFile() ) return path;
                continue;
            }
            const QString scheme = url.scheme().toLower();
            if ( scheme == QLatin1String( "http" )
                 || scheme == QLatin1String( "https" ) )
            {
                return url.toString();
            }
        }
    }
    if ( data->hasText() )
    {
        const QString text = data->text().trimmed();
        if ( LogUrl::isUrl( text )
             && ! text.contains( QLatin1Char( '\n' ) ) )
        {
            return text;
        }
    }
    return QString();
}

/*-------------------------------------------------------------------*/
void
MainWindow::dragEnterEvent( QDragEnterEvent * event )
{
    if ( ! droppedGameLog( event->mimeData() ).isEmpty() )
    {
        event->acceptProposedAction();
    }
    else
    {
        event->ignore();
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::dragMoveEvent( QDragMoveEvent * event )
{
    if ( ! droppedGameLog( event->mimeData() ).isEmpty() )
    {
        event->acceptProposedAction();
    }
    else
    {
        event->ignore();
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::dropEvent( QDropEvent * event )
{
    const QString log = droppedGameLog( event->mimeData() );
    if ( log.isEmpty() )
    {
        event->ignore();
        return;
    }
    event->acceptProposedAction();

    // opened after the drop is done (the source waits for it to end)
    if ( LogUrl::isUrl( log ) )
    {
        QTimer::singleShot( 0, this, [this, log]() { openGameLogUrl( log ); } );
    }
    else
    {
        QTimer::singleShot( 0, this, [this, log]() { openGameLogFile( log ); } );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::kickOff()
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        M_monitor_client->sendKickOff();
        this->statusBar()->showMessage( tr( "KickOff" ), 3000 );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitor()
{
    std::string host = Options::instance().serverHost();
    if ( host.empty() )
    {
        host = "127.0.0.1";
    }

    connectMonitorTo( host.c_str() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitorTo()
{
    std::string host = Options::instance().serverHost();
    if ( host.empty() )
    {
        host = "127.0.0.1";
    }

    ConnectDialog dialog( this,
                          QString::fromStdString( host ),
                          Options::instance().serverTransport(),
                          Options::instance().serverPort(),
                          QString::fromStdString( Options::instance().serverWSPath() ) );
    if ( dialog.exec() != QDialog::Accepted
         || dialog.host().isEmpty() )
    {
        return;
    }

    // keep the values for connectMonitor() and reconnectMonitor().
    // the host name is stored by connectMonitorTo( const char * ).
    Options::instance().setServerTransport( dialog.transport() );
    Options::instance().setServerPort( dialog.port() );
    Options::instance().setServerWSPath( dialog.wsPath().toStdString() );

    connectMonitorTo( dialog.host().toStdString().c_str() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::disconnectMonitor()
{
    if ( M_monitor_client )
    {
        disconnect( M_monitor_client, SIGNAL( received() ),
                    this, SLOT( receiveMonitorPacket() ) );
        disconnect( M_monitor_client, SIGNAL( disconnectRequested() ),
                    this, SLOT( disconnectMonitor() ) );
        disconnect( M_monitor_client, SIGNAL( reconnectRequested() ),
                    this, SLOT( reconnectMonitor() ) );
        disconnect( M_monitor_client, SIGNAL( errorMessage( const QString & ) ),
                    this, SLOT( showMonitorError( const QString & ) ) );

        M_monitor_client->disconnect();

        // this method may be called from the slot of M_monitor_client.
        M_monitor_client->deleteLater();
        M_monitor_client = static_cast< MonitorClient * >( 0 );

        //
        // quit application if auto_quit_mode is on
        //
        if ( ! Options::instance().autoReconnectMode()
             && Options::instance().autoQuitMode() )
        {
            setQuitTimer();
        }
    }

    M_live_mode_act->setEnabled( false );
    M_kick_off_act->setEnabled( false );
    M_connect_monitor_act->setEnabled( true );
    M_connect_monitor_to_act->setEnabled( true );
    M_disconnect_monitor_act->setEnabled( false );
    updateExportAction();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::reconnectMonitor()
{
    //std::cerr << "MainWindow::reconnectMonitor()" << std::endl;
    if ( M_monitor_client )
    {
        disconnectMonitor();
        std::cerr << "Trying to reconnect ..." << std::endl;
        QTimer::singleShot( 1 * 1000,
                            this, SLOT( connectMonitor() ) );
    }
    else
    {
        connectMonitor();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showMonitorError( const QString & msg )
{
    this->statusBar()->showMessage( msg, 5000 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleMenuBar( bool checked )
{
    this->menuBar()->setVisible( checked );
}


/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleToolBar( bool checked )
{
    M_log_player_tool_bar->setVisible( checked );
    M_position_tool_bar->setVisible( checked );
    updateToolBarRows();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleStatusBar( bool checked )
{
    this->statusBar()->setVisible( checked );
}

/*-------------------------------------------------------------------*/
/*!
  Show the 3D view or the 2D view. They share the frames and the options,
  so the frame and the selected player stay as they are. The 3D view is
  made when it is first shown; where OpenGL 3.3 is not available, the
  action is disabled, with the reason in the status bar.
 */
void
MainWindow::toggleView3D( bool on )
{
#ifdef HAVE_3D_VIEW
    if ( on && ! M_field_view_3d )
    {
        const QString reason = FieldView3D::unavailableReason();
        if ( ! reason.isEmpty() )
        {
            std::cerr << "The 3D view is not available: " << reason.toStdString() << std::endl;
            M_toggle_view_3d_act->blockSignals( true );
            M_toggle_view_3d_act->setChecked( false );
            M_toggle_view_3d_act->blockSignals( false );
            M_toggle_view_3d_act->setEnabled( false );
            M_toggle_view_3d_act->setStatusTip( tr( "The 3D view is not available: " ) + reason );
            M_toggle_view_3d_act->setToolTip( M_toggle_view_3d_act->statusTip() );
            enableCamera3D( false );
            this->statusBar()->showMessage( M_toggle_view_3d_act->statusTip(), 10000 );
            Options::instance().setView3D( false );
            return;
        }

        // the view is a window of its own (drawn straight to the screen), in a
        // container widget, which takes no focus (the keys are the actions')
        FieldView3D * view = new FieldView3D( M_disp_holder, *M_log_player );
        view->setCameraMode( Options::instance().camera3D() );
        QWidget * container = QWidget::createWindowContainer( view );
        container->setFocusPolicy( Qt::NoFocus );
        // a click on it closes the menus open, as on the widgets (Wayland)
        view->installEventFilter( new PopupCloser( view ) );
        // a game log dropped on it is opened (eventFilter())
        view->installEventFilter( this );
        M_view_stack->addWidget( container );
        // kept while the 2D view is shown: hidden, the window is not exposed,
        // and update() asks for no drawing
        connect( this, &MainWindow::viewUpdated,
                 view, [view]() { view->update(); } );
        // the mouse made the camera the free camera
        connect( view, &FieldView3D::cameraModeChanged,
                 this, [this]( CameraMode mode ) { setCamera3D( mode ); } );
        // the referee's menu of a right click, at the player or the ground aimed at
        connect( view, &FieldView3D::refereeMenuRequested,
                 M_referee_menu, &RefereeMenu::exec );
        // the wheel over it steps the frames, as over the 2D view
        connect( view, &FieldView3D::wheelTurned,
                 this, [this]( int delta ) { stepByWheel( delta ); } );
        M_field_view_3d = container;
        M_view_3d = view;
        if ( M_export_dialog )
        {
            M_export_dialog->setView3DSources( M_view_3d, offscreenView3D() );
        }
    }

    QWidget * shown = ( on ? M_field_view_3d : M_field_canvas );
    // the focus off the 2D view first: from a page with the focus, the
    // stack gives it to the page shown, and the 3D view's container would
    // ask its window (which takes no focus) to be activated
    if ( on ) M_view_stack->setFocus();
    M_view_stack->setCurrentWidget( shown );
    focusView();
    updateViewMargins();
    M_camera_3d_combo->setVisible( on );
    M_viewpoint_button->setVisible( on );
    // the buttons are wider with the 3D view's: one row or two again, once laid out
    QTimer::singleShot( 0, this, [this]() { updateToolBarRows(); } );
    Options::instance().setView3D( on );
    updateSaveImageAction();
#else
    Q_UNUSED( on );
#endif
}

/*-------------------------------------------------------------------*/
/*!
  The frames are exported offline (S1): while connected to a server, the
  action and the dialog's export are disabled; the frames kept after
  disconnecting can be exported.
 */
void
MainWindow::updateExportAction()
{
    const bool connected = ( M_monitor_client != nullptr );
    const bool enabled = ( ! connected
                           && ! M_disp_holder.dispCont().empty() );
    M_export_act->setEnabled( enabled );
    M_mark_start_act->setEnabled( enabled );
    M_mark_end_act->setEnabled( enabled );
    M_clear_marks_act->setEnabled( enabled );
    if ( M_export_dialog )
    {
        M_export_dialog->setExportAllowed( ! connected );
    }
    updateRangeMarks();
}

/*-------------------------------------------------------------------*/
/*!
  The bands of the ranges to export (the current one darker) and the
  ticks of the goals, on the slider. None while connected: the frames
  change, and nothing is exported (S1).
 */
void
MainWindow::updateRangeMarks()
{
    if ( ! M_log_player_slider )
    {
        return;
    }
    std::vector< LogPlayerSlider::Band > bands;
    std::vector< std::size_t > goals;
    const DispCont & frames = M_disp_holder.dispCont();
    if ( M_monitor_client == nullptr
         && ! frames.empty() )
    {
        // the whole log is not a band: only the ranges marked
        for ( int i = 0; i < M_export_ranges->size(); ++i )
        {
            const ExportRangeSpec & spec = M_export_ranges->ranges()[i];
            if ( spec.start.trimmed().isEmpty() && spec.end.trimmed().isEmpty() ) continue;
            const ExportRange r = ExportRangeList::resolve( spec, frames, nullptr );
            if ( r.isValid() )
            {
                bands.push_back( LogPlayerSlider::Band{ r.first, r.last, i == M_export_ranges->current() } );
            }
        }
        for ( const ExportGoal & goal : ExportRange::goals( frames, M_disp_holder.scoreChangedIndex() ) )
        {
            goals.push_back( goal.index );
        }
    }
    M_log_player_slider->setBands( bands );
    M_log_player_slider->setGoals( goals );
}

/*-------------------------------------------------------------------*/
void
MainWindow::showExportDialog()
{
    if ( ! M_export_dialog )
    {
        M_export_dialog = new ExportDialog( M_disp_holder, *M_field_canvas, *M_export_ranges, this );
        // the frame shown stays while exporting
        connect( M_export_dialog, &ExportDialog::stopRequested,
                 M_log_player, &LogPlayer::stop );
        connect( M_export_dialog, &ExportDialog::exportFinished,
                 this, [this]( bool ok, const QString & message ) {
                     this->statusBar()->showMessage( ok ? tr( "Exported %1" ).arg( message ) : message, 10000 );
                 } );
        // the summary follows the log (its frames and the step)
        connect( this, &MainWindow::viewUpdated,
                 M_export_dialog, &ExportDialog::updateSummary );
    }
    M_export_dialog->setExportAllowed( M_monitor_client == nullptr );
    // the 3D images: the view's size and camera, drawn offscreen; the view
    // that draws them is the one shown (D17)
    M_export_dialog->setView3DSources( M_view_3d, offscreenView3D() );
    M_export_dialog->chooseView3D( shownView3D() != nullptr );
    M_export_dialog->show();
    M_export_dialog->raise();
    M_export_dialog->activateWindow();
}

/*-------------------------------------------------------------------*/
/*!
  File > Save Image of This Frame saves the view shown: the 2D view, or the
  3D view drawn offscreen (D5 until stage 6; docs/plan/2026-11-22-03_frame-export.md 4.15).
 */
void
MainWindow::updateSaveImageAction()
{
    M_save_image_act->setEnabled( true );
    M_save_image_act->setStatusTip( tr( "Save the frame shown to an image file (PNG or JPEG), as large as the view." ) );
    M_save_image_act->setToolTip( M_save_image_act->statusTip() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::changeStyle( bool checked )
{
    if ( ! checked )
    {
        return;
    }

    QAction * action = qobject_cast< QAction * >( sender() );
    if ( ! action )
    {
        return;
    }

    // UIStyle emphasizes the checked tool buttons on the style chosen
    QApplication::setStyle( new UIStyle( action->data().toString() ) );
    // saved when the window closes (writeSettings())
    M_window_style = action->data().toString();

    // setStyle() may set the style's palette
    applyUIColorScheme();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::changeUIColorScheme( QAction * action )
{
    UIColorScheme scheme = UIColorScheme::System;
    if ( ! action
         || ! uiColorSchemeFromName( action->data().toString(), &scheme ) )
    {
        return;
    }

    Options::instance().setUIColorScheme( scheme );
    applyUIColorScheme();

    // saved now: the one given by the command line is not
    Options::instance().writeUIColorScheme();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::applyUIColorScheme()
{
    const UIColorScheme scheme = Options::instance().uiColorScheme();

    // the widgets get QEvent::PaletteChange (the wrong fields are marked
    // again: changeEvent()); the icons choose the images of the scheme
    // whenever they are painted (UIIcon)
    QApplication::setPalette( UIPalette::of( scheme, M_system_palette ) );

    for ( QAction * act : M_ui_color_scheme_act_group->actions() )
    {
        if ( act->data().toString() == uiColorSchemeName( scheme ) )
        {
            act->setChecked( true );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!
  the 3D view if it is shown
 */
FieldView3D *
MainWindow::shownView3D() const
{
#ifdef HAVE_3D_VIEW
    if ( M_field_view_3d
         && M_view_stack->currentWidget() == M_field_view_3d )
    {
        return M_view_3d;
    }
#endif
    return nullptr;
}

/*-------------------------------------------------------------------*/
QMargins
MainWindow::viewMargins( const bool view_3d,
                         const bool full_screen,
                         const QRect & views,
                         const QRect & window )
{
    return ( view_3d && full_screen && views.contains( window )
             ? QMargins( 0, 0, 0, 1 )
             : QMargins() );
}

/*-------------------------------------------------------------------*/
void
MainWindow::updateViewMargins()
{
    if ( ! M_view_stack ) return;
    const QMargins margins = viewMargins( shownView3D() != nullptr,
                                          this->isFullScreen(),
                                          M_view_stack->geometry(),
                                          this->rect() );
    if ( M_view_stack->contentsMargins() != margins )
    {
        M_view_stack->setContentsMargins( margins );
    }
}

/*-------------------------------------------------------------------*/
/*!
  the keyboard focus to the view shown: the 2D view, or the stack of the
  views over the 3D view (whose window takes no focus: the keys go to the
  actions of this window)
 */
void
MainWindow::focusView()
{
    if ( ! M_view_stack ) return;
    if ( M_view_stack->currentWidget() == M_field_canvas )
    {
        M_field_canvas->setFocus();
    }
    else
    {
        M_view_stack->setFocus();
    }
}

/*-------------------------------------------------------------------*/
/*!
  Z: the 2D field, or the 3D camera nearer by as much
 */
void
MainWindow::zoomIn()
{
#ifdef HAVE_3D_VIEW
    if ( FieldView3D * view = shownView3D() )
    {
        view->zoomCamera( 1.0 / Options::ZOOM_RATIO );
        M_config_dialog->update3D(); // the close-up cameras' distance
        return;
    }
#endif
    M_config_dialog->zoomIn();
}

/*-------------------------------------------------------------------*/
/*!
  X, Ctrl+Z: the 2D field, or the 3D camera farther by as much
 */
void
MainWindow::zoomOut()
{
#ifdef HAVE_3D_VIEW
    if ( FieldView3D * view = shownView3D() )
    {
        view->zoomCamera( Options::ZOOM_RATIO );
        M_config_dialog->update3D(); // the close-up cameras' distance
        return;
    }
#endif
    M_config_dialog->zoomOut();
}

/*-------------------------------------------------------------------*/
/*!
  I: the 2D field fit to the screen, or the 3D camera back to its own distance
 */
void
MainWindow::fitToScreen()
{
#ifdef HAVE_3D_VIEW
    // in 3D, the whole pitch from the side
    if ( shownView3D() )
    {
        viewFrom( Viewpoint::Side );
        return;
    }
#endif
    M_config_dialog->fitToScreen();
}

/*-------------------------------------------------------------------*/
/*!
  View > 3D Camera, the tool bar, I and Ctrl+I: the free camera at a
  viewpoint of the whole pitch, from where the mouse moves it on
 */
void
MainWindow::viewFrom( const Viewpoint viewpoint )
{
#ifdef HAVE_3D_VIEW
    if ( FieldView3D * view = shownView3D() )
    {
        view->viewFrom( viewpoint );
        M_viewpoint = viewpoint;
        M_viewpoint_shown = true;
        setCamera3D( CameraMode::Free );
        this->statusBar()->showMessage( tr( "Viewpoint: " ) + tr( viewpointInfo( viewpoint ).label ), 2000 );
        return;
    }
#endif
    Q_UNUSED( viewpoint );
    this->statusBar()->showMessage( tr( "The viewpoints are for the 3D view (" )
                                    + M_toggle_view_3d_act->shortcut().toString() + tr( ")." ),
                                    3000 );
}

/*-------------------------------------------------------------------*/
/*!
  Ctrl+I: the viewpoint after the last one chosen (the first at first)
 */
void
MainWindow::nextViewpoint3D()
{
    viewFrom( M_viewpoint_shown ? nextViewpoint( M_viewpoint ) : viewpoints()[0].viewpoint );
}

/*-------------------------------------------------------------------*/
/*!
  View > 3D Camera
 */
void
MainWindow::selectCamera3D( QAction * action )
{
    setCamera3D( static_cast< CameraMode >( action->data().toInt() ) );
}

/*-------------------------------------------------------------------*/
/*!
  E: in 2D too, for the next time the 3D view is shown
 */
void
MainWindow::nextCamera3D()
{
    setCamera3D( nextCameraMode( Options::instance().camera3D() ) );
    for ( const CameraModeInfo & m : cameraModes() )
    {
        if ( m.mode == Options::instance().camera3D() )
        {
            this->statusBar()->showMessage( tr( "3D camera: " ) + tr( m.label ), 3000 );
        }
    }
}

/*-------------------------------------------------------------------*/
void
MainWindow::setCamera3D( const CameraMode mode )
{
    Options::instance().setCamera3D( mode );
    for ( QAction * act : M_camera_3d_act_group->actions() )
    {
        if ( act->data().toInt() == static_cast< int >( mode ) )
        {
            act->setChecked( true );
        }
    }
    if ( M_camera_3d_combo )
    {
        M_camera_3d_combo->setCurrentIndex( M_camera_3d_combo->findData( static_cast< int >( mode ) ) );
    }
#ifdef HAVE_3D_VIEW
    if ( M_view_3d )
    {
        M_view_3d->setCameraMode( mode );
    }
#endif
}

/*-------------------------------------------------------------------*/
void
MainWindow::enableCamera3D( const bool on )
{
    M_camera_3d_act_group->setEnabled( on );
    M_next_camera_3d_act->setEnabled( on );
    if ( M_camera_3d_combo )
    {
        M_camera_3d_combo->setEnabled( on );
    }
    if ( M_viewpoint_act_group )
    {
        M_viewpoint_act_group->setEnabled( on );
        M_next_viewpoint_act->setEnabled( on );
    }
    if ( M_viewpoint_button )
    {
        M_viewpoint_button->setEnabled( on );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleFullScreen()
{
    if ( this->isFullScreen() )
    {
        this->showNormal();
    }
    else
    {
        this->showFullScreen();
    }
}

/*-------------------------------------------------------------------*/
/*!

*/
void
MainWindow::showPlayerTypeDialog()
{
    if ( M_player_type_dialog )
    {
        M_player_type_dialog->setVisible( ! M_player_type_dialog->isVisible() );
    }
    else
    {
        M_player_type_dialog = new PlayerTypeDialog( M_disp_holder, this );
        M_player_type_dialog->show();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showConfigDialog()
{
    M_config_dialog->setVisible( ! M_config_dialog->isVisible() );

    if ( M_config_dialog->isVisible() )
    {
        M_config_dialog->setFixedSize( M_config_dialog->size() );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::setFocusPoint( const QPoint & point )
{
    Options::instance().setFocusPoint( point.x(), point.y() );

    emit viewUpdated();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::dropBall( const double x,
                      const double y )
{
    std::cerr << "drop ball to ("
              << x << ", " << y << ")"
              << std::endl;

    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        this->statusBar()->showMessage( tr( "Drop ball at (%1, %2)" ).arg( x ).arg( y ),
                                        1000 );
        M_monitor_client->sendDropBall( x, y );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::freeKickLeft( const double x,
                          const double y )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        std::cerr << "free kick left at ("
                  << x << ", " << y << ")"
                  << std::endl;
        this->statusBar()->showMessage( tr( "Free kick left at (%1, %2)" ).arg( x ).arg( y ),
                                        1000 );
        M_monitor_client->sendFreeKickLeft( x, y );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::freeKickRight( const double x,
                           const double y )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        std::cerr << "free kick right at ("
                  << x << ", " << y << ")"
                  << std::endl;
        this->statusBar()->showMessage( tr( "Free kick right at (%1, %2)" ).arg( x ).arg( y ),
                                        1000 );
        M_monitor_client->sendFreeKickRight( x, y );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::yellowCard( const char side,
                        const int unum )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        std::cerr << "yellow_card : "
                  << side << ' ' << unum
                  << std::endl;
        this->statusBar()->showMessage( tr( "Yellow card (%1 %2)" ).arg( side ).arg( unum ),
                                        5000 );

        rcss::rcg::Side s = ( side == 'l'
                              ? rcss::rcg::LEFT
                              : side == 'r'
                              ? rcss::rcg::RIGHT
                              : rcss::rcg::NEUTRAL );
        M_monitor_client->sendYellowCard( s, unum );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::redCard( const char side,
                     const int unum )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        std::cerr << "red_card : "
                  << side << ' ' << unum
                  << std::endl;
        this->statusBar()->showMessage( tr( "Red card (%1 %2)" ).arg( side ).arg( unum ),
                                        5000 );

        rcss::rcg::Side s = ( side == 'l'
                              ? rcss::rcg::LEFT
                              : side == 'r'
                              ? rcss::rcg::RIGHT
                              : rcss::rcg::NEUTRAL );
        M_monitor_client->sendRedCard( s, unum );
    }
}

/*-------------------------------------------------------------------*/
/*!
  The dialog lists the players, with the player of initial chosen first if
  it has one (the menu of the field in 3D), or none.
 */
bool
MainWindow::choosePlayer( const QString & title,
                          const RefereeTarget & initial,
                          char * side,
                          int * unum )
{
    QStringList players;
    players << tr( "" );
    for ( int i = 1; i <= 11; ++i )
    {
        players << tr( "Left %1" ).arg( i );
    }
    for ( int i = 1; i <= 11; ++i )
    {
        players << tr( "Right %1" ).arg( i );
    }

    int current = 0;
    if ( initial.hasPlayer()
         && 1 <= initial.unum_ && initial.unum_ <= 11 )
    {
        current = initial.unum_ + ( initial.side_ == rcss::rcg::LEFT ? 0 : 11 );
    }

    bool ok = false;
    QString str = QInputDialog::getItem( this,
                                         title,
                                         tr( "Select Player" ),
                                         players,
                                         current,
                                         false, // editable
                                         &ok );
    if ( ! ok )
    {
        return false;
    }

    char side_str[8];
    if ( std::sscanf( str.toLatin1().data(), " %7s %d ", side_str, unum ) != 2 )
    {
        return false;
    }

    *side = ( side_str[0] == 'L'
              ?  'l'
              : side_str[0] == 'R'
              ? 'r'
              : '?' );
    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::yellowCard()
{
    yellowCard( RefereeTarget() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::redCard()
{
    redCard( RefereeTarget() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::yellowCard( const RefereeTarget & target )
{
    char side = '?';
    int unum = 0;
    if ( choosePlayer( tr( "Yellow Card" ), target, &side, &unum ) )
    {
        yellowCard( side, unum );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::redCard( const RefereeTarget & target )
{
    char side = '?';
    int unum = 0;
    if ( choosePlayer( tr( "Red Card" ), target, &side, &unum ) )
    {
        redCard( side, unum );
    }
}

/*-------------------------------------------------------------------*/
/*!
  Change Playmode of the Referee menu: from the ball
 */
void
MainWindow::changePlayMode( int mode )
{
    DispConstPtr disp = M_disp_holder.currentDisp();
    if ( ! disp )
    {
        return;
    }

    changePlayMode( mode, disp->show_.ball_.x_, disp->show_.ball_.y_ );
}

/*-------------------------------------------------------------------*/
/*!
  Change Playmode at a point on the field (m)
 */
void
MainWindow::changePlayMode( int mode,
                            const double point_x,
                            const double point_y )
{
    if ( ! M_monitor_client
         || ! M_monitor_client->isConnected() )
    {
        return;
    }

    const rcss::rcg::ServerParamT & SP = M_disp_holder.serverParam();

    if ( ! SP.coach_mode_
         && ! SP.coach_with_referee_mode_ )
    {
        QMessageBox::warning( this,
                              tr( "PlayMode Change" ),
                              tr( "Server is running without coach mode." ) );
        return;
    }

    rcss::rcg::PlayMode pmode = static_cast< rcss::rcg::PlayMode >( mode );

    double x = point_x;
    double y = point_y;

    // Every mode that Change Playmode offers sends both the ball move and
    // the mode change. back_pass_l / _r used to compute the position and
    // then send nothing.
    if ( ! playModeBallPosition( pmode, &x, &y ) )
    {
        QMessageBox::warning( this,
                              tr( "PlayMode Change" ),
                              tr( "Unsupported playmode " ) );
        return;
    }

    M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
    M_monitor_client->sendChangeMode( pmode );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::receiveMonitorPacket()
{
    // the frame to show if live, and the time of its coming for the
    // delayed live view (§5.10)
    M_log_player->receivedFrame();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::resizeCanvas( const QSize & size )
{
    if ( centralWidget() )
    {
        if ( this->isMaximized()
             || this->isFullScreen() )
        {
            this->showNormal();
        }

        QRect rect = this->geometry();

        int width_diff = rect.width() - this->centralWidget()->width();
        int height_diff = rect.height() - this->centralWidget()->height();

        if ( width_diff + size.width() < this->minimumWidth() )
        {
            std::cerr << "Too small canvas width "
                      << size.width() << " "
                      << " minimum=" << this->minimumWidth()
                      << std::endl;
            QMessageBox::warning( this,
                                  tr( "Canvas Resize" ),
                                  tr( "Too small canvas width: %1. minimum=%2" )
                                  .arg( size.width() )
                                  .arg( this->minimumWidth() ) );
            return;
        }

        if ( height_diff + size.height() < this->minimumHeight() )
        {
            std::cerr << "Too small canvas height "
                      << size.height() << " "
                      << " minimum=" << this->minimumHeight()
                      << std::endl;
            QMessageBox::warning( this,
                                  tr( "Canvas Resize" ),
                                  tr( "Too small canvas height: %1. minimum=%2" )
                                  .arg( size.height() )
                                  .arg( this->minimumHeight() ) );
            return;
        }

        rect.setWidth( size.width() + width_diff );
        rect.setHeight( size.height() + height_diff );

        this->setGeometry( rect );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::updatePositionLabel( const QPoint & point )
{
    if ( this->statusBar()->isVisible() )
    {
        double x = Options::instance().fieldX( point.x() );
        double y = Options::instance().fieldY( point.y() );

        char buf[32];
        snprintf( buf, 32,
                  "(%.2f, %.2f)",
                  x, y );

        M_position_label->setText( QString::fromLatin1( buf ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::setLiveMode()
{
    M_log_player->setLiveMode();

    M_log_player_play_or_stop_act->setChecked( false );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::togglePlayOrStopIcon( bool checked )
{
    M_log_player_play_or_stop_act->setIcon( UIIcon::fromName( checked ? "stop" : "play" ) );
}
