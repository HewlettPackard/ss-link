#
# Install per switch generation (sw2/sw3) package config files
#
include ../config.mak

SS_VER := $(sort $(patsubst -DSL_SS%=1,%,$(filter -DSL_SS2=1 -DSL_SS3=1,$(KCPPFLAGS))))
ifneq (1,$(words $(SS_VER)))
$(error "Must have SL_SS2 exclusive or SL_SS3 defined!")
endif

.PHONY: default all stage_install stage_uninstall clean

MAKECMDGOALS  ?= stage_install
PKGCONFIG_DIR  = $(STAGING_DIR)/usr/lib/$(DISCRIMINATOR)/pkgconfig
PC_FILE        = sl-driver-sw$(SS_VER)-dev.pc

default all clean :

stage_install:
	@echo installing pkgconfig files
	install -d $(PKGCONFIG_DIR)
	sed -e 's/@SS_VER@/$(SS_VER)/g' -e 's/@KNL_REL@/$(KNL_REL)/g' sl-driver-swN-dev.pc.in \
		> $(PKGCONFIG_DIR)/$(PC_FILE)

stage_uninstall:
	@echo removing pkgconfig files
	$(RM) $(PKGCONFIG_DIR)/$(PC_FILE)
	-rmdir --ignore-fail-on-non-empty $(PKGCONFIG_DIR) $(STAGING_DIR)/usr/lib/$(DISCRIMINATOR) 2>/dev/null

# last line
