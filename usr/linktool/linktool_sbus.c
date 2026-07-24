// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include "linktool.h"

int sbus_wr(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 reg_addr, u32 data32)
{
	int  rtn;
	char cmd[1000];

	(void)core_lgrp;

	lt_log("INFO", "SBUS WR",
	       "start (dev_addr = 0x%X, reg_addr = 0x%X, data = 0x%X)", dev_addr, reg_addr, data32);

	// FIXME: hardcode chip 0 and ring 0
	snprintf(cmd, sizeof(cmd), SBUS_COMMAND_WR_FORMAT, 0, 0, dev_addr, reg_addr, data32);

	rtn = aacs_send(cmd);
	if (rtn) {
		lt_log("ERROR", "SBUS WR", "rtn = %d", rtn);
		return rtn;
	}

	/* just read any return */
	aacs_recv(&data32);

	lt_log("INFO", "SBUS WR", "end");

	return 0;
}

int sbus_field_wr(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 reg_addr, u8 lsb, u32 mask, u32 data32)
{
	int rtn;
	u32 local_data32;

	lt_log("INFO", "SBUS WR field",
	       "start (dev_addr = 0x%X, reg_addr = 0x%X, lsb = %d, mask = 0x%X, data = 0x%X)",
	       dev_addr, reg_addr, lsb, mask, data32);

	rtn = sbus_rd(core_lgrp, dev_addr, reg_addr, &local_data32);
	if (rtn) {
		lt_log("ERROR", "SBUS WR field", "rtn = %d", rtn);
		return rtn;
	}

	local_data32 = ((local_data32 & (~(mask << lsb))) | (data32 << lsb));

	rtn = sbus_wr(core_lgrp, dev_addr, reg_addr, local_data32);
	if (rtn) {
		lt_log("ERROR", "SBUS WR field", "rtn = %d", rtn);
		return rtn;
	}

	lt_log("INFO", "SBUS WR field", "end");

	return 0;
}

int sbus_rd(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 reg_addr, u32 *data32)
{
	int  rtn;
	char cmd[1000];

	(void)core_lgrp;

	lt_log("INFO", "SBUS RD",
	       "start (dev_addr = 0x%X, reg_addr = 0x%X)", dev_addr, reg_addr);

	// FIXME: hardcode chip 0 and ring 0
	snprintf(cmd, sizeof(cmd), SBUS_COMMAND_RD_FORMAT, 0, 0, dev_addr, reg_addr, 0);

	rtn = aacs_send(cmd);
	if (rtn) {
		lt_log("ERROR", "SBUS RD", "rtn = %d", rtn);
		return rtn;
	}

	rtn = aacs_recv(data32);
	if (rtn) {
		lt_log("ERROR", "SBUS RD", "rtn = %d", rtn);
		return rtn;
	}

	lt_log("INFO", "SBUS RD", "end (data = 0x%X)", *data32);

	return 0;
}

int sbus_field_rd(struct sl_core_lgrp *core_lgrp, u8 dev_addr, u8 reg_addr, u8 lsb, u32 mask, u32 *data32)
{
	int rtn;
	u32 local_data32;

	lt_log("INFO", "SBUS RD field",
	       "start (dev_addr = 0x%X, reg_addr = 0x%X, lsb = %d, mask = 0x%X)",
	       dev_addr, reg_addr, lsb, mask);

	rtn = sbus_rd(core_lgrp, dev_addr, reg_addr, &local_data32);
	if (rtn) {
		lt_log("ERROR", "SBUS RD field", "rtn = %d", rtn);
		return rtn;
	}

	*data32 = ((local_data32 >> lsb) & mask);

	lt_log("INFO", "SBUS RD field", "end (data = 0x%X)", *data32);

	return 0;
}
