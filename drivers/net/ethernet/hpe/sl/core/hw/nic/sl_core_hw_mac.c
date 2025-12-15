// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "base/sl_core_log.h"
#include "sl_core_mac.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_mac.h"

#define LOG_NAME SL_CORE_HW_MAC_LOG_NAME

void sl_core_hw_mac_tx_config_subport(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "tx config subport (port = %d)", port);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_CDT_THRESH, core_mac->settings.tx_cdt_thresh);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_CDT_INIT_VAL, core_mac->settings.tx_cdt_init_val);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_SHORT_PREAMBLE, core_mac->settings.tx_short_preamble);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT);
}
