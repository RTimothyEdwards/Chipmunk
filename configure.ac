dnl Process this file with autoconf (or run ./autogen.sh) to produce configure.

AC_PREREQ([2.69])
AC_INIT([chipmunk], m4_esyscmd_s([cat VERSION]), [], [chipmunk])
AC_CONFIG_SRCDIR([src/diglog.c])
AC_CONFIG_AUX_DIR([build-aux])
AM_INIT_AUTOMAKE([foreign subdir-objects -Wall])

dnl Generated files (configure, Makefile.in) are committed to the
dnl repository, so the rules that regenerate them are only enabled with
dnl --enable-maintainer-mode.  After editing configure.ac or Makefile.am,
dnl run ./autogen.sh.
AM_MAINTAINER_MODE

: ${CFLAGS="-g -O2"}

AC_PROG_CC

dnl Much of the code was converted from Pascal.  Do not let the compiler
dnl assume that objects are never accessed through pointers to another type,
dnl or that integers never overflow.  These flags are used in addition to
dnl CFLAGS.  Also check the arguments of printf().
SAFE_CFLAGS=
save_CFLAGS=$CFLAGS
for flag in -fno-strict-aliasing -fwrapv -Wformat \
	-Wno-format-truncation; do
    AC_MSG_CHECKING([whether $CC accepts $flag])
    CFLAGS="$save_CFLAGS $flag"
    AC_COMPILE_IFELSE([AC_LANG_PROGRAM()],
	[AC_MSG_RESULT([yes]); SAFE_CFLAGS="$SAFE_CFLAGS $flag"],
	[AC_MSG_RESULT([no])])
done
CFLAGS=$save_CFLAGS
AC_SUBST([SAFE_CFLAGS])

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
