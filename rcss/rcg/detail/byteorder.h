// -*-c++-*-

/*!
  \file byteorder.h
  \brief the conversion of integers between the byte order of the host and
  the one of the network
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or
 modify it under the terms of the GNU Lesser General Public
 License as published by the Free Software Foundation; either
 version 3 of the License, or (at your option) any later version.

 This library is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 Lesser General Public License for more details.

 You should have received a copy of the GNU Lesser General Public
 License along with this library; if not, write to the Free Software
 Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifndef RCSS_RCG_DETAIL_BYTEORDER_H
#define RCSS_RCG_DETAIL_BYTEORDER_H

#include <array>
#include <bit>
#include <cstdint>

// The values of the binary formats (the game logs v1 to v3, and the monitor
// protocols v1 and v2) are in the byte order of the network (big endian).
// These functions convert them in place of ntohs, htons, ntohl and htonl,
// which need the headers of the network of each platform. They take and
// return the same types as those, so that every caller keeps its value.
// This header is not installed, so that the installed headers do not need
// C++20 (docs/plan/2026-12-12-00_windows-wsl2.md, D1, D6, S4 to S6).

namespace rcss {
namespace rcg {

// A mixed-endian host is not supported, rather than converted wrongly.
static_assert( std::endian::native == std::endian::big
               || std::endian::native == std::endian::little,
               "the host must be big endian or little endian" );

// std::byteswap of C++23 can replace these two (docs/dev/todo.md, T19).
constexpr
std::uint16_t
byteswap16( const std::uint16_t value )
{
    return static_cast< std::uint16_t >( ( value << 8 ) | ( value >> 8 ) );
}

constexpr
std::uint32_t
byteswap32( const std::uint32_t value )
{
    return ( ( value & 0x000000FFu ) << 24 )
        | ( ( value & 0x0000FF00u ) << 8 )
        | ( ( value & 0x00FF0000u ) >> 8 )
        | ( ( value & 0xFF000000u ) >> 24 );
}

/*!
  \brief convert a 16-bit value from the byte order of the host to the one
  of the network, as htons
  \param value the value in the byte order of the host
  \return the value in the byte order of the network
*/
constexpr
std::uint16_t
host_to_net16( const std::uint16_t value )
{
    if constexpr ( std::endian::native == std::endian::big )
    {
        return value;
    }
    else
    {
        return byteswap16( value );
    }
}

/*!
  \brief convert a 16-bit value from the byte order of the network to the
  one of the host, as ntohs
  \param value the value in the byte order of the network
  \return the value in the byte order of the host
*/
constexpr
std::uint16_t
net_to_host16( const std::uint16_t value )
{
    // the same swap in both directions
    return host_to_net16( value );
}

/*!
  \brief convert a 32-bit value from the byte order of the host to the one
  of the network, as htonl
  \param value the value in the byte order of the host
  \return the value in the byte order of the network
*/
constexpr
std::uint32_t
host_to_net32( const std::uint32_t value )
{
    if constexpr ( std::endian::native == std::endian::big )
    {
        return value;
    }
    else
    {
        return byteswap32( value );
    }
}

/*!
  \brief convert a 32-bit value from the byte order of the network to the
  one of the host, as ntohl
  \param value the value in the byte order of the network
  \return the value in the byte order of the host
*/
constexpr
std::uint32_t
net_to_host32( const std::uint32_t value )
{
    // the same swap in both directions
    return host_to_net32( value );
}

// The bytes of converted values in memory, checked on every build.
static_assert( std::bit_cast< std::array< std::uint8_t, 2 > >( host_to_net16( 0x1234 ) )
               == std::array< std::uint8_t, 2 >{ 0x12, 0x34 } );
static_assert( net_to_host16( std::bit_cast< std::uint16_t >( std::array< std::uint8_t, 2 >{ 0xFF, 0xFE } ) )
               == 0xFFFE );
static_assert( std::bit_cast< std::array< std::uint8_t, 4 > >( host_to_net32( 0x12345678 ) )
               == std::array< std::uint8_t, 4 >{ 0x12, 0x34, 0x56, 0x78 } );
static_assert( net_to_host32( std::bit_cast< std::uint32_t >( std::array< std::uint8_t, 4 >{ 0xFF, 0xFF, 0xFF, 0xFE } ) )
               == 0xFFFFFFFEu );

}
}

#endif
