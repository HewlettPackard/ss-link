// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_csr.h"
#include "sl_core_mac.h"
#include "base/sl_core_log.h"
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
		      CFG_TX_MAC_SUBPORT_MAC_IDLE_DELAY, core_mac->settings.tx_idle_delay);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_PRIORITY_THRESH, core_mac->settings.tx_priority_thresh);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_CDT_THRESH_2, core_mac->settings.tx_cdt_thresh_2);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_CDT_THRESH, core_mac->settings.tx_cdt_thresh);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_MAC_CDT_INIT_VAL, core_mac->settings.tx_cdt_init_val);
	SL_CSR_UPDATE(core_ldev, &data64,
		      CFG_TX_MAC_SUBPORT_SHORT_PREAMBLE, core_mac->settings.tx_short_preamble);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT);
}
