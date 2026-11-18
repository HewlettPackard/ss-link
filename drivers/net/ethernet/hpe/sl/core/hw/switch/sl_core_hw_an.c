// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "sl_core_link.h"
#include "base/sl_core_log.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_an.h"

#define LOG_NAME SL_CORE_HW_AN_LOG_NAME

void sl_core_hw_an_config_timers(struct sl_core_link *core_link)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "config timers (port = %d)", port);

	SL_CSR_READ_LINK_OFFSET(core_ldev, core_link, CFG_PCS_AUTONEG_TIMERS, 8, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_AUTONEG_TIMERS_WORD1_LINK_FAIL_INHIBIT_TIMER_MAX, 0x3FFFFFFFF);
	SL_CSR_WRITE_LINK_OFFSET(core_ldev, core_link, CFG_PCS_AUTONEG_TIMERS, 8, data64);

	if (SL_PLATFORM_IS_EMULATOR(core_link->core_lgrp->core_ldev)) {
		SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS_AUTONEG_TIMERS, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_AUTONEG_TIMERS_WORD0_BREAK_LINK_TIMER_MAX, 50000);
		SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_PCS_AUTONEG_TIMERS, data64);
	}

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_PCS_AUTONEG_TIMERS);
}
