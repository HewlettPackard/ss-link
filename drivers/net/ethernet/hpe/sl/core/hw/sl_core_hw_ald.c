// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/bitops.h>
#include <linux/ktime.h>
#include <linux/string.h>
#include <linux/delay.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_lgrp_notif.h"
#include "data/sl_core_data_lgrp.h"
#include "sl_core_link.h"
#include "sl_core_str.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_ald.h"
#include "hw/sl_core_hw_pcs.h"
#include "hw/sl_core_hw_settings.h"
#include "hw/sl_core_hw_serdes_lane.h"

#define LOG_NAME SL_CORE_HW_ALD_LOG_NAME

//FIXME: A rough estimate would be based on how long it takes to detect consecutive bad health markers plus a round
// trip link delay. In SW time this would be relatively short. I think it would always be <100us for all of our cable
// lengths. Retained from the original ALD implementation.
#define HM_RECV_HW_TIMEOUT_US     100
#define HM_RECV_HW_POLL_MIN_US    10
#define HM_RECV_HW_POLL_MAX_US    20

/* All non-hardware platforms, including NETSIM, currently use emulator timings. */
#define HM_RECV_EMU_TIMEOUT_US    1000000
#define HM_RECV_EMU_POLL_MIN_US   1000
#define HM_RECV_EMU_POLL_MAX_US   2000

/* Max number of Physical Lanes available on Tx/Rx */
#define MAX_PLS_AVAILABLE 0xF

static void sl_core_hw_ald_ready_info_read(struct sl_core_link *core_link, struct sl_link_ald_ready_info *ready_info)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, STS_PCS_LANE_DEGRADE, &data64);
	SL_CSR_GET(core_ldev, &ready_info->rx_pls_available, STS_PCS_LANE_DEGRADE_WORD0_RX_PLS_AVAILABLE, data64);
	SL_CSR_GET(core_ldev, &ready_info->lp_pls_available, STS_PCS_LANE_DEGRADE_WORD0_LP_PLS_AVAILABLE, data64);
	SL_CSR_GET(core_ldev, &ready_info->rx_fecl_health_good, STS_PCS_LANE_DEGRADE_WORD0_RX_FECL_HEALTH_GOOD,
		   data64);

	sl_core_log_dbg(core_link, LOG_NAME,
			"ready info read (rx_pls_available = %u, lp_pls_available = %u, rx_fecl_health_good = 0x%x)",
			ready_info->rx_pls_available, ready_info->lp_pls_available, ready_info->rx_fecl_health_good);
}

static int sl_core_hw_ald_rx_ready_wait(struct sl_core_link *core_link,
					struct sl_link_ald_ready_info *ready_info)
{
	struct sl_core_ldev *core_ldev;
	u32                  timeout_us;
	u32                  poll_min_us;
	u32                  poll_max_us;
	u32                  expected_rx_fecl_health_good;
	ktime_t              start_time;
	s64                  elapsed_us;

	core_ldev = core_link->core_lgrp->core_ldev;

	timeout_us  = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_TIMEOUT_US : HM_RECV_EMU_TIMEOUT_US;
	poll_min_us = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_POLL_MIN_US : HM_RECV_EMU_POLL_MIN_US;
	poll_max_us = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_POLL_MAX_US : HM_RECV_EMU_POLL_MAX_US;

	sl_core_log_dbg(core_link, LOG_NAME, "rx ready wait");

	/* ALD is only supported for unfurcated modes. */
	switch (core_link->pcs.settings.pcs_mode) {
	case SL_CORE_HW_PCS_MODE_BS_200G:
		expected_rx_fecl_health_good = 0xFF;
		break;
	case SL_CORE_HW_PCS_MODE_CK_400G:
		expected_rx_fecl_health_good = 0xFFFF;
		break;
	case SL_CORE_HW_PCS_MODE_DJ_800G:
		expected_rx_fecl_health_good = 0xFFFFFFFF;
		break;
	default:
		sl_core_log_err(core_link, LOG_NAME, "rx ready wait invalid (pcs_mode = %u) [%d]",
				core_link->pcs.settings.pcs_mode, -EINVAL);
		return -EINVAL;
	}

