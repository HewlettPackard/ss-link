# SPDX-License-Identifier: GPL-2.0
# Copyright 2026 Hewlett Packard Enterprise Development LP

BIN     = linktool
CC      = gcc
INCS    = -I ./
INCS   += -I ../../drivers/net/ethernet/hpe/sl/
INCS   += -I ../../drivers/net/ethernet/hpe/sl/core
INCS   += -I ../../drivers/net/ethernet/hpe/sl/core/hw
INCS   += -I ../../drivers/net/ethernet/hpe/sl/core/hw/switch
OPTS    = -D LINKTOOL
CFLAGS  = -Wall -Wextra -g $(INCS) $(OPTS)
SRCS    = ./linktool_aacs.c
SRCS   += ./linktool_misc.c
SRCS   += ./linktool_sbus.c
SRCS   += ./linktool_pmi.c
SRCS   += ./linktool_sbus_pmi.c
SRCS   += ../../drivers/net/ethernet/hpe/sl/core/hw/sl_core_hw_serdes_fw.c
SRCS   += ../../drivers/net/ethernet/hpe/sl/core/hw/sl_core_hw_serdes_core.c
SRCS   += ./linktool_cmds.c
SRCS   += ./linktool.c
OBJS    = $(SRCS:.c=.o)

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $(BIN) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(BIN)

.PHONY: all clean
