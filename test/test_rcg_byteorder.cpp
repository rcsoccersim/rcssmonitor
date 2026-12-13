// -*-c++-*-

/*!
  \file test_rcg_byteorder.cpp
  \brief unit test of the byte order of the binary formats of rcg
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

#include "rcss/rcg/types.h"
#include "rcss/rcg/util.h"
#include "rcss/rcg/detail/byteorder.h"

#include <cmath>
#include <cstring>

using namespace rcss::rcg;

namespace {

/*!
  \brief a 16-bit field whose bytes in memory are the value in big endian.

  The bytes are written one by one, without the conversion under test
  (docs/plan/2026-12-12-00_windows-wsl2.md S9).
*/
Int16
be16( const long value )
{
    const unsigned char bytes[2] = {
        static_cast< unsigned char >( ( value >> 8 ) & 0xFF ),
        static_cast< unsigned char >( value & 0xFF ),
    };
    Int16 field;
    std::memcpy( &field, bytes, sizeof( field ) );
    return field;
}

/*!
  \brief a 32-bit field whose bytes in memory are the value in big endian.
*/
Int32
be32( const long long value )
{
    const unsigned char bytes[4] = {
        static_cast< unsigned char >( ( value >> 24 ) & 0xFF ),
        static_cast< unsigned char >( ( value >> 16 ) & 0xFF ),
        static_cast< unsigned char >( ( value >> 8 ) & 0xFF ),
        static_cast< unsigned char >( value & 0xFF ),
    };
    Int32 field;
    std::memcpy( &field, bytes, sizeof( field ) );
    return field;
}

/*!
  \brief the bytes of a field in memory, from the first, in hexadecimal
  (e.g. "FFFE").
*/
template < typename T >
QByteArray
bytes_of( const T & field )
{
    return QByteArray( reinterpret_cast< const char * >( &field ),
                       sizeof( field ) ).toHex().toUpper();
}

/*!
  \brief whether two angles in degrees are the same within 0.01 degrees
  (the angles in radians of 32 bits are scaled by 65536).
*/
bool
near_angle( const float a,
            const float b )
{
    return std::fabs( a - b ) < 0.01f;
}

}

/*!
  \brief unit test of the byte order of the binary formats of rcg: the
  values that the functions of rcss/rcg/util.h and convert() read from the
  bytes in big endian, and the bytes that they write.
*/
class TestRcgByteOrder
    : public QObject {
    Q_OBJECT

private slots:

    void functions();
    void scalars16();
    void scalars32();
    void posToPlayer();
    void negativeAngle();
    void playerToPlayer();
    void playerToBytes();
    void showTime();
    void team();
    void playerParams();
};

/*-------------------------------------------------------------------*/
/*!
  The functions of rcss/rcg/detail/byteorder.h: the swaps, the bytes in
  memory of the converted values, a signed field passed as it is (not
  extended by the sign), and the round trips of every 16-bit value.
*/
void
TestRcgByteOrder::functions()
{
    QCOMPARE( byteswap16( 0x1234 ), std::uint16_t( 0x3412 ) );
    QCOMPARE( byteswap32( 0x12345678u ), std::uint32_t( 0x78563412u ) );

    QCOMPARE( bytes_of( host_to_net16( 0x1234 ) ), QByteArray( "1234" ) );
    QCOMPARE( bytes_of( host_to_net32( 0x12345678u ) ), QByteArray( "12345678" ) );

    QCOMPARE( net_to_host16( be16( -2 ) ), std::uint16_t( 0xFFFE ) );
    QCOMPARE( net_to_host16( be16( 0x8001 ) ), std::uint16_t( 0x8001 ) );
    QCOMPARE( net_to_host32( be32( -2 ) ), std::uint32_t( 0xFFFFFFFEu ) );

    int wrong = 0;
    for ( long v = 0; v <= 0xFFFF; ++v )
    {
        const std::uint16_t u = static_cast< std::uint16_t >( v );
        if ( net_to_host16( host_to_net16( u ) ) != u ) ++wrong;
    }
    QCOMPARE( wrong, 0 );
}

