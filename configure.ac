dnl Process this file with autoconf (or run ./autogen.sh) to produce configure.

AC_PREREQ([2.69])
AC_INIT([chipmunk], m4_esyscmd_s([cat VERSION]), [], [chipmunk])
AC_CONFIG_SRCDIR([log/src/log.c])
AC_CONFIG_AUX_DIR([build-aux])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wall])

dnl Generated files (configure, Makefile.in) are committed to the
dnl repository, so the rules that regenerate them are only enabled with
dnl --enable-maintainer-mode.  After editing configure.ac or Makefile.am,
dnl run ./autogen.sh.
AM_MAINTAINER_MODE

dnl The p2c-generated code is not yet safe to optimize (it relies on
dnl setjmp/longjmp with non-volatile locals), so build with -g only
dnl unless the user asks otherwise.
: ${CFLAGS="-g"}

AC_PROG_CC
AM_PROG_AR
AC_PROG_RANLIB
AC_PROG_LN_S
AC_CHECK_TOOL([NM], [nm])
AS_IF([test -z "$NM"], [AC_MSG_ERROR([nm is required to build chipmunk])])

dnl Libraries
PKG_PROG_PKG_CONFIG
PKG_CHECK_MODULES([X11], [x11])
AC_SEARCH_LIBS([sqrt], [m])

AC_CONFIG_FILES([Makefile])
AC_OUTPUT

dnl Expand ${exec_prefix} etc. for the summary
chipmunk_datadir=`eval eval echo "$datadir/chipmunk"`
chipmunk_bindir=`eval eval echo "$bindir"`
AC_MSG_NOTICE([
  chipmunk $VERSION configured:
    programs:         $chipmunk_bindir/{diglog,analog,loged}
    runtime library:  $chipmunk_datadir
])