	elapsed_us = 0;
	start_time = ktime_get();
	while (true) {
		if (!sl_core_data_is_link_state_going_up(core_link)) {
			sl_core_log_dbg(core_link, LOG_NAME, "rx ready wait canceled");
			return -ECANCELED;
		}

		sl_core_hw_ald_ready_info_read(core_link, ready_info);

		elapsed_us = ktime_us_delta(ktime_get(), start_time);

		/* If both RX PLS is available and RX FECL health is good, we are ready and done waiting. */
		if (ready_info->rx_pls_available == MAX_PLS_AVAILABLE &&
		    ready_info->rx_fecl_health_good == expected_rx_fecl_health_good) {
			sl_core_log_dbg(core_link, LOG_NAME, "rx ready wait success (elapsed = %lld us)", elapsed_us);
			return 0;
		}
		if (elapsed_us >= timeout_us)
			break;

		usleep_range(poll_min_us, poll_max_us);
	}

	sl_core_log_err_trace(core_link, LOG_NAME,
			      "rx ready wait timeout (elapsed_us = %lld, rx_pls_available = 0x%02X, "
			      "rx_fecl_health_good = 0x%X, expected_rx_fecl_health_good = 0x%X)",
			      elapsed_us, ready_info->rx_pls_available,
			      ready_info->rx_fecl_health_good, expected_rx_fecl_health_good);

	return -ETIMEDOUT;
}

static int sl_core_hw_ald_lp_ready_wait(struct sl_core_link *core_link,
					struct sl_link_ald_ready_info *ready_info)
{
	struct sl_core_ldev *core_ldev;
	u32                  timeout_us;
	u32                  poll_min_us;
	u32                  poll_max_us;
	ktime_t              start_time;
	s64                  elapsed_us;

	core_ldev = core_link->core_lgrp->core_ldev;

	timeout_us  = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_TIMEOUT_US : HM_RECV_EMU_TIMEOUT_US;
	poll_min_us = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_POLL_MIN_US : HM_RECV_EMU_POLL_MIN_US;
	poll_max_us = SL_PLATFORM_IS_HARDWARE(core_ldev) ? HM_RECV_HW_POLL_MAX_US : HM_RECV_EMU_POLL_MAX_US;

	sl_core_log_dbg(core_link, LOG_NAME, "lp ready wait");

	elapsed_us = 0;
	start_time = ktime_get();
	while (true) {
		if (!sl_core_data_is_link_state_going_up(core_link)) {
			sl_core_log_dbg(core_link, LOG_NAME, "lp ready wait canceled");
			return -ECANCELED;
		}

		sl_core_hw_ald_ready_info_read(core_link, ready_info);

		elapsed_us = ktime_us_delta(ktime_get(), start_time);

		/* If the link partner PLS is available, we are ready and done waiting. */
		if (ready_info->lp_pls_available == MAX_PLS_AVAILABLE) {
			sl_core_log_dbg(core_link, LOG_NAME, "lp ready wait success (elapsed = %lld us)", elapsed_us);
			return 0;
		}
		if (elapsed_us >= timeout_us)
			break;

		usleep_range(poll_min_us, poll_max_us);
	}

	sl_core_log_err_trace(core_link, LOG_NAME,
			      "lp ready wait timeout (elapsed_us = %lld, lp_pls_available = 0x%X)",
			      elapsed_us, ready_info->lp_pls_available);

	return -ETIMEDOUT;
}

static void sl_core_hw_ald_rx_allow(struct sl_core_link *core_link)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;

	sl_core_log_dbg(core_link, LOG_NAME, "rx allow");

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ALLOW_AUTO_DEGRADE, 1);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);
}

static void sl_core_hw_ald_tx_allow(struct sl_core_link *core_link)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;

	sl_core_log_dbg(core_link, LOG_NAME, "tx allow");

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, 1);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);

	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);
}

static void sl_core_hw_ald_enable_overturn(struct sl_core_link *core_link)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;

	sl_core_log_dbg(core_link, LOG_NAME, "enable overturn");

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_OVERTURN);

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	/* Setting this to 0 will cause HW to set the RX_DEGRADE error flag */
	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, 0);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_PCS);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ALLOW_AUTO_DEGRADE, 0);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, 1);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, 1);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, 0);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);

	/* Clear all of the link fault flags again to ensure no degrade interrupts are set */
	sl_core_hw_intr_flgs_clr_all(core_link);

	sl_core_hw_pcs_keep_all_lanes_active_set(core_link, 0);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_OVERTURN);
}

