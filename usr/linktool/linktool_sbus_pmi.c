// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include "linktool.h"

int sbus_pmi_wr(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 dev_id, u8 lane,
		u8 pll, u16 addr, u16 data16, u16 mask)
{
	int rtn;
	u32 addr32;
	u32 data32;

	addr32 = PMI_ADDR32(dev_id, pll, lane, addr);
	data32 = (~mask & 0xFFFF) | (data16 << 16);

	lt_log("INFO", "SBUS PMI WR",
	       "start (dev_addr = 0x%02X, dev_id = 0x%X, lane = %d, pll = %d, addr = 0x%04X, data = 0x%04X, mask = 0x%04X, addr32 = 0x%08X, data32 = 0x%08X)",
	       dev_addr, dev_id, lane, pll, addr, data16, mask, addr32, data32);

	rtn = sbus_wr(core_lgrp, dev_addr, SBUS_PMI_ADDR_REG, addr32); /* PMI_ADDR */
	if (rtn) {
		lt_log("ERROR", "SBUS PMI WR addr", "rtn = %d", rtn);
		return rtn;
	}

	rtn = sbus_wr(core_lgrp, dev_addr, SBUS_PMI_DATA_MASK_REG, data32); /* PMI MASK+DATA */
	if (rtn) {
		lt_log("ERROR", "SBUS PMI WR mask+data", "rtn = %d", rtn);
		return rtn;
	}

	rtn = sbus_rd(core_lgrp, dev_addr, SBUS_PMI_STATUS_REG, &data32);
	if (rtn) {
		lt_log("ERROR", "SBUS PMI WR recv", "rtn = %d", rtn);
		return rtn;
	}

	lt_log("INFO", "SBUS PMI WR", "end");

	return 0;
}

int sbus_pmi_rd(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 dev_id, u8 lane,
		u8 pll, u16 addr, u16 mask, u16 *data16)
{
	int rtn;
	u32 addr32;
	u32 data32;

	addr32 = PMI_ADDR32(dev_id, pll, lane, addr);

	lt_log("INFO", "SBUS PMI RD",
	       "start (dev_addr = 0x%02X, dev_id = 0x%X, lane = %d, pll = %d, addr = 0x%04X, mask = 0x%04X, addr32 = 0x%08X)",
	       dev_addr, dev_id, lane, pll, addr, mask, addr32);

	rtn = sbus_wr(core_lgrp, dev_addr, SBUS_PMI_ADDR_REG, addr32); /* PMI_ADDR */
	if (rtn) {
		lt_log("ERROR", "SBUS PMI RD addr", "rtn = %d", rtn);
		return rtn;
	}

	rtn = sbus_rd(core_lgrp, dev_addr, SBUS_PMI_DATA_OUT_REG, &data32); /* PMI DATA OUT */
	if (rtn) {
		lt_log("ERROR", "SBUS PMI RD data", "rtn = %d", rtn);
		return rtn;
	}

	if (data32 & (1 << 17)) { /* PMI ERROR */
		lt_log("ERROR", "SBUS PMI RD failed", "data32 = 0x%X", data32);
		rtn = -EIO;
		return rtn;
	}

	*data16 = (u16)data32 & mask;

	lt_log("INFO", "SBUS PMI RD", "end (data = 0x%X)", *data16);

	return 0;
}
