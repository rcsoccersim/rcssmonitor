#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ(2.61)
AC_INIT([rcssmonitor],[20.0.0-beta.1],[https://github.com/rcsoccersim/rcssmonitor])

#LT_PREREQ(2.2.4)

#AM_INIT_AUTOMAKE([gnu 1.7.2 check-news dist-bzip2 dist-zip])
AM_INIT_AUTOMAKE([gnu 1.7.2 check-news foreign])
AC_CONFIG_SRCDIR([config.h.in])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])

##################################################
# libtool settings
##################################################

LT_INIT([shared disable-static])
LT_LANG([C++])
AC_SUBST(LIBTOOL_DEPS)

##################################################
# Checks for programs.
##################################################

AC_PROG_CC
AC_PROG_CPP
AC_PROG_CXX

##################################################
# Checks for libraries.
##################################################

AC_CHECK_LIB([m], [cos],
             [LIBS="-lm $LIBS"],
             [AC_MSG_ERROR([*** -lm not found! ***])])
#AC_CHECK_LIB([z], [deflate])
AX_CHECK_ZLIB([],
              [AC_MSG_NOTICE(Zlib not found.)])

# libdeflate (optional): decompresses gzip game logs faster than zlib
AC_ARG_WITH([libdeflate],
            [AS_HELP_STRING([--without-libdeflate],
                            [do not use libdeflate to decompress game logs (default: use it if it is found)])],
            [],
            [with_libdeflate=check])
have_libdeflate=no
AS_IF([test "x$with_libdeflate" != xno],
      [AC_CHECK_HEADER([libdeflate.h],
                       [AC_CHECK_LIB([deflate], [libdeflate_gzip_decompress_ex],
                                     [LIBDEFLATE_LIBS="-ldeflate"
                                      have_libdeflate=yes
                                      AC_DEFINE([HAVE_LIBDEFLATE], [1],
                                                [Define to 1 if you have libdeflate.])])])
       AS_IF([test "x$with_libdeflate" = xyes && test "x$have_libdeflate" != xyes],
             [AC_MSG_ERROR([*** libdeflate not found ***])])])
AC_SUBST([LIBDEFLATE_LIBS])


##################################################
# Checks for header files.
##################################################

AC_CHECK_HEADERS([arpa/inet.h],
                 break,
                 [AC_MSG_ERROR([*** arpa/inet.h not found ***])])

##################################################
# Checks for typedefs, structures, and compiler characteristics.
##################################################

AC_HEADER_STDBOOL
AC_C_INLINE
AC_C_CONST
AC_TYPE_INT16_T
AC_TYPE_INT32_T
AC_TYPE_SIZE_T
AC_HEADER_TIME
AC_TYPE_UINT16_T
AC_TYPE_UINT32_T

##################################################
# Checks for library functions.
##################################################

AC_FUNC_ERROR_AT_LINE
AC_CHECK_FUNCS([memset rint strtol pow sqrt])

# ----------------------------------------------------------
# check Qt

AX_HAVE_QT
if test "x$have_qt" != "xyes"; then
  AC_MSG_ERROR([Qt not found.])
fi

# ----------------------------------------------------------
# check C++: C++20, for std::endian
# (docs/plan/2026-12-12-00_windows-wsl2.md, D1 and S2)

AX_CXX_COMPILE_STDCXX([20], [noext], [mandatory])

# ----------------------------------------------------------
# check Qt WebSockets

AC_ARG_ENABLE([websocket],
  [AS_HELP_STRING([--disable-websocket], [disable the WebSocket connection])],
  [], [enable_websocket=yes])
have_qt_websockets=no
if test "x$enable_websocket" = "xyes"; then
  AC_LANG_PUSH([C++])
  save_CPPFLAGS="$CPPFLAGS"
  CPPFLAGS="$CPPFLAGS $QT_CXXFLAGS"
  AC_CHECK_HEADER([QWebSocket], [have_qt_websockets=yes])
  CPPFLAGS="$save_CPPFLAGS"
  AC_LANG_POP([C++])
  if test "x$have_qt_websockets" != "xyes"; then
    AC_MSG_WARN([Qt WebSockets not found. The WebSocket connection is disabled.])
  fi
fi
if test "x$have_qt_websockets" = "xyes"; then
  AC_DEFINE([HAVE_QT_WEBSOCKETS], [1], [Define to 1 if Qt WebSockets is available.])
fi
AM_CONDITIONAL([HAVE_QT_WEBSOCKETS], [test "x$have_qt_websockets" = "xyes"])

# ----------------------------------------------------------
# check Qt Multimedia: the referee's whistle

AC_ARG_ENABLE([sound],
  [AS_HELP_STRING([--disable-sound], [disable the referee's whistle])],
  [], [enable_sound=yes])
have_qt_multimedia=no
if test "x$enable_sound" = "xyes"; then
  AC_LANG_PUSH([C++])
  save_CPPFLAGS="$CPPFLAGS"
  CPPFLAGS="$CPPFLAGS $QT_CXXFLAGS"
  AC_CHECK_HEADER([QAudioFormat], [have_qt_multimedia=yes])
  CPPFLAGS="$save_CPPFLAGS"
  AC_LANG_POP([C++])
  if test "x$have_qt_multimedia" != "xyes"; then
    AC_MSG_WARN([Qt Multimedia not found. The referee's whistle is disabled.])
  fi
fi
if test "x$have_qt_multimedia" = "xyes"; then
  AC_DEFINE([HAVE_QT_MULTIMEDIA], [1], [Define to 1 if Qt Multimedia is available.])
fi
AM_CONDITIONAL([HAVE_QT_MULTIMEDIA], [test "x$have_qt_multimedia" = "xyes"])

# ----------------------------------------------------------
# check boost

#AX_BOOST_BASE([1.38.0])
#AX_BOOST_SYSTEM
#AX_BOOST_PROGRAM_OPTIONS
#CPPFLAGS="$CPPFLAGS $BOOST_CPPFLAGS"
#LDFLAGS="$LDFLAGS $BOOST_LDFLAGS"

# ----------------------------------------------------------
AC_CONFIG_FILES([Makefile
                 rcss/Makefile
				 rcss/rcg/Makefile
                 src/Makefile])
AC_OUTPUT
