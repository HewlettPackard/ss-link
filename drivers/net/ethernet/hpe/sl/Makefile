# SPDX-License-Identifier: GPL-2.0
# Copyright 2023-2026 Hewlett Packard Enterprise Development LP

include ../../../../../config.mak

MOD_NAME ?= $(SL_NAME)
SL_MOD_DIR ?= sshot

.PHONY: all default modules clean stage_install fw fw_clean cable_db cable_db_clean stage_uninstall

INSTALL        := install -p
TOUCH          := touch
SED            := sed
ECHO           := echo

# work around broken Debian/hms kernel build system
KNL_REL        ?= $(shell awk '/KERNELRELEASE/{print $$4}' $(KDIR)/.kernelvariables)

KNL_MOD_DIR       = $(STAGING_DIR)/lib/modules/$(KNL_REL)
KNL_TARGET        = $(shell cat '$(KDIR)/include/config/kernel.release')

MDIR = $(shell pwd)
SL_HDR_DIR = $(MDIR)/../../../../../include/linux/hpe/sl

KCPPFLAGS      += -I$(MDIR)
KCPPFLAGS      += -I$(MDIR)/media
KCPPFLAGS      += -I$(MDIR)/core
KCPPFLAGS      += -I$(MDIR)/ctrl
KCPPFLAGS      += -I$(MDIR)/log
KCPPFLAGS      += -I$(MDIR)/sysfs
KCPPFLAGS      += -I$(MDIR)/../../../../../include

ifdef PLATFORM_NIC
KCPPFLAGS      += -I$(MDIR)/../../../../../../cassini-headers/install/include
KNL_REL        := $(KERNELRELEASE)
ifeq ($(strip $(KNL_REL)),)
ifneq ($(wildcard $(KDIR)/include/config/kernel.release),)
KNL_REL        := $(strip $(shell cat $(KDIR)/include/config/kernel.release))
endif
ifeq ($(strip $(KNL_REL)),)
KNL_REL        := $(shell uname -r)
endif
endif
endif # PLATFORM_NIC

ifdef PLATFORM_SWITCH
# SS2
KCPPFLAGS      += -I$(STAGING_DIR)/usr/include/rosetta2/csrdef
KCPPFLAGS      += -I$(STAGING_DIR)/usr/include/rosetta2/csrcntr
# the following includes are needed for the build all environment
KCPPFLAGS      += -I/usr/include/rosetta2/csrdef
KCPPFLAGS      += -I/usr/include/rosetta2/csrcntr
# SS3
KCPPFLAGS      += -I$(STAGING_DIR)/usr/include/rosetta3/csrdef
KCPPFLAGS      += -I$(STAGING_DIR)/usr/include/rosetta3/csrcntr
# the following includes are needed for the build all environment
KCPPFLAGS      += -I/usr/include/rosetta3/csrdef
KCPPFLAGS      += -I/usr/include/rosetta3/csrcntr
endif # PLATFORM_SWITCH

KCPPFLAGS      += -I$(STAGING_DIR)/usr/include
KCPPFLAGS      += -I/usr/include
KCPPFLAGS      += -Werror -Wall

KNL_BUILD_ARGS += -C $(KDIR) M=$(MDIR)
KNL_BUILD_ARGS += KCPPFLAGS="$(KCPPFLAGS)"
KNL_BUILD_ARGS += INSTALL_MOD_PATH=$(STAGING_DIR)
KNL_BUILD_ARGS += INSTALL_MOD_DIR=$(SL_MOD_DIR)
KNL_BUILD_ARGS += KBUILD_EXTRA_SYMBOLS="$(patsubst %,$(KNL_MOD_DIR)/module.symvers.%,$(KNL_EXT_SYMBOLS))"

INSTALL_LINUX_HDRS     := sl.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_ldev.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_lgrp.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_link.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_fec.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_llr.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_mac.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_media.h
INSTALL_LINUX_HDRS     += $(SL_HDR_DIR)/sl_test.h

UNINSTALL_LINUX_HDRS     := sl.h
UNINSTALL_LINUX_HDRS     += sl_ldev.h
UNINSTALL_LINUX_HDRS     += sl_lgrp.h
UNINSTALL_LINUX_HDRS     += sl_link.h
UNINSTALL_LINUX_HDRS     += sl_fec.h
UNINSTALL_LINUX_HDRS     += sl_llr.h
UNINSTALL_LINUX_HDRS     += sl_mac.h
UNINSTALL_LINUX_HDRS     += sl_media.h
UNINSTALL_LINUX_HDRS     += sl_test.h

FW_PREFIX_SS2=sl_fw_ss2
FW_PREFIX_SS3=sl_fw_ss3
FW_QUAD_NAME=quad
FW_QUAD_VER_SS2=3.04
FW_OCTET_NAME=octet
FW_OCTET_VER_SS2=3.08
## FIXME: need to get the real version
FW_VER_SS3=1.00
FW_PATH=core/hw/ucode

CABLE_DB_NAME=sl_cable_db
CABLE_DB_PATH=media/data

default: all

all: stage_install

clean:
	$(MAKE) $(KNL_BUILD_ARGS) $@
	rm -f modules.livepatch

modules:
	$(MAKE) $(KNL_BUILD_ARGS) $@

fw:
	$(MDIR)/../../../../../scripts/make_ucode_bin.sh $(MDIR)/$(FW_PATH)/ss2_$(FW_QUAD_NAME).h  $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_QUAD_NAME)_$(FW_QUAD_VER_SS2).bin
	$(MDIR)/../../../../../scripts/make_ucode_bin.sh $(MDIR)/$(FW_PATH)/ss2_$(FW_OCTET_NAME).h $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_OCTET_NAME)_$(FW_OCTET_VER_SS2).bin
	$(MDIR)/../../../../../scripts/make_ucode_bin.sh $(MDIR)/$(FW_PATH)/ss3.h                  $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS3)_$(FW_VER_SS3).bin