void sl_core_hw_ald_disable(struct sl_core_link *core_link)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;

	sl_core_log_dbg(core_link, LOG_NAME, "disable");

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);

	/* Warning, this may set the RX degrade interrupt flag */
	SL_CSR_UPDATE(core_ldev, &data64, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, 0);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_PCS);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_ALLOW_AUTO_DEGRADE, 0);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_RX_PCS);

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, 0);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_TX_PCS, data64);
	SL_CSR_FLUSH_LINK(core_ldev, core_link, CFG_TX_PCS);

	/* To be safe, clear all interrupt flags. The transitioning from ENABLE_AUTO_LANE_DEGRADE above can cause the
	 * RX degrade interrupt to set.
	 */
	sl_core_hw_intr_flgs_clr_all(core_link);
}

static bool sl_core_hw_ald_is_enabled(struct sl_core_link *core_link)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	u64                  data64;
	u8                   enabled;

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
	SL_CSR_GET(core_ldev, &enabled, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "is enabled (enabled = %u)", enabled);

	return enabled;
}

static int sl_core_hw_ald_allow(struct sl_core_link *core_link,
				struct sl_link_ald_ready_info *ready_info)
{
	struct sl_core_ldev *core_ldev;
	u32                  port;
	int                  rtn;

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	sl_core_log_dbg(core_link, LOG_NAME, "allow (port = %u)", port);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY_WAIT);

	/* Order matters. Software development guide recommends checking RX readiness before LP readiness */
	rtn = sl_core_hw_ald_rx_ready_wait(core_link, ready_info);
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY_WAIT);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "allow rx ready wait failed [%d]", rtn);
		goto out;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "allow rx (rx_pls_available = 0x%02X, rx_fecl_health_good = 0x%X)",
			ready_info->rx_pls_available, ready_info->rx_fecl_health_good);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY);
	sl_core_hw_ald_rx_allow(core_link);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_LP_READY_WAIT);
	rtn = sl_core_hw_ald_lp_ready_wait(core_link, ready_info);
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_LP_READY_WAIT);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "allow lp ready wait failed [%d]", rtn);
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY);
		goto out;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "allow lp (lp_pls_available = 0x%02X)", ready_info->lp_pls_available);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_LP_READY);
	sl_core_hw_ald_tx_allow(core_link);

	return 0;

out:
	sl_core_log_err_trace(core_link, LOG_NAME, "allow failed [%d]", rtn);
	sl_core_hw_ald_enable_overturn(core_link);

	return rtn;
}

void sl_core_hw_link_ald_state_get(struct sl_core_link *core_link, u8 *ald_state)
{
	u8                   enabled;
	u8                   rx_allowed;
	u8                   tx_allowed;
	u32                  port;
	u64                  data64;
	struct sl_core_ldev *core_ldev;

	port      = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_PCS, &data64);
	SL_CSR_GET(core_ldev, &enabled, CFG_PCS_ENABLE_AUTO_LANE_DEGRADE, data64);

	if (!enabled) {
		sl_core_log_dbg(core_link, LOG_NAME, "ald state get (enabled = false)");
		*ald_state = SL_LINK_ALD_STATE_INACTIVE;
		goto out;
	}

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_GET(core_ldev, &rx_allowed, CFG_RX_PCS_ALLOW_AUTO_DEGRADE, data64);

	if (!rx_allowed) {
		sl_core_log_dbg(core_link, LOG_NAME, "ald state get (rx_allowed = false)");
		*ald_state = SL_LINK_ALD_STATE_INACTIVE;
		goto out;
	}

	SL_CSR_READ_LINK(core_ldev, core_link, CFG_TX_PCS, &data64);
	SL_CSR_GET(core_ldev, &tx_allowed, CFG_TX_PCS_ALLOW_AUTO_DEGRADE, data64);

	if (!tx_allowed) {
		*ald_state = SL_LINK_ALD_STATE_INACTIVE;
		sl_core_log_dbg(core_link, LOG_NAME, "ald state get (tx_allowed = false)");
		goto out;
	}

	*ald_state = SL_LINK_ALD_STATE_ACTIVE;

