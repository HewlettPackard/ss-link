// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "base/sl_core_log.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_pcs.h"

#define LOG_NAME SL_CORE_HW_PCS_LOG_NAME

void sl_core_hw_pcs_keep_all_lanes_active_set(struct sl_core_link *core_link, u64 value)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port      = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME,
			"keep all lanes active set (port = %u, value = 0x%llX)", port, value);

	if (!SL_PLATFORM_IS_NO_PCS(core_ldev))
		return;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_KEEP_ALL_LANES_ACTIVE, value);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);
}
