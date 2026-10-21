/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _LINKTOOL_DRV_H_
#define _LINKTOOL_DRV_H_

typedef unsigned long  u64;
typedef unsigned int   u32;
typedef unsigned short u16;
typedef unsigned char  u8;

#define usleep_range(_x, _y)       usleep(_y);
#define test_bit(_bit, _ptr)       ((1UL << (_bit)) & *(_ptr))
#define BIT(_num)                  (1UL << (_num))
#define is_flag_set(_flags, _flag) ((_flags & _flag) == _flag)

#define PLATFORM_ASIC   0
#define PLATFORM_NETSIM 1
#define PLATFORM_Z1     2
#define PLATFORM_FPGA   3

// FIXME: is this correct for condor?
#define SL_SERDES_NUM_MICROS    4
#define SL_SERDES_NUM_PLLS      1
#define SL_SERDES_NUM_LANES     8
#define SL_SERDES_ACTIVE_MICROS 0xF

#define SL_CORE_HW_SERDES_CLOCKING_85       BIT(1)
#define SL_CORE_HW_SERDES_CLOCKING_82P5     0x1
#define SL_CORE_HW_SERDES_TX_PLL_BW_DEFAULT 0x30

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

int sl_core_data_lgrp_io_trace_set(struct sl_core_lgrp *core_lgrp, bool io_trace);
u64 sl_serdes_core_io_trace_lgrp_map_get(void);

#define SL_CORE_SERDES_LOG_NAME "linktool"

void log_enable_set(bool val);
bool log_enable_get();
inline static void lt_log(char *type, char *name, char *text, ...)
{
	char    msg[256];
	va_list args;

	if (log_enable_get() == false) {
		return;
	}

	snprintf(msg, sizeof(msg), "%-5s: %s %s\n", type, name, text);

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

#endif /* _LINKTOOL_DRV_H_ */