out:
	sl_core_log_dbg(core_link, LOG_NAME, "state get (ald_state = %u %s)",
			*ald_state, sl_link_ald_state_str(*ald_state));
}

void sl_core_hw_link_ald_state_is_active(struct sl_core_link *core_link, u8 *is_active)
{
	u8 ald_state;

	sl_core_hw_link_ald_state_get(core_link, &ald_state);

	*is_active = (ald_state == SL_LINK_ALD_STATE_ACTIVE);

	sl_core_log_dbg(core_link, LOG_NAME, "state is active (is_active = %u)", *is_active);
}

static void sl_core_hw_link_ald_status_read(struct sl_core_link *core_link, u64 *status)
{
	u32                  port;
	struct sl_core_ldev *core_ldev;

	core_ldev = core_link->core_lgrp->core_ldev;
	port      = core_link->core_lgrp->num;

	SL_CSR_READ_LINK(core_ldev, core_link, STS_PCS_LANE_DEGRADE, status);

	sl_core_log_dbg(core_link, LOG_NAME, "status read (status = 0x%016llX)", *status);
}

void sl_core_hw_link_ald_status_get(struct sl_core_link *core_link, struct sl_core_hw_link_ald_status *status)
{
	u64                  data64;
	struct sl_core_ldev *core_ldev;

	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_hw_link_ald_status_read(core_link, &data64);

	SL_CSR_GET(core_ldev, &status->rx_fecl_health_good, STS_PCS_LANE_DEGRADE_WORD0_RX_FECL_HEALTH_GOOD, data64);
	SL_CSR_GET(core_ldev, &status->lp_pls_available,    STS_PCS_LANE_DEGRADE_WORD0_LP_PLS_AVAILABLE,    data64);
	SL_CSR_GET(core_ldev, &status->rx_state,            STS_PCS_LANE_DEGRADE_WORD0_RX_STATE,            data64);
	SL_CSR_GET(core_ldev, &status->rx_pls_available,    STS_PCS_LANE_DEGRADE_WORD0_RX_PLS_AVAILABLE,    data64);
	SL_CSR_GET(core_ldev, &status->tx_state,            STS_PCS_LANE_DEGRADE_WORD0_TX_STATE,            data64);
	SL_CSR_GET(core_ldev, &status->tx_lane,             STS_PCS_LANE_DEGRADE_WORD0_TX_LANE,             data64);
	SL_CSR_GET(core_ldev, &status->degrading,           STS_PCS_LANE_DEGRADE_WORD0_DEGRADING,           data64);
	SL_CSR_GET(core_ldev, &status->degrade_failure,     STS_PCS_LANE_DEGRADE_WORD0_DEGRADE_FAILURE,     data64);

	sl_core_log_dbg(core_link, LOG_NAME, "status get (status = 0x%016llX)", data64);
}

void sl_core_hw_link_ald_rx_fecl_health_good_get(struct sl_core_link *core_link, u32 *rx_fecl_health_good)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, rx_fecl_health_good, STS_PCS_LANE_DEGRADE_WORD0_RX_FECL_HEALTH_GOOD, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "rx fecl health good get (rx_fecl_health_good = 0x%08X)",
			*rx_fecl_health_good);
}

void sl_core_hw_link_ald_lp_pls_available_get(struct sl_core_link *core_link, u8 *lp_pls_available)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, lp_pls_available, STS_PCS_LANE_DEGRADE_WORD0_LP_PLS_AVAILABLE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "lp pls available get (lp_pls_available = 0x%02X)",
			*lp_pls_available);
}

void sl_core_hw_link_ald_rx_state_get(struct sl_core_link *core_link, u8 *rx_state)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, rx_state, STS_PCS_LANE_DEGRADE_WORD0_RX_STATE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "rx state get (rx_state = %u %s)",
			*rx_state, sl_core_link_ald_degrade_state_str(*rx_state));
}

