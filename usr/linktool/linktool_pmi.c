// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include "linktool.h"

int pmi_wr(struct sl_core_lgrp *core_lgrp, u8 dev_id, u8 lane, u8 pll, u16 addr, u16 data16, u16 mask)
{
	int rtn;

	rtn = sbus_pmi_wr(core_lgrp, core_lgrp->serdes.dt.dev_addr, dev_id, lane, pll, addr, data16, mask);
	if (rtn) {
		lt_log("ERROR", "PMI WR", "rtn = %d", rtn);
		return rtn;
	}

	lt_log("INFO", "PMI WR", "data = 0x%X", data16);

	return 0;
}

int pmi_rd(struct sl_core_lgrp *core_lgrp, u8 dev_id, u8 lane, u8 pll, u16 addr, u16 *data16)
{
	int rtn;

	rtn = sbus_pmi_rd(core_lgrp, core_lgrp->serdes.dt.dev_addr, dev_id, lane, pll, addr, 0xFFFF, data16);
	if (rtn) {
		lt_log("ERROR", "PMI RD", "rtn = %d", rtn);
		return rtn;
	}

	lt_log("INFO", "PMI RD", "data = 0x%X", *data16);

	return 0;
}
