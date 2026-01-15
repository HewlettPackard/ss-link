// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/delay.h>

#include "sl_csr.h"
#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "sl_media_lgrp.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_ldev.h"
#include "data/sl_core_data_lgrp.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_pcs.h"

#define LOG_NAME SL_CORE_HW_PCS_LOG_NAME

void sl_core_hw_pcs_config(struct sl_core_link *core_link)
{
	u64                  data64;
	u64                  lanes;
	u32                  port;
	struct sl_core_ldev *core_ldev;
	struct sl_core_mac  *core_mac;

	port      = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;
	core_mac  = sl_core_mac_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num, core_link->num);

	sl_core_log_dbg(core_link, LOG_NAME, "config (port = %u)", port);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_TIMESTAMP_SHIFT, 0);
	if (sl_core_link_config_is_enable_ald_set(core_link))
		SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, 1);
	else
		SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_PCS_MODE, core_link->pcs.settings.pcs_mode);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_PCS, data64);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_GENERAL, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_GENERAL_CLOCK_PERIOD_PS, core_link->pcs.settings.clock_period);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_GENERAL, data64);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_RS_MODE, core_link->pcs.settings.rs_mode);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_LOCK, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_CTL_OS, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_RX_SM, 1);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, data64);

	if (SL_PLATFORM_IS_SS3(core_ldev)) {
		sl_core_mac_read64(core_mac, SS3_PORT_PML_CFG_RX_MAC_SUBPORT(core_mac->num), &data64);
		data64 = SS3_PORT_PML_CFG_RX_MAC_SUBPORT_ENABLE_CTL_OS_UPDATE(data64, 0);
		sl_core_mac_write64(core_mac, SS3_PORT_PML_CFG_RX_MAC_SUBPORT(core_mac->num), data64);
	}

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_TX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_SUBPORT_GEARBOX_CREDITS,
		      core_link->pcs.settings.tx_gearbox_credits);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_SUBPORT_ENABLE_CTL_OS, 0);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_TX_PCS_SUBPORT, data64);

	if (SL_PLATFORM_IS_SS3(core_ldev)) {
		sl_core_mac_read64(core_mac, SS3_PORT_PML_CFG_TX_MAC_SUBPORT(core_mac->num), &data64);
		data64 = SS3_PORT_PML_CFG_TX_MAC_SUBPORT_ENABLE_CTL_OS_UPDATE(data64, 0);
		sl_core_mac_write64(core_mac, SS3_PORT_PML_CFG_TX_MAC_SUBPORT(core_mac->num), data64);
	}

	SL_CSR_READ_LINK(core_ldev,  core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_CDC_READY_LEVEL, core_link->pcs.settings.tx_cdc_ready_level);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_EN_PK_BW_LIMITER, core_link->pcs.settings.tx_en_pk_bw_limiter);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_EN_PK_BW_LIMITER, core_link->pcs.settings.tx_en_pk_bw_limiter);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_CDC_READY_LEVEL, core_link->pcs.settings.tx_cdc_ready_level);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);

	if (sl_core_link_config_is_enable_ald_set(core_link))
		sl_core_hw_pcs_keep_all_lanes_active_set(core_link, 1);
	else
		sl_core_hw_pcs_keep_all_lanes_active_set(core_link, 0);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_CW_GAP_544, core_link->pcs.settings.cw_gap);
	if (sl_core_link_config_is_enable_ald_set(core_link)) {
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, 0);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, 0);
	} else {
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, 1);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, 1);
	}
	SL_CSR_GET(core_ldev, &lanes, CFG_RX_PCS_ACTIVE_LANES, data64);
	lanes &= ~core_link->pcs.settings.rx_active_lanes;
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ACTIVE_LANES, lanes);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	/* need to set mac_tx_pcs_credits before pcs is enabled */
	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_TX_MAC_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_MAC_SUBPORT_PCS_CREDITS, core_link->pcs.settings.mac_tx_credits);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_TX_MAC_SUBPORT, data64);

	sl_core_hw_pcs_config_swizzles(core_link);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);
}