void sl_core_hw_link_ald_rx_pls_available_get(struct sl_core_link *core_link, u8 *rx_pls_available)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, rx_pls_available, STS_PCS_LANE_DEGRADE_WORD0_RX_PLS_AVAILABLE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "rx pls available get (rx_pls_available = 0x%02X)",
			*rx_pls_available);
}

void sl_core_hw_link_ald_tx_state_get(struct sl_core_link *core_link, u8 *tx_state)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, tx_state, STS_PCS_LANE_DEGRADE_WORD0_TX_STATE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "tx state get (tx_state = %u %s)", *tx_state, sl_core_link_ald_degrade_state_str(*tx_state));
}

void sl_core_hw_link_ald_tx_lane_get(struct sl_core_link *core_link, u8 *tx_lane)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, tx_lane, STS_PCS_LANE_DEGRADE_WORD0_TX_LANE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "tx lane get (tx_lane = %u)", *tx_lane);
}

void sl_core_hw_link_ald_degrade_failure_get(struct sl_core_link *core_link, u8 *degrade_failure)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, degrade_failure, STS_PCS_LANE_DEGRADE_WORD0_DEGRADE_FAILURE, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "degrade failure get (degrade_failure = %u)", *degrade_failure);
}

void sl_core_hw_link_ald_degrading_get(struct sl_core_link *core_link, u8 *degrading)
{
	struct sl_core_ldev *core_ldev;
	u64                  data64;

	core_ldev = core_link->core_lgrp->core_ldev;
	sl_core_hw_link_ald_status_read(core_link, &data64);
	SL_CSR_GET(core_ldev, degrading, STS_PCS_LANE_DEGRADE_WORD0_DEGRADING, data64);

	sl_core_log_dbg(core_link, LOG_NAME, "degrading get (degrading = %u)", *degrading);
}

int sl_core_hw_ald_setup(struct sl_core_link *core_link)
{
	int                       rtn;
	int                       link_up_fail_rtn;
	u32                       furcation;
	union sl_lgrp_notif_info  notif;
	struct sl_ctrl_lgrp      *ctrl_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME, "setup");

	ctrl_lgrp = sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	if (core_link->num != 0) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "setup invalid (link_num = %u)", core_link->num);
		return 0;
	}

	if (!sl_core_link_config_is_ald_enabled(core_link)) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "setup (is_enabled = false)");
		return 0;
	}

	sl_core_data_lgrp_furcation_get(core_link->core_lgrp, &furcation);
	if (furcation != SL_MEDIA_FURCATION_X1) {
		sl_core_log_dbg(core_link, LOG_NAME, "setup invalid (furcation = %u %s)",
				furcation, sl_media_furcation_str(furcation));
		return 0;
	}

	/* Auto lane degrade is enabled during PCS config and is a prerequisite to allowing ALD.
	 * RX/TX allow are not set yet, so check only the enable flag. HW may disable this
	 * flag despite being enabled in the configuration. In this case we can't continue to
	 * allow ALD. However we can still continue link up without ALD.
	 */
	if (!sl_core_hw_ald_is_enabled(core_link)) {
		sl_core_log_err(core_link, LOG_NAME, "setup ALD disabled");
		return 0;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG);

	memset(&notif, 0, sizeof(notif));
	notif.ald_ready_info.magic = SL_LINK_ALD_READY_INFO_MAGIC;
	notif.ald_ready_info.ver   = SL_LINK_ALD_READY_INFO_VER;
	notif.ald_ready_info.size  = sizeof(notif.ald_ready_info);

	/* A timeout indicates the readiness check has failed. Continue link up, but without ALD.
	 * On failure, the call will overturn the ALD hardware settings.
	 */
	rtn = sl_core_hw_ald_allow(core_link, &notif.ald_ready_info);
	if (rtn == -ETIMEDOUT) {
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG);
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_NOT_READY);
		sl_core_log_warn_trace(core_link, LOG_NAME, "setup continuing without ALD [%d]", rtn);

		rtn = sl_ctrl_lgrp_notif_enqueue(ctrl_lgrp, core_link->num, SL_LGRP_NOTIF_ALD_NOT_READY, &notif,
						 sl_core_data_link_info_map_get(core_link));
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "setup not ready notif enqueue failed [%d]", rtn);

		return 0;
	}
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "setup ald allow failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_ALD_ENABLE_MAP);
		link_up_fail_rtn = sl_core_link_up_fail(core_link);
		if (link_up_fail_rtn) {
			sl_core_log_err_trace(core_link, LOG_NAME, "link up failed [%d]", link_up_fail_rtn);
			return link_up_fail_rtn;
		}

		return rtn;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG_OK);

	return 0;
}

