# Process this file with automake (or run ./autogen.sh) to produce Makefile.in.
#
# Builds the Chipmunk tools:
#   diglog   the LOG schematic editor with the digital simulator
#   analog   a link to diglog; selects the analog simulator
#   loged    the gate (symbol) editor
#
# Programs are installed in $(bindir); the run-time library (gate
# libraries, configuration files, fonts, lessons, documentation) is
# installed in $(pkgdatadir), i.e. $(datadir)/chipmunk.  At run time the
# LOGLIB environment variable overrides the library location.

AM_CPPFLAGS = \
	-I$(srcdir)/src \
	-DCHIPLIB=\"$(pkgdatadir)\" \
	-DLOGLIB=\"$(pkgdatadir)\" \
	-DCHIPMUNK_VERSION=\"`cat $(srcdir)/VERSION`\" \
	$(X11_CFLAGS)

# Compiler flags that the code needs; see configure.ac
AM_CFLAGS = $(SAFE_CFLAGS)

# The program shows the version number; compile it again when that changes
src/diglog.$(OBJEXT): $(srcdir)/VERSION

# ---------------------------------------------------------------------
# psys: the Pascal run-time and system emulation library

noinst_LIBRARIES = src/psys/libp2c.a

src_psys_libp2c_a_SOURCES = \
	src/psys/sysdevs.c \
	src/psys/misc.c \
	src/psys/newci.c \
	src/psys/mamplot.c \
	src/psys/plot.c \
	src/psys/filepack.c \
	src/psys/mylib.c \
	src/psys/newkbd.c \
	src/psys/newasmlib.c \
	src/psys/newcrt.c \
	src/psys/mathlib.c \
	src/psys/rnd.c \
	src/psys/regexlib.c \
	src/psys/numex.c \
	src/psys/p2clib.c

# ---------------------------------------------------------------------
# diglog/analog and loged

dig_sources = \
	src/sim.c \
	src/logdig.c \
	src/simasm.c \
	src/simed.c \
	src/diggates.c \
	src/atod.c \
	src/hier.c \
	src/simhier.c \
	src/gatefile.c

analog_sources = \
	src/analog/globals.c \
	src/analog/nsolver.c \
	src/analog/main.c \
	src/analog/inter.c \
	src/analog/numbers.c \
	src/analog/mmeter.c \
	src/analog/iscope.c \
	src/analog/devtechp.c \
	src/analog/vdiff.c \
	src/analog/vswitch.c \
	src/analog/dtoa.c \
	src/analog/stairs.c \
	src/analog/runspec.c \
	src/analog/idiff.c \
	src/analog/iswitch1.c \
	src/analog/iswitch2.c \
	src/analog/devtechn.c \
	src/analog/resfloat.c \
	src/analog/capfloat.c \
	src/analog/nfet4.c \
	src/analog/pfet4.c \
	src/analog/nfet5.c \
	src/analog/pfet5.c \
	src/analog/pfet6.c \
	src/analog/pspc1.c \
	src/analog/nspc1.c \
	src/analog/nfet7t.c \
	src/analog/nfet7f.c \
	src/analog/pfet7t.c \
	src/analog/pfet7f.c \
	src/analog/thermal.c \
	src/analog/tc.c \
	src/analog/moscap.c \
	src/analog/ganglion.c \
	src/analog/hres.c \
	src/analog/indfloat.c \
	src/analog/physical.c \
	src/analog/npn1.c \
	src/analog/pnp1.c \
	src/analog/npn2.c \
	src/analog/pnp2.c \
	src/analog/diode1.c \
	src/analog/pwl.c \
	src/analog/rtd.c

# Simulator code, shared by diglog and loged
sim_sources = src/builtin.c $(dig_sources) $(analog_sources)

# Tools in diglog (simulators, plotter, netlisters)
tool_sources = $(sim_sources) \
	src/lplot.c \
	src/spice.c

bin_PROGRAMS = diglog loged

diglog_SOURCES = \
	src/diglog.c \
	$(tool_sources) \
	src/xsupport.c \
	src/proctable.c \
	src/logdef.c

loged_SOURCES = \
	src/loged.c \
	$(sim_sources) \
	src/xsupport.c

LDADD = src/psys/libp2c.a $(X11_LIBS)

bin_SCRIPTS = src/fixfet7

# "analog" is diglog started under another name.
install-exec-hook:
	cd $(DESTDIR)$(bindir) && rm -f analog$(EXEEXT) && \
		$(LN_S) diglog$(EXEEXT) analog$(EXEEXT)

uninstall-hook:
	rm -f $(DESTDIR)$(bindir)/analog$(EXEEXT)