/*-------------------------------------------------------------------*/
/*!
  The values of 16 bits: integers, flags, and positions scaled by
  SHOWINFO_SCALE (16).
*/
void
TestRcgByteOrder::scalars16()
{
    QCOMPARE( nstohi( be16( 0x1234 ) ), 0x1234 );
    QCOMPARE( nstohi( be16( -2 ) ), -2 );
    QCOMPARE( nstohi( be16( -32768 ) ), -32768 );
    QCOMPARE( bytes_of( hitons( 0x1234 ) ), QByteArray( "1234" ) );
    QCOMPARE( bytes_of( hitons( -2 ) ), QByteArray( "FFFE" ) );

    QVERIFY( nstohb( be16( 1 ) ) );
    QVERIFY( ! nstohb( be16( 0 ) ) );
    QCOMPARE( bytes_of( hbtons( true ) ), QByteArray( "0001" ) );
    QCOMPARE( bytes_of( hbtons( false ) ), QByteArray( "0000" ) );

    // -52.5 * 16 = -840 = 0xFCB8, 34 * 16 = 544 = 0x0220
    QCOMPARE( nstohd( be16( -840 ) ), -52.5 );
    QCOMPARE( nstohf( be16( 544 ) ), 34.0f );
    QCOMPARE( bytes_of( hdtons( -52.5 ) ), QByteArray( "FCB8" ) );
    QCOMPARE( bytes_of( hftons( 34.0f ) ), QByteArray( "0220" ) );
}

/*-------------------------------------------------------------------*/
/*!
  The values of 32 bits scaled by SHOWINFO_SCALE2 (65536), and the
  conversions between the two scales.
*/
void
TestRcgByteOrder::scalars32()
{
    // -52.5 * 65536 = -3440640 = 0xFFCB8000, 34 * 65536 = 0x00220000
    QCOMPARE( nltohd( be32( -3440640 ) ), -52.5 );
    QCOMPARE( nltohf( be32( 0x00220000 ) ), 34.0f );
    QCOMPARE( bytes_of( hdtonl( -52.5 ) ), QByteArray( "FFCB8000" ) );
    QCOMPARE( bytes_of( hftonl( 34.0f ) ), QByteArray( "00220000" ) );

    QCOMPARE( bytes_of( nstonl( be16( -840 ) ) ), QByteArray( "FFCB8000" ) );
    QCOMPARE( bytes_of( nltons( be32( -3440640 ) ) ), QByteArray( "FCB8" ) );
}

/*-------------------------------------------------------------------*/
/*!
  pos_t (the game logs v1 and v2, the monitor protocol v1) to PlayerT and
  BallT: the state 0x8001 (FREE_KICK_FAULT and STAND) is not extended by
  the sign, and the negative position is read.
*/
void
TestRcgByteOrder::posToPlayer()
{
    pos_t pos;
    std::memset( &pos, 0, sizeof( pos ) );
    pos.enable = be16( 0x8001 );
    pos.side = be16( RIGHT );
    pos.unum = be16( 11 );
    pos.angle = be16( 135 );
    pos.x = be16( -840 );
    pos.y = be16( 544 );

    PlayerT player;
    convert( pos, player );
    QCOMPARE( player.state_, Int32( 0x8001 ) );
    QCOMPARE( player.side_, 'r' );
    QCOMPARE( player.unum_, Int16( 11 ) );
    QCOMPARE( player.body_, 135.0f );
    QCOMPARE( player.x_, -52.5f );
    QCOMPARE( player.y_, 34.0f );

    BallT ball;
    convert( pos, ball );
    QCOMPARE( ball.x_, -52.5f );
    QCOMPARE( ball.y_, 34.0f );
}

/*-------------------------------------------------------------------*/
/*!
  A negative angle of pos_t, in degrees, is read as it is. It was read as
  65536 plus the angle, 16 degrees off modulo 360
  (docs/plan/2026-12-12-00_windows-wsl2.md S7).
*/
void
TestRcgByteOrder::negativeAngle()
{
    pos_t pos;
    std::memset( &pos, 0, sizeof( pos ) );
    pos.enable = be16( 1 );
    pos.side = be16( LEFT );
    pos.unum = be16( 7 );
    pos.angle = be16( -90 );

    PlayerT player;
    convert( pos, player );
    QCOMPARE( player.body_, -90.0f );
}