void sl_core_hw_ald_intr_degrade_process(struct sl_core_link *core_link)
{
	int                                    rtn;
	u32                                    slot;
	union sl_lgrp_notif_info               notif;
	struct sl_core_hw_link_ald_status      status;
	struct sl_core_link_ald_history_record record;
	struct sl_ctrl_lgrp                   *ctrl_lgrp;

	ctrl_lgrp = sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_ALD);

	memset(&notif, 0, sizeof(notif));
	memset(&status, 0, sizeof(status));

	/* TODO: Allow the lane status to stabilize before reading it. Is this necessary? */
	msleep(20);

	sl_core_hw_link_ald_status_get(core_link, &status);

	sl_core_log_dbg(core_link, LOG_NAME,
			"intr degrade process (rx_fecl_health_good = 0x%08X, lp_pls_available = 0x%02X, rx_state = %u %s, rx_pls_available = 0x%02X, tx_state = %u %s, tx_lane = 0x%02X, degrading = %u, degrade_failure = %u)",
			status.rx_fecl_health_good, status.lp_pls_available, status.rx_state, sl_core_link_ald_degrade_state_str(status.rx_state),
			status.rx_pls_available, status.tx_state, sl_core_link_ald_degrade_state_str(status.tx_state), status.tx_lane, status.degrading,
			status.degrade_failure);

	if (status.degrade_failure)
		sl_core_log_warn(core_link, LOG_NAME, "degrade failed");

	notif.ald_info.magic = SL_LINK_ALD_INFO_MAGIC;
	notif.ald_info.ver   = SL_LINK_ALD_INFO_VER;
	notif.ald_info.size  = sizeof(notif.ald_info);

	notif.ald_info.rx_available_map = status.rx_pls_available;

	rtn = sl_core_data_link_ald_tx_available_map_decode(core_link, status.tx_state, status.tx_lane,
							    &notif.ald_info.tx_available_map);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "intr degrade process tx available map decode failed [%d]", rtn);

	rtn = sl_core_data_link_ald_speed_decode(core_link, status.rx_state, &notif.ald_info.rx_link_speed_gbps);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "intr degrade process rx speed decode failed [%d]", rtn);

	rtn = sl_core_data_link_ald_speed_decode(core_link, status.tx_state, &notif.ald_info.tx_link_speed_gbps);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "intr degrade process tx speed decode failed [%d]", rtn);

	sl_core_log_dbg(core_link, LOG_NAME, "intr degrade process (tx_link_speed_gbps = %u)",
			notif.ald_info.tx_link_speed_gbps);

	sl_core_log_dbg(core_link, LOG_NAME, "intr degrade process (rx_available_map = 0x%X, tx_available_map = 0x%X, rx_link_speed_gbps = %u, tx_link_speed_gbps = %u)",
			notif.ald_info.rx_available_map, notif.ald_info.tx_available_map, notif.ald_info.rx_link_speed_gbps, notif.ald_info.tx_link_speed_gbps);

	memset(&record, 0, sizeof(record));
	record.timestamp = ktime_get_real_seconds();
	record.status    = status;
	record.notif     = notif.ald_info;
	sl_history_record_add(&core_link->ald.history, &record, &slot);

	sl_core_log_dbg(core_link, LOG_NAME, "intr degrade process history record add (slot = %u)", slot);

	sl_core_hw_serdes_ald_lanes_state_set(core_link, notif.ald_info.tx_available_map,
					      notif.ald_info.rx_available_map);

	rtn = sl_ctrl_lgrp_notif_enqueue(ctrl_lgrp, core_link->num, SL_LGRP_NOTIF_ALD, &notif, 0);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "intr degrade process notif enqueue failed [%d]", rtn);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_ALD);
}