noinst_HEADERS = \
	src/analog/capfloat.h \
	src/analog/devtechn.h \
	src/analog/devtechp.h \
	src/analog/diode1.h \
	src/analog/ganglion.h \
	src/analog/globals.h \
	src/analog/hres.h \
	src/analog/indfloat.h \
	src/analog/idiff.h \
	src/analog/inter.h \
	src/analog/iscope.h \
	src/analog/iswitch1.h \
	src/analog/iswitch2.h \
	src/analog/main.h \
	src/analog/mmeter.h \
	src/analog/moscap.h \
	src/analog/nfet4.h \
	src/analog/nfet5.h \
	src/analog/nfet7f.h \
	src/analog/nfet7t.h \
	src/analog/npn1.h \
	src/analog/npn2.h \
	src/analog/nsolver.h \
	src/analog/nspc1.h \
	src/analog/numbers.h \
	src/analog/pfet4.h \
	src/analog/pfet5.h \
	src/analog/pfet6.h \
	src/analog/pfet7f.h \
	src/analog/pfet7t.h \
	src/analog/physical.h \
	src/analog/pnp1.h \
	src/analog/pnp2.h \
	src/analog/pspc1.h \
	src/analog/pwl.h \
	src/analog/resfloat.h \
	src/analog/rtd.h \
	src/analog/runspec.h \
	src/analog/stairs.h \
	src/analog/tc.h \
	src/analog/thermal.h \
	src/analog/vdiff.h \
	src/analog/vswitch.h \
	src/analog/dtoa.h \
	src/builtin.h \
	src/curs_arr.h \
	src/curs_box.h \
	src/curs_cpy.h \
	src/curs_del.h \
	src/curs_prb.h \
	src/logdef.h \
	src/logdig.h \
	src/font.h \
	src/gatefile.h \
	src/hier.h \
	src/lplot.h \
	src/diggates.h \
	src/psys/filepack.h \
	src/psys/mathlib.h \
	src/psys/misc.h \
	src/psys/mylib.h \
	src/psys/newasm.h \
	src/psys/newci.h \
	src/psys/newcrt.h \
	src/psys/newkbd.h \
	src/psys/numex.h \
	src/psys/p2c.h \
	src/psys/plot.h \
	src/psys/plot_routines.h \
	src/psys/regexlib.h \
	src/psys/rnd.h \
	src/psys/sysdevs.h \
	src/psys/sysglobals.h \
	src/sim.h \
	src/atod.h \
	src/simasm.h \
	src/simed.h \
	src/simhier.h \
	src/spice.h \
	src/xsupport.h

# ---------------------------------------------------------------------
# Run-time library

pkgdata_DATA = \
	lib/actel.gate \
	lib/actellog.cnf \
	lib/ana.gate \
	lib/analog-man.ps \
	lib/analog-tr.ps \
	lib/analog.cnf \
	lib/chargepump-hv.lgf \
	lib/chargepump.lgf \
	lib/cheat.text \
	lib/chipmunk.cnf \
	lib/chipmunk.doc \
	lib/chipmunk.gate \
	lib/chipmunk.text \
	lib/diglog.cnf \
	lib/fet5model.ps \
	lib/fet7model.pdf \
	lib/genlog.cnf \
	lib/groups.cnf \
	lib/ledit_models \
	lib/lesson1.lgf \
	lib/lesson2.lgf \
	lib/lesson3.lgf \
	lib/lesson4.lgf \
	lib/lesson5.lgf \
	lib/librstr.cnf \
	lib/lplot.cnf \
	lib/models.cnf \
	lib/mos.cnf \
	lib/mos14tb.cnf \
	lib/mos26g.cnf \
	lib/mos_example.cnf \
	lib/mosscn12.cnf \
	lib/news.text \
	lib/pens.cnf \
	lib/plot.font \
	lib/post.spc \
	lib/pre.spc \
	lib/preamble.ps \
	lib/pwl-test.iv \
	lib/pwl-test.lgf \
	lib/sar-adc.lgf \
	lib/sar-control.lgf \
	lib/spc.cnf \
	lib/spc.tim \
	lib/spcfet5.lgf \
	lib/spctest.lgf \
	lib/texstuff.ps \
	lib/untilstuff.ps \
	lib/vlsi.cnf

EXTRA_DIST = \
	$(pkgdata_DATA) \
	$(bin_SCRIPTS) \
	VERSION \
	autogen.sh \
	README.md \
	LICENSE \
	src/README \
	src/COPYING \
	src/LNOTES \
	src/chipmunk.cnf \
	src/chipmunk.gate \
	src/psys/README \
	src/psys/COPYING
