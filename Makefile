# SPDX-License-Identifier: GPL-2.0
# Copyright 2023,2024,2025 Hewlett Packard Enterprise Development LP

.PHONY: default setup all stage_install stage_uninstall clean install

include config.mak

SS_VER := $(sort $(patsubst -DSL_SS%=1,%,$(filter -DSL_SS2=1 -DSL_SS3=1,$(KCPPFLAGS))))
ifneq (1,$(words $(SS_VER)))
$(error "Must have SL_SS2 exclusive or SL_SS3 defined!")
endif

SRCTOP ?= $(shell pwd)
export SRCTOP

DIRECT_TARGETS = setup install package image dist rpm

MAKECMDGOALS ?= stage_install

default: all

$(filter-out $(DIRECT_TARGETS),$(MAKECMDGOALS)) :
	@echo "Running: $@"
ifdef PLATFORM_SWITCH
	$(MAKE) -C pkgconfig $(MAKECMDGOALS)
endif
	$(MAKE) -C drivers/net/ethernet/hpe/sl $(MAKECMDGOALS)
ifdef SL_BUILD_TEST
	$(MAKE) -C drivers/net/ethernet/hpe/sl_test $(MAKECMDGOALS)
endif
ifdef SL_BUILD_USR
	$(MAKE) -C usr $(MAKECMDGOALS)
endif

setup:
	./contrib/install_git_hooks.sh

all: setup
	$(MAKE) stage_install

$(INSTALL_DIR):
	mkdir -p $(INSTALL_DIR)

install: $(INSTALL_DIR)
	@echo "installing to $(INSTALL_DIR)"
	tar cf - -C $(STAGING_DIR) . |tar xf - -C $(INSTALL_DIR)

package:
	if [ -f config.mak ] ; then mv config.mak .config.mak.prev ; fi
	cp debian/changelog.template debian/changelog
	DEB_BUILD_PROFILES=sw$(SS_VER) dpkg-buildpackage -uc -us -ui
	$(RM) debian/changelog
	if [ -f .config.mak.prev ] ; then mv .config.mak.prev config.mak ; fi
	install -d $(STAGING_DIR)/packages
	mv ../sl-driver-sw$(SS_VER)*.deb $(STAGING_DIR)/packages
	mv ../sl-driver*.tar.gz $(STAGING_DIR)/packages

##########################################

PACKAGE = sl
VERSION = 0.1
DISTFILES = $(shell git ls-files 2>/dev/null || find . -type f)

all-cass:
	$(MAKE) stage_install

targz: $(DISTFILES)
	tar czf $(PACKAGE)-$(VERSION).tar.gz --transform 's/^/$(PACKAGE)-$(VERSION)\//' $(DISTFILES)

$(PACKAGE)-$(VERSION).tar.gz: targz

rpm: $(PACKAGE)-$(VERSION).tar.gz
	BUILD_METADATA='0' rpmbuild -v -ta $<

# last line
