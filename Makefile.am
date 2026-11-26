ACLOCAL_AMFLAGS = -I m4
SUBDIRS = src

EXTRA_DIST = \
	VERSION \
	data/flrig.desktop \
	data/flrig.xpm \
	data/win32/fl_app.nsi \
	data/win32/flrig.ico \
	data/mac/Info.plist.in \
	data/mac/flrig.icns \
	scripts/mknsisinst.sh \
	scripts/buildmxe.sh \
	scripts/builddist.sh \
	scripts/mkappbundle.sh \
	scripts/build-autotools-linux.sh \
	scripts/build-autotools-mxe.sh \
	scripts/build-cmake-linux.sh \
	scripts/build-cmake-mxe.sh \
	CMakeLists.txt \
	cmake/config.h.in \
	cmake/mxe-x86_64.cmake \
	DEVELOPER-README.md \
	DEVELOPER-README.pdf \
	src/rigs/DEVELOPER-README.md

if DARWIN
appbundle:
	(cd src && $(MAKE) $(AM_MAKEFLAGS) $@)
endif

if HAVE_NSIS
nsisinst:
	(cd src && $(MAKE) $(AM_MAKEFLAGS) $@)
endif
