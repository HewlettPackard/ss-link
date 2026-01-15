// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022,2023,2024,2025,2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_csr.h"
#include "sl_core_mac.h"
#include "sl_core_str.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_mac.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_mac.h"

#define LOG_NAME SL_CORE_HW_MAC_LOG_NAME

void sl_core_hw_mac_tx_config(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port      = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "tx - config (port = %d)", port);

	sl_core_data_mac_info_map_set(core_mac, SL_CORE_INFO_MAP_MAC_TX_CONFIG);

	/* need to set mac_if_credits for llr before mac is turned on */
	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_LLR_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_SUBPORT_MAC_IF_CREDITS, core_mac->settings.llr_if_credits);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_LLR_SUBPORT, data64);

	SL_CSR_READ_MAC(core_ldev, core_mac, CFG_TX_MAC, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_IEEE_IFG_ADJUSTMENT, core_mac->settings.tx_ifg_adj);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_IFG_MODE, core_mac->settings.tx_ifg_mode);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_MAC_PAD_IDLE_THRESH, core_mac->settings.tx_pad_idle_thresh);
	SL_CSR_WRITE_MAC(core_ldev, core_mac, CFG_TX_MAC, data64);

	SL_CSR_FLUSH_MAC(core_ldev, core_mac, CFG_TX_MAC);

	sl_core_hw_mac_tx_config_subport(core_mac);
}

void sl_core_hw_mac_tx_start(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "tx - start (port = %d)", port);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_SUBPORT_MAC_OPERATIONAL, 1);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT);

	sl_core_data_mac_info_map_set(core_mac, SL_CORE_INFO_MAP_MAC_TX);
}

void sl_core_hw_mac_tx_stop(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "tx - stop (port = %d)", port);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_SUBPORT_MAC_OPERATIONAL, 0);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT);

	sl_core_data_mac_info_map_clr(core_mac, SL_CORE_INFO_MAP_MAC_TX);
}

u64 sl_core_hw_mac_tx_state_get(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  mac_operational;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_TX_MAC_SUBPORT, &data64);

	SL_CSR_GET(core_ldev, &mac_operational, CFG_TX_MAC_SUBPORT_MAC_OPERATIONAL, data64);

	sl_core_log_dbg(core_mac, LOG_NAME, "tx state get (port = %d, state = %llu %s)",
		port, mac_operational, sl_core_mac_state_str(mac_operational));

	return mac_operational;
}

void sl_core_hw_mac_rx_config(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port      = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "rx - config (port = %d)", port);

	sl_core_data_mac_info_map_set(core_mac, SL_CORE_INFO_MAP_MAC_RX_CONFIG);

	SL_CSR_READ_MAC(core_ldev, core_mac, CFG_RX_MAC, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_MAC_FLIT_PACKING_CNT, core_mac->settings.rx_flit_packing_cnt);
	SL_CSR_WRITE_MAC(core_ldev, core_mac, CFG_RX_MAC, data64);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_MAC_SUBPORT_SHORT_PREAMBLE, core_mac->settings.rx_short_preamble);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT);
}

void sl_core_hw_mac_rx_start(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "rx - start (port = %d)", port);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_MAC_SUBPORT_MAC_OPERATIONAL, 1);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT);

	sl_core_data_mac_info_map_set(core_mac, SL_CORE_INFO_MAP_MAC_RX);
}

void sl_core_hw_mac_rx_stop(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  preamble;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	sl_core_log_dbg(core_mac, LOG_NAME, "rx - stop (port = %d)", port);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, &data64);
	SL_CSR_GET(core_ldev, &preamble, CFG_RX_MAC_SUBPORT_SHORT_PREAMBLE, data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_MAC_SUBPORT_SHORT_PREAMBLE, 1 ^ preamble);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, data64);

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_MAC_SUBPORT_MAC_OPERATIONAL, 0);
	SL_CSR_WRITE_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, data64);

	SL_CSR_FLUSH_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT);

	sl_core_data_mac_info_map_clr(core_mac, SL_CORE_INFO_MAP_MAC_RX);
}

u64 sl_core_hw_mac_rx_state_get(struct sl_core_mac *core_mac)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  mac_operational;

	port = core_mac->core_lgrp->num;
	core_ldev = core_mac->core_lgrp->core_ldev;

	SL_CSR_READ_MAC_NUM(core_ldev, core_mac, CFG_RX_MAC_SUBPORT, &data64);

	SL_CSR_GET(core_ldev, &mac_operational, CFG_RX_MAC_SUBPORT_MAC_OPERATIONAL, data64);

	sl_core_log_dbg(core_mac, LOG_NAME, "rx state get (port = %d, state = %llu %s)",
		port, mac_operational, sl_core_mac_state_str(mac_operational));

	return mac_operational;
}
