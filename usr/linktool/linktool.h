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

typedef unsigned long  u64;
typedef unsigned int   u32;
typedef unsigned short u16;
typedef unsigned char  u8;

#define EIO 5

#define usleep_range(_x, _y)      usleep(_y);
#define test_bit(_bit, _ptr)      ( (1UL << (_bit)) & *(_ptr) )

/* sbus chipringbus reg cmd data */
#define SBUS_COMMAND_WR_FORMAT "@sbus %x%x%02x %02x 01 0x%08x\n"
#define SBUS_COMMAND_RD_FORMAT "sbus %x%x%02x %02x 02 0x%08x\n"

#define SBUS_PMI_STATUS_REG    1
#define SBUS_PMI_ADDR_REG      2
#define SBUS_PMI_DATA_MASK_REG 3
#define SBUS_PMI_DATA_OUT_REG  4

#define PLATFORM_ASIC   0
#define PLATFORM_NETSIM 1
#define PLATFORM_Z1     2
#define PLATFORM_FPGA   3

#define DEVICE_ID_R3 0x041C
#define DEVICE_ID_C3 0x0373

// FIXME: is this correct for condor?
#define SL_SERDES_NUM_MICROS    4
#define SL_SERDES_NUM_PLLS      1
#define SL_SERDES_NUM_LANES     8
#define SL_SERDES_ACTIVE_MICROS 0xF

// FIXME: this is pulled directly from the driver
#define SL_CORE_HW_SERDES_CLOCKING_82P5 0x1

#define SL_CORE_SERDES_LOG_NAME "serdes"
void log_enable_set(bool val);
bool log_enable_get();
inline static void lt_log(char *type, char *name, char *text, ...)
{
	char    msg[256];
	va_list args;

	if (log_enable_get() == false) {
		return;
	}

	sprintf(msg, "%-5s: %s %s\n", type, name, text);

	va_start(args, text);
	vprintf(msg, args);
	va_end(args);
}
#define sl_core_log_dbg(_ptr, _name, _text, ...)        lt_log("DEBUG", (_name), (_text), ##__VA_ARGS__)
#define sl_core_log_info(_ptr, _name, _text, ...)       lt_log("INFO",  (_name), (_text), ##__VA_ARGS__)
#define sl_core_log_warn(_ptr, _name, _text, ...)       lt_log("WARN",  (_name), (_text), ##__VA_ARGS__)
#define sl_core_log_warn_trace(_ptr, _name, _text, ...) lt_log("WARN",  (_name), (_text), ##__VA_ARGS__)
#define sl_core_log_err(_ptr, _name, _text, ...)        lt_log("ERROR", (_name), (_text), ##__VA_ARGS__)
#define sl_core_log_err_trace(_ptr, _name, _text, ...)  lt_log("ERROR", (_name), (_text), ##__VA_ARGS__)

struct firmware {
	size_t    size;
	const u8 *data;
};

struct sl_core_ldev {
	u8                                platform;
	u16                               device_id;
	struct {
		u16                      *addrs;
		const struct firmware    *fw;
	} serdes;
};

struct sl_dt_lgrp_info {
	u8 dev_id;
	u8 dev_addr;
};

struct sl_core_lgrp {
	u8                              num;
	struct sl_core_ldev            *core_ldev;
	struct {
		struct sl_dt_lgrp_info  dt;
		u16                     clocking;
	} serdes;
};

#include "hw/sl_core_hw_sbus.h"
#include "hw/sl_core_hw_pmi.h"
#include "hw/sl_core_hw_sbus_pmi.h"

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

/* tracing - not functional, needed to compile */
int sl_core_data_lgrp_io_trace_set(struct sl_core_lgrp *core_lgrp, bool io_trace);
u64 sl_serdes_core_io_trace_lgrp_map_get(void);

#endif /* _LINKTOOL_H_ */