/*-------------------------------------------------------------------*/
/*!
  player_t (the game logs v2 and v3, the monitor protocol v2) to PlayerT:
  the state 0x8001, negative values of 32 bits, and the counts above
  32767, which are unsigned.
*/
void
TestRcgByteOrder::playerToPlayer()
{
    player_t p;
    std::memset( &p, 0, sizeof( p ) );
    p.mode = be16( 0x8001 );
    p.type = be16( 17 );
    p.x = be32( -3440640 ); // -52.5
    p.y = be32( 0x00220000 ); // 34
    p.deltax = be32( -32768 ); // -0.5
    p.deltay = be32( 16384 ); // 0.25
    p.body_angle = be32( -102944 ); // -pi/2 * 65536
    p.head_angle = be32( 51472 ); // pi/4 * 65536
    p.view_width = be32( 102944 ); // pi/2 * 65536
    p.view_quality = be16( 1 );
    p.stamina = be32( 8000LL * 65536 );
    p.effort = be32( 65536 ); // 1
    p.recovery = be32( 32768 ); // 0.5
    p.kick_count = be16( 40000 );
    p.dash_count = be16( 65534 );
    p.turn_count = be16( 3 );
    p.say_count = be16( 4 );
    p.turn_neck_count = be16( 5 );
    p.catch_count = be16( 6 );
    p.move_count = be16( 7 );
    p.change_view_count = be16( 8 );

    PlayerT player;
    convert( RIGHT, 11, p, player );
    QCOMPARE( player.side_, 'r' );
    QCOMPARE( player.unum_, Int16( 11 ) );
    QCOMPARE( player.state_, Int32( 0x8001 ) );
    QCOMPARE( player.type_, Int16( 17 ) );
    QCOMPARE( player.x_, -52.5f );
    QCOMPARE( player.y_, 34.0f );
    QCOMPARE( player.vx_, -0.5f );
    QCOMPARE( player.vy_, 0.25f );
    QVERIFY( near_angle( player.body_, -90.0f ) );
    QVERIFY( near_angle( player.neck_, 45.0f ) );
    QVERIFY( near_angle( player.view_width_, 90.0f ) );
    QCOMPARE( player.view_quality_, 'h' );
    QCOMPARE( player.stamina_, 8000.0f );
    QCOMPARE( player.effort_, 1.0f );
    QCOMPARE( player.recovery_, 0.5f );
    QCOMPARE( player.kick_count_, UInt16( 40000 ) );
    QCOMPARE( player.dash_count_, UInt16( 65534 ) );
    QCOMPARE( player.turn_count_, UInt16( 3 ) );
    QCOMPARE( player.say_count_, UInt16( 4 ) );
    QCOMPARE( player.turn_neck_count_, UInt16( 5 ) );
    QCOMPARE( player.catch_count_, UInt16( 6 ) );
    QCOMPARE( player.move_count_, UInt16( 7 ) );
    QCOMPARE( player.change_view_count_, UInt16( 8 ) );
}

/*-------------------------------------------------------------------*/
/*!
  PlayerT to player_t and pos_t: the bytes written, and the round trip
  back to PlayerT. The negative angle is written right to pos_t.
*/
void
TestRcgByteOrder::playerToBytes()
{
    PlayerT from;
    from.side_ = 'r';
    from.unum_ = 11;
    from.type_ = 17;
    from.state_ = 0x8001;
    from.x_ = -52.5f;
    from.y_ = 34.0f;
    from.vx_ = -0.5f;
    from.vy_ = 0.25f;
    from.body_ = 135.0f;
    from.stamina_ = 8000.0f;
    from.effort_ = 1.0f;
    from.recovery_ = 0.5f;
    from.kick_count_ = 40000;
    from.dash_count_ = 65534;
    from.turn_count_ = 3;
    from.say_count_ = 4;
    from.turn_neck_count_ = 5;
    from.catch_count_ = 6;
    from.move_count_ = 7;
    from.change_view_count_ = 8;

    player_t p;
    convert( from, p );
    QCOMPARE( bytes_of( p.mode ), QByteArray( "8001" ) );
    QCOMPARE( bytes_of( p.type ), QByteArray( "0011" ) );
    QCOMPARE( bytes_of( p.x ), QByteArray( "FFCB8000" ) );
    QCOMPARE( bytes_of( p.y ), QByteArray( "00220000" ) );
    QCOMPARE( bytes_of( p.deltax ), QByteArray( "FFFF8000" ) );
    QCOMPARE( bytes_of( p.deltay ), QByteArray( "00004000" ) );
    QCOMPARE( bytes_of( p.stamina ), QByteArray( "1F400000" ) );
    QCOMPARE( bytes_of( p.kick_count ), QByteArray( "9C40" ) );
    QCOMPARE( bytes_of( p.dash_count ), QByteArray( "FFFE" ) );
    QCOMPARE( bytes_of( p.change_view_count ), QByteArray( "0008" ) );

    PlayerT back;
    convert( RIGHT, 11, p, back );
    QCOMPARE( back.state_, from.state_ );
    QCOMPARE( back.type_, from.type_ );
    QCOMPARE( back.x_, from.x_ );
    QCOMPARE( back.y_, from.y_ );
    QCOMPARE( back.vx_, from.vx_ );
    QCOMPARE( back.vy_, from.vy_ );
    QVERIFY( near_angle( back.body_, from.body_ ) );
    QCOMPARE( back.kick_count_, from.kick_count_ );
    QCOMPARE( back.dash_count_, from.dash_count_ );

    // to pos_t: the angle in degrees
    pos_t pos;
    convert( RIGHT, 11, p, pos );
    QCOMPARE( bytes_of( pos.side ), QByteArray( "FFFF" ) );
    QCOMPARE( bytes_of( pos.unum ), QByteArray( "000B" ) );
    QCOMPARE( bytes_of( pos.angle ), QByteArray( "0087" ) ); // 135
    QCOMPARE( bytes_of( pos.x ), QByteArray( "FCB8" ) );
    QCOMPARE( bytes_of( pos.y ), QByteArray( "0220" ) );

    from.body_ = -90.0f;
    convert( from, p );
    convert( RIGHT, 11, p, pos );
    QCOMPARE( bytes_of( pos.angle ), QByteArray( "FFA6" ) ); // -90
}

