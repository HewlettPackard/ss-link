/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _LINKTOOL_H_
#define _LINKTOOL_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "linktool_drv.h"

/* sbus chipringbus reg cmd data */
#define SBUS_COMMAND_WR_FORMAT "@sbus %x%x%02x %02x 01 0x%08x\n"
#define SBUS_COMMAND_RD_FORMAT "sbus %x%x%02x %02x 02 0x%08x\n"

#define SBUS_PMI_STATUS_REG    1
#define SBUS_PMI_ADDR_REG      2
#define SBUS_PMI_DATA_MASK_REG 3
#define SBUS_PMI_DATA_OUT_REG  4

#define DEVICE_ID_R3 0x041C
#define DEVICE_ID_C3 0x0373

#define LOG_DBG(_log, _format, ...)               \
	if (_log) {                               \
		printf("DEBUG: ");                \
		printf((_format), ##__VA_ARGS__); \
	}
#define LOG_INFO(_format, ...)                    \
	printf("INFO : ");                        \
	printf((_format), ## __VA_ARGS__);
#define LOG_ERR(_format, ...)                     \
	printf("ERROR: ");                        \
	printf((_format), ##__VA_ARGS__);

void aacs_log_set(u8 val);
int  aacs_connect();
int  aacs_send(char *cmd);
int  aacs_recv(u32 *data);
void aacs_disconnect();

void cmds_log_set(u8 val);

void lt_sbus_wr(u8 chip, u8 ring, u8 dev_addr, u8 reg_addr, u32 data32);
void lt_sbus_rd(u8 chip, u8 ring, u8 dev_addr, u8 reg_addr, u32 *data32);
void lt_pmi_wr(u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 data32);
void lt_pmi_rd(u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 *data32);
void lt_sbus_pmi_wr(u8 dev_addr, u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 data32);
void lt_sbus_pmi_rd(u8 dev_addr, u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 *data32);
void lt_info_get();
void lt_fw_load();
void lt_core_init();

u8 lt_dev_addr_get();
u8 lt_dev_id_get();

#endif /* _LINKTOOL_H_ */
