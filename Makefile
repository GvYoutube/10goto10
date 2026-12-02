CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -pedantic
PREFIX ?= /usr/local
VERSION ?= 0.1.0
ARCH ?= $(shell dpkg --print-architecture)
.PHONY: all install deb
all: 10goto10_emu
10goto10: emulate.c
	$(CC) -std=c11 $(CFLAGS) emulate.c -lm -o $@
install: 10goto10_emu
	install -D -m 755 10goto10 "$(DESTDIR)$(PREFIX)/bin/10goto10_emu"
deb: 10goto10_emu
	mkdir -p build/package/DEBIAN build/package/usr/bin
	sed -e 's/^Version: .*/Version: $(VERSION)/' \
	    -e 's/^Architecture: .*/Architecture: $(ARCH)/' \
	    debian/control > build/package/DEBIAN/control
	install -m 755 10goto10_emu build/package/usr/bin/10goto10_emu
	dpkg-deb --build build/package build/10goto10_$(VERSION)_$(ARCH).deb
