#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

.PHONY: all install clean dist-src

all:
	@catnip

install:
	@catnip install

clean:
	@echo clean ...
	@rm -rf build

dist-src:
	@tar -cjf libnx-`git describe --tags | sed 's/^v//'`.tar.bz2 include source data external Makefile CMakeLists.txt Catnip.cmake default_icon.jpg switch_rules switch.ld switch.specs