/* Timeout for Health Markers. We'll surely receive health markers in 100 us, if any */
#define HM_RECV_TIMEOUT_US 100

/* Max number of Physical Lanes available on Tx/Rx */
#define MAX_PLS_AVAILABLE 0xF

int sl_core_hw_pcs_enable_auto_lane_degrade(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;
	unsigned long        timeout;
	int                  err;
	u64                  ald_enable;
	u64                  pls_available;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "enable ald (port = %u)", port);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
	SL_CSR_GET(core_ldev, &ald_enable, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, data64);
	if (ald_enable) {
		timeout = jiffies + usecs_to_jiffies(HM_RECV_TIMEOUT_US);
		do {
			SL_CSR_READ_LINK(core_ldev, core_link, STS_PCS_LANE_DEGRADE, &data64);
			if (time_after(jiffies, timeout)) {
				sl_core_log_err_trace(core_link, LOG_NAME, "enable ald timeout for rx pls available");
				err = -ETIMEDOUT;
				goto out;
			}
			SL_CSR_GET(core_ldev, &pls_available, STS_PCS_LANE_DEGRADE_WORD0_RX_PLS_AVAILABLE, data64);
		} while (pls_available != MAX_PLS_AVAILABLE);

		timeout = jiffies + usecs_to_jiffies(HM_RECV_TIMEOUT_US);
		do {
			SL_CSR_READ_LINK(core_ldev, core_link, STS_PCS_LANE_DEGRADE, &data64);
			if (time_after(jiffies, timeout)) {
				sl_core_log_err_trace(core_link, LOG_NAME, "enable ald timeout for lp pls available");
				err = -ETIMEDOUT;
				goto out;
			}
			SL_CSR_GET(core_ldev, &pls_available, STS_PCS_LANE_DEGRADE_WORD0_LP_PLS_AVAILABLE, data64);
		} while (pls_available != MAX_PLS_AVAILABLE);

		/*
		 * enable RX degrade before TX degrade
		 */
		SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ALLOW_AUTO_DEGRADE, 1);
		SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

		SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, 1);
		SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);

		SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);

		sl_core_log_dbg(core_link, LOG_NAME, "enable ald success");
	}

out:
	if (err) {
		sl_core_log_err_trace(core_link, LOG_NAME, "enable ald failed");

		SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, 0);
		SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_PCS, data64);

		SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, 1);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, 1);
		SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

		SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);

		sl_core_hw_pcs_keep_all_lanes_active_set(core_link, 0);
	}

	return err;
}

void sl_core_hw_pcs_config_swizzles(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;
	u8                   lane_num;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "config swizzles (port = %u)", port);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	for (lane_num = 0; lane_num < SL_MAX_LANES; ++lane_num) {
		switch (core_link->core_lgrp->serdes.dt.lane_info[lane_num].rx_source) {
		case 3:
			SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_LANE_3_SOURCE, lane_num);
			break;
		case 2:
			SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_LANE_2_SOURCE, lane_num);
			break;
		case 1:
			SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_LANE_1_SOURCE, lane_num);
			break;
		case 0:
			SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_LANE_0_SOURCE, lane_num);
			break;
		}
	}
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_LANE_3_SOURCE,
		      core_link->core_lgrp->serdes.dt.lane_info[3].tx_source);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_LANE_2_SOURCE,
		      core_link->core_lgrp->serdes.dt.lane_info[2].tx_source);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_LANE_1_SOURCE,
		      core_link->core_lgrp->serdes.dt.lane_info[1].tx_source);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_LANE_0_SOURCE,
		      core_link->core_lgrp->serdes.dt.lane_info[0].tx_source);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);
}

void sl_core_hw_pcs_tx_start(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "tx start (port = %u)", port);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_SUBPORT_PCS_ENABLE, 1);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT, data64);

	SL_CSR_FLUSH_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT);
}

