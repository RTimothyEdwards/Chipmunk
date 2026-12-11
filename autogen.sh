#!/bin/sh
# Regenerate configure, Makefile.in and the build-aux scripts after
# editing configure.ac or Makefile.am.  Requires autoconf, automake and
# pkg-config (for pkg.m4).
set -e
cd "`dirname "$0"`"
autoreconf --force --install --verbose