fw_clean:
	$(RM) $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_QUAD_NAME)_$(FW_QUAD_VER_SS2).bin
	$(RM) $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_OCTET_NAME)_$(FW_OCTET_VER_SS2).bin
	$(RM) $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS3)_$(FW_VER_SS3).bin

cable_db:
	python3 $(MDIR)/../../../../../scripts/cable_db_to_bin.py \
		$(MDIR)/$(CABLE_DB_PATH)/$(CABLE_DB_NAME).tsv \
		$(MDIR)/$(CABLE_DB_PATH)/$(CABLE_DB_NAME).bin

cable_db_clean:
	$(RM) $(MDIR)/$(CABLE_DB_PATH)/$(CABLE_DB_NAME).bin

stage_install: modules fw cable_db
	$(INSTALL) -d $(STAGING_DIR)
	$(INSTALL) -d $(KNL_MOD_DIR)
	$(TOUCH) $(KNL_MOD_DIR)/modules.order
	$(SED) -i '/$(MOD_NAME).ko/d' $(KNL_MOD_DIR)/modules.order
	$(ECHO) $(KNL_MOD_DIR)/sshot/$(MOD_NAME).ko >> $(KNL_MOD_DIR)/modules.order
	$(TOUCH) $(STAGING_DIR)/lib/modules/$(KNL_REL)/modules.builtin
	$(MAKE) $(KNL_BUILD_ARGS) modules_install
	$(INSTALL) -m 644 Module.symvers $(KNL_MOD_DIR)/module.symvers.sl
	$(INSTALL) -d $(STAGING_DIR)/usr/include/linux/hpe/sl
	$(INSTALL) -m 644 $(INSTALL_LINUX_HDRS) $(STAGING_DIR)/usr/include/linux/hpe/sl
	$(INSTALL) -d $(STAGING_DIR)/lib/udev/rules.d
	$(INSTALL) -d $(STAGING_DIR)/usr/lib/modules-load.d
	$(INSTALL) -d $(STAGING_DIR)/usr/bin
	$(INSTALL) -m 755 ../../../../../usr/slstat $(STAGING_DIR)/usr/bin
	$(INSTALL) -d $(STAGING_DIR)/lib/firmware
	$(INSTALL) -m 755 $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_QUAD_NAME)_$(FW_QUAD_VER_SS2).bin   $(STAGING_DIR)/lib/firmware
	$(INSTALL) -m 755 $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS2)_$(FW_OCTET_NAME)_$(FW_OCTET_VER_SS2).bin $(STAGING_DIR)/lib/firmware
	$(INSTALL) -m 755 $(MDIR)/$(FW_PATH)/$(FW_PREFIX_SS3)_$(FW_VER_SS3).bin                        $(STAGING_DIR)/lib/firmware
	$(INSTALL) -m 644 $(MDIR)/$(CABLE_DB_PATH)/$(CABLE_DB_NAME).bin                                $(STAGING_DIR)/lib/firmware

stage_uninstall:
	if [ -d "$(STAGING_DIR)" ]; then \
		for hdr in $(UNINSTALL_LINUX_HDRS); do \
			$(RM) $(STAGING_DIR)/usr/include/linux/hpe/sl/$$hdr; \
		done; \
		$(RM) $(STAGING_DIR)/usr/bin/slstat; \
		$(RM) $(STAGING_DIR)/lib/firmware/$(FW_PREFIX_SS2)_$(FW_QUAD_NAME)_$(FW_QUAD_VER_SS2).bin; \
		$(RM) $(STAGING_DIR)/lib/firmware/$(FW_PREFIX_SS2)_$(FW_OCTET_NAME)_$(FW_OCTET_VER_SS2).bin; \
		$(RM) $(STAGING_DIR)/lib/firmware/$(FW_PREFIX_SS3)_$(FW_VER_SS3).bin; \
		$(RM) $(STAGING_DIR)/lib/firmware/$(CABLE_DB_NAME).bin; \
		if [ -d "$(STAGING_DIR)/lib/modules" ]; then \
			find "$(STAGING_DIR)/lib/modules" -type f \
			\( -name "$(MOD_NAME).ko*" -o -name "modules.*" -o -name "module.symvers.sl" \) \
			-delete; \
			find "$(STAGING_DIR)/lib/modules" -mindepth 1 -type d -empty -delete; \
		fi; \
		rmdir $(STAGING_DIR)/usr/include/linux/hpe/sl; \
		rmdir $(STAGING_DIR)/usr/include/linux/hpe; \
		rmdir $(STAGING_DIR)/usr/include/linux; \
		rmdir $(STAGING_DIR)/usr/include; \
		rmdir $(STAGING_DIR)/usr/lib/modules-load.d; \
		rmdir $(STAGING_DIR)/usr/lib; \
		rmdir $(STAGING_DIR)/lib/udev/rules.d; \
		rmdir $(STAGING_DIR)/lib/udev; \
		rmdir $(STAGING_DIR)/usr/bin; \
		rmdir $(STAGING_DIR)/usr; \
		rmdir $(STAGING_DIR)/lib/firmware; \
		rmdir $(STAGING_DIR)/lib/modules; \
		rmdir $(STAGING_DIR)/lib; \
		rmdir $(STAGING_DIR); \
	fi

# last line