void sl_core_hw_pcs_rx_start(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;
	u64                  lanes;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME,
		"rx start (port = %u, active_lanes = 0x%X)",
		port, core_link->pcs.settings.rx_active_lanes);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_LOCK, 1);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, data64);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_GET(core_ldev, &lanes, CFG_RX_PCS_ACTIVE_LANES, data64);
	lanes |= core_link->pcs.settings.rx_active_lanes;
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ACTIVE_LANES, lanes);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);
}

void sl_core_hw_pcs_stop(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;
	u64                  lanes;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME,
		"stop (port = %u, active_lanes = 0x%X)",
		port, core_link->pcs.settings.rx_active_lanes);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_GET(core_ldev, &lanes, CFG_RX_PCS_ACTIVE_LANES, data64);
	lanes &= ~core_link->pcs.settings.rx_active_lanes;
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ACTIVE_LANES, lanes);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);

	msleep(20);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_SUBPORT_PCS_ENABLE, 0);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT, data64);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_LOCK, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_RX_SM, 0);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, data64);

	SL_CSR_FLUSH_LINK_NUM(core_ldev, core_link, CFG_PCS_SUBPORT);
}

void sl_core_hw_pcs_toggle_lock(struct sl_core_link *core_link)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "toggle lock (port = %u)", port);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_LOCK, 0);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, data64);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_SUBPORT_ENABLE_LOCK, 1);
	SL_CSR_WRITE_LINK_NUM(core_ldev, core_link, CFG_RX_PCS_SUBPORT, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);
}

bool sl_core_hw_pcs_is_pml_rec_success(struct sl_core_link *core_link)
{
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  locked;
	u64                  aligned;
	u64                  fault;
	u64                  local_fault;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	SL_CSR_READ_LINK(core_ldev, core_link, STS_RX_PCS_AM_LOCK, &data64);
	SL_CSR_GET(core_ldev, &locked, STS_RX_PCS_AM_LOCK_AM_LOCK, data64);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, STS_RX_PCS_SUBPORT, &data64);
	SL_CSR_GET(core_ldev, &aligned, STS_RX_PCS_SUBPORT_ALIGN_STATUS, data64);
	SL_CSR_GET(core_ldev, &fault, STS_RX_PCS_SUBPORT_FAULT, data64);
	SL_CSR_GET(core_ldev, &local_fault, STS_RX_PCS_SUBPORT_LOCAL_FAULT, data64);

	sl_core_log_dbg(core_link, LOG_NAME,
			"is pml rec success (port = %u, aligned = %s, locked = %s, fault = %s, local_fault = %s)",
			port, (aligned) ? "yes" : "no",
			(locked == core_link->pcs.settings.rx_am_lock_lanes) ? "yes" : "no",
			(fault) ? "yes" : "no", (local_fault) ? "yes" : "no");

	return (aligned && (locked == core_link->pcs.settings.rx_am_lock_lanes) && !fault && !local_fault);
}

bool sl_core_hw_pcs_is_ok(struct sl_core_link *core_link)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;
	u64                  data64;
	u64                  aligned;
	u64                  fault;
	u64                  local_fault;
	u64                  hi_ser;
	bool                 pcs_is_ok;

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_CHECK);

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "pcs is ok (port = %u)", port);

	SL_CSR_READ_LINK_NUM(core_ldev, core_link, STS_RX_PCS_SUBPORT, &data64);

	SL_CSR_GET(core_ldev, &aligned,     STS_RX_PCS_SUBPORT_ALIGN_STATUS, data64);
	SL_CSR_GET(core_ldev, &fault,       STS_RX_PCS_SUBPORT_FAULT,        data64);
	SL_CSR_GET(core_ldev, &local_fault, STS_RX_PCS_SUBPORT_LOCAL_FAULT,  data64);
	SL_CSR_GET(core_ldev, &hi_ser,      STS_RX_PCS_SUBPORT_HI_SER,       data64);

	pcs_is_ok = (aligned && !fault && !local_fault && !hi_ser);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_PCS_CHECK);

	if (pcs_is_ok)
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_OK);
	else
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_PCS_OK);

	return pcs_is_ok;
}