/*-------------------------------------------------------------------*/
/*!
  The time of the shows above 32767, which is unsigned, read from the
  three structures and written to short_showinfo_t2.
*/
void
TestRcgByteOrder::showTime()
{
    showinfo_t show1;
    std::memset( &show1, 0, sizeof( show1 ) );
    show1.time = be16( 40000 );
    ShowInfoT s1;
    convert( show1, s1 );
    QCOMPARE( s1.time_, UInt32( 40000 ) );

    showinfo_t2 show2;
    std::memset( &show2, 0, sizeof( show2 ) );
    show2.time = be16( 40000 );
    ShowInfoT s2;
    convert( show2, s2 );
    QCOMPARE( s2.time_, UInt32( 40000 ) );

    short_showinfo_t2 show3;
    std::memset( &show3, 0, sizeof( show3 ) );
    show3.time = be16( 40000 );
    ShowInfoT s3;
    convert( show3, s3 );
    QCOMPARE( s3.time_, UInt32( 40000 ) );

    short_showinfo_t2 out;
    convert( s3, out );
    QCOMPARE( bytes_of( out.time ), QByteArray( "9C40" ) );
}

/*-------------------------------------------------------------------*/
/*!
  The score of team_t, read by TeamT and convert(), and written.
*/
void
TestRcgByteOrder::team()
{
    team_t t;
    std::memset( &t, 0, sizeof( t ) );
    std::strcpy( t.name, "HELIOS" );
    t.score = be16( 3 );

    const TeamT team1( t );
    QCOMPARE( team1.name_, std::string( "HELIOS" ) );
    QCOMPARE( team1.score_, UInt16( 3 ) );

    TeamT team2;
    convert( t, team2 );
    QCOMPARE( team2.score_, UInt16( 3 ) );

    team_t out;
    convert( team2, out );
    QCOMPARE( bytes_of( out.score ), QByteArray( "0003" ) );

    convert( std::string( "CYRUS" ), 12, out );
    QCOMPARE( bytes_of( out.score ), QByteArray( "000C" ) );
}

/*-------------------------------------------------------------------*/
/*!
  The negative random seed of player_params_t, read by PlayerParamT and
  written by to_string().
*/
void
TestRcgByteOrder::playerParams()
{
    player_params_t params;
    std::memset( &params, 0, sizeof( params ) );
    params.player_types = be16( 18 );
    params.random_seed = be32( -12345 );

    const PlayerParamT p( params );
    QCOMPARE( p.player_types_, 18 );
    QCOMPARE( p.random_seed_, -12345 );

    const std::string str = to_string( params );
    QVERIFY2( str.find( "(random_seed -12345)" ) != std::string::npos, str.c_str() );
}

QTEST_APPLESS_MAIN( TestRcgByteOrder )

#include "test_rcg_byteorder.moc"
