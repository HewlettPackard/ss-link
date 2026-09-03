// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/ktime.h>

#include "sl_platform.h"
#include "sl_common.h"
#include "sl_csr.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_link_priv.h"
#include "sl_ctrl_link_counters.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_lgrp_notif.h"
#include "sl_core_link.h"
#include "sl_core_str.h"
#include "sl_media_jack.h"
#include "sl_media_lgrp.h"
#include "base/sl_core_work_link.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_lgrp.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_link.h"
#include "hw/sl_core_hw_mac.h"
#include "hw/sl_core_hw_llr.h"
#include "hw/sl_core_hw_an.h"
#include "hw/sl_core_hw_an_up.h"
#include "hw/sl_core_hw_serdes_link.h"
#include "hw/sl_core_hw_serdes_lane.h"
#include "hw/sl_core_hw_settings.h"
#include "hw/sl_core_hw_pcs.h"
#include "hw/sl_core_hw_fec.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_reset.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_link_counters.h"
#include "sl_ctrl_mac.h"
#include "sl_ctrl_llr.h"

#define LOG_NAME SL_CORE_HW_LINK_LOG_NAME

static void sl_core_hw_link_off(struct sl_core_link *core_link)
{
	struct sl_core_mac    *core_mac;
	struct sl_core_llr    *core_llr;
	u64                   rx_state;
	u64                   tx_state;
	struct sl_media_lgrp *media_lgrp;
	u8 		      temperature_state;
	int 		      rtn;
	u8                    ldev_num;
	u8                    lgrp_num;
	u8                    link_num;
	struct sl_ctrl_mac   *ctrl_mac;
	struct sl_ctrl_llr   *ctrl_llr;

	sl_core_log_dbg(core_link, LOG_NAME, "link off");

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;
	link_num = core_link->num;

	ctrl_mac = sl_ctrl_mac_get_ref(ldev_num, lgrp_num, link_num);
	if (!ctrl_mac)
		sl_ctrl_log_warn_trace(NULL, LOG_NAME, "link off NULL mac");

	ctrl_llr = sl_ctrl_llr_get_ref(ldev_num, lgrp_num, link_num);
	if (!ctrl_llr)
		sl_ctrl_log_warn_trace(NULL, LOG_NAME, "link off NULL llr");

	core_mac   = ctrl_mac ? sl_core_mac_get(ldev_num, lgrp_num, link_num) : NULL;
	core_llr   = ctrl_llr ? sl_core_llr_get(ldev_num, lgrp_num, link_num) : NULL;
	media_lgrp = sl_media_lgrp_get(ldev_num, lgrp_num);

	if (core_llr)
		sl_core_llr_stop(ldev_num, lgrp_num, link_num);

	msleep(100);

	if (core_mac) {
		rx_state = sl_core_hw_mac_rx_state_get(core_mac);
		tx_state = sl_core_hw_mac_tx_state_get(core_mac);
		/* stop TX mac before PCS so we don't lock up PCS */
		sl_core_hw_mac_tx_stop(core_mac);
	}

	sl_core_hw_pcs_stop(core_link);

	if (core_mac)
		sl_core_hw_mac_rx_stop(core_mac);

	sl_core_hw_serdes_link_down(core_link);

	rtn = sl_media_jack_cable_temp_state_get(media_lgrp->media_jack, &temperature_state);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "link off cable_temp_state_get failed [%d]", rtn);

	if (temperature_state == SL_MEDIA_JACK_TEMP_STATE_HOT) {
		rtn = sl_media_jack_cable_power_low_set(ldev_num, lgrp_num);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "link off cable_power_low_set failed [%d]", rtn);
	}

	/* resetting the link resets the LLR which is needed to reset ordered sets */
	sl_core_hw_reset_link(core_link);

	if (core_mac) {
		if (tx_state == SL_CORE_MAC_STATE_ON)
			sl_core_hw_mac_tx_start(core_mac);
		if (rx_state == SL_CORE_MAC_STATE_ON)
			sl_core_hw_mac_rx_start(core_mac);
	}

	if (ctrl_llr)
		sl_ctrl_llr_put_ref(ctrl_llr);

	if (ctrl_mac)
		sl_ctrl_mac_put_ref(ctrl_mac);
}

static void sl_core_hw_link_high_ser_intr_work_priv(struct sl_core_link *core_link)
{
	u32 link_state;

	sl_core_log_dbg(core_link, LOG_NAME, "high SER intr work priv");

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_HIGH_SER);
	sl_core_data_link_high_ser_time_set(core_link);

	sl_core_log_warn_trace(core_link, LOG_NAME, "high symbol error ratio occurred");

	while (sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER) == -EALREADY) {
		sl_core_data_link_state_get(core_link, &link_state);
		switch (link_state) {
		case SL_CORE_LINK_STATE_GOING_DOWN:
		case SL_CORE_LINK_STATE_CANCELING:
		case SL_CORE_LINK_STATE_TIMEOUT:
			sl_core_log_err(core_link, LOG_NAME,
					"high SER intr work priv invalid state (state = %u %s)",
					link_state, sl_core_link_state_str(link_state));
			return;
		default:
			sl_core_log_dbg(core_link, LOG_NAME,
					"high SER intr work priv clearing flags (state = %u %s)",
					link_state, sl_core_link_state_str(link_state));
			usleep_range(10000, 12000);
			sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
			continue;
		}
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_HIGH_SER);
}

void sl_core_hw_link_up_callback(struct sl_core_link *core_link, struct sl_core_link_up_info *core_link_up_info)
{
	int rtn;

	sl_core_log_dbg(core_link, LOG_NAME, "up callback (callback = 0x%p, state = %d %s)",
			core_link->link.callbacks.up, core_link_up_info->state,
			sl_core_link_state_str(core_link_up_info->state));

	rtn = core_link->link.callbacks.up(core_link->link.tags.up, core_link_up_info);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME, "up callback failed [%d]", rtn);
}

static void sl_core_hw_link_down_callback(struct sl_core_link *core_link)
{
	int rtn;
	u64 info_map;
	u64 down_cause_map;
	u32 state;

	sl_core_log_dbg(core_link, LOG_NAME,
			"down callback (callback = 0x%p)", core_link->link.callbacks.down);

	spin_lock(&core_link->link.state_lock);
	state = core_link->link.state;
	spin_unlock(&core_link->link.state_lock);

	spin_lock(&core_link->link.data_lock);
	down_cause_map = core_link->link.last_down_cause_map[core_link->link.last_down_entry_num];
	info_map       = core_link->info_map;
	spin_unlock(&core_link->link.data_lock);

	rtn = core_link->link.callbacks.down(core_link->link.tags.down, state, down_cause_map, info_map);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME, "down callback failed [%d]", rtn);
}

static void sl_core_hw_link_up_no_pcs(struct sl_core_link *core_link)
{
	struct sl_core_link_up_info link_up_info;

	sl_core_log_dbg(core_link, LOG_NAME, "up no pcs (link = 0x%p)", core_link);

	sl_core_data_link_settings(core_link);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_UP);
	sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NONE);

	spin_lock(&core_link->link.data_lock);

	set_bit(SL_CORE_INFO_MAP_MEDIA_OK,  (unsigned long *)&core_link->info_map);
	set_bit(SL_CORE_INFO_MAP_SERDES_OK, (unsigned long *)&core_link->info_map);
	set_bit(SL_CORE_INFO_MAP_FEC_OK,    (unsigned long *)&core_link->info_map);
	set_bit(SL_CORE_INFO_MAP_PCS_OK,    (unsigned long *)&core_link->info_map);
	set_bit(SL_CORE_INFO_MAP_LINK_UP,   (unsigned long *)&core_link->info_map);

	link_up_info.info_map = core_link->info_map;
	link_up_info.speed    = core_link->pcs.settings.speed;
	link_up_info.fec_mode = core_link->fec.settings.mode;
	link_up_info.fec_type = core_link->fec.settings.type;

	spin_unlock(&core_link->link.data_lock);

	sl_core_data_link_state_get(core_link, &link_up_info.state);
	link_up_info.cause_map = sl_core_data_link_last_up_fail_cause_map_get(core_link);

	sl_core_hw_link_up_callback(core_link, &link_up_info);
}

static int sl_core_hw_link_media_check(struct sl_core_link *core_link)
{
	struct sl_media_lgrp *media_lgrp;
	int                   rtn;

	sl_core_log_dbg(core_link, LOG_NAME, "media check (link = 0x%p)", core_link);

	if (SL_PLATFORM_IS_NO_PCS(core_link->core_lgrp->core_ldev)) {
		sl_core_hw_link_up_no_pcs(core_link);
		return 0;
	}

	if (is_flag_set(sl_core_data_lgrp_config_flags_get(core_link->core_lgrp),
			SL_LGRP_CONFIG_OPT_LOOPBACK_SERDES_ENABLE)) {
		sl_core_log_dbg(core_link, LOG_NAME, "media check skipping loopback serdes set");
		return 0;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_MEDIA_CHECK);

	media_lgrp = sl_media_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	if (sl_media_lgrp_is_cable_unsupported(media_lgrp) &&
	    !sl_core_link_policy_is_use_unsupported_cable_set(core_link)) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "media check cable unsupported and override not set");
		/* no LINK_UP timer end needed here */
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "media check link_up_fail failed [%d]", rtn);
		rtn = -EINVAL;
		goto out;
	}

	if (media_lgrp->media_jack->is_supported_ss200_cable &&
		!sl_core_link_policy_is_use_supported_ss200_cable_set(core_link)) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "media check cable supported ss200 and override not set");
		/* no LINK_UP timer end needed here */
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_SS200_CABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "media check link_up_fail failed [%d]", rtn);
		rtn = -EINVAL;
		goto out;
	}

	if (sl_media_lgrp_media_has_error(media_lgrp) &&
		!sl_core_link_policy_is_ignore_media_errors_set(core_link) &&
		!media_lgrp->media_jack->is_supported_ss200_cable) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "media check error and override not set");
		/* no LINK_UP timer end needed here */
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_MEDIA_ERROR_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "media check link_up_fail failed [%d]", rtn);
		rtn = -EINVAL;
		goto out;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_MEDIA_OK);
	rtn = 0;

out:
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_MEDIA_CHECK);

	return rtn;
}

void sl_core_hw_link_up_cmd(struct sl_core_link *core_link,
			    sl_core_link_up_callback_t callback, void *tag)
{
	int rtn;

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);

	sl_core_data_link_high_ser_time_clr(core_link);
	sl_core_data_link_llr_max_starvation_time_clr(core_link);
	sl_core_data_link_llr_starved_time_clr(core_link);

	sl_core_data_link_is_last_down_new_set(core_link, true);
	sl_core_data_link_is_last_up_fail_new_set(core_link, true);

	sl_core_log_dbg(core_link, LOG_NAME,
			"up cmd (link = 0x%p, callback = 0x%p, flags = 0x%X)",
			core_link, callback, core_link->config.flags);

	core_link->link.tags.up      = tag;
	core_link->link.callbacks.up = callback;

	rtn = sl_core_hw_link_media_check(core_link);
	if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up cmd link_media_check failed [%d]", rtn);
		return;
	}

	sl_core_link_ccw_warn_limit_crossed_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num,
						core_link->num, false);
	sl_core_link_ucw_warn_limit_crossed_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num,
						core_link->num, false);

	/* clear link caps */
	memset(core_link->core_lgrp->link_caps, 0, sizeof(core_link->core_lgrp->link_caps));

	/* FIXME: hack to stop the timer to avoid a second begin crash */
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);

	if (is_flag_set(core_link->config.flags, SL_LINK_CONFIG_OPT_AUTONEG_ENABLE))
		queue_work(core_link->core_lgrp->core_ldev->workqueue, &core_link->work[SL_CORE_WORK_LINK_AN_UP_START]);
	else
		queue_work(core_link->core_lgrp->core_ldev->workqueue, &core_link->work[SL_CORE_WORK_LINK_UP_START]);
}

static int sl_core_hw_link_up_start_active_cable(struct sl_core_link *core_link)
{
	int rtn;
	u8  ldev_num;
	u8  lgrp_num;
	u8  cable_state;

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;

	sl_core_log_dbg(core_link, LOG_NAME, "up start active cable");

	cable_state = SL_MEDIA_CABLE_STATE_INVALID;
	rtn = sl_media_jack_cable_state_get(ldev_num, lgrp_num, &cable_state);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up start active cable cable_state_get failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up start active cable link_up_fail failed [%d]", rtn);
		return rtn;
	}

	switch (cable_state) {
	case SL_MEDIA_CABLE_STATE_LOW_PWR:
		sl_core_log_dbg(core_link, LOG_NAME,
				"up start active cable power high set (cable_state = %u %s)",
				cable_state, sl_media_jack_cable_state_str(cable_state));
		rtn = sl_media_jack_cable_power_high_set(ldev_num, lgrp_num);
		if (rtn) {
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up start active cable high power set failed [%d]", rtn);
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY_MAP);
			rtn = sl_core_link_up_fail(core_link);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME,
						       "up start active cable link_up_fail failed [%d]", rtn);
			return rtn;
		}

		return 0;
	case SL_MEDIA_CABLE_STATE_PWR_UP:
	case SL_MEDIA_CABLE_STATE_PWR_DN:
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up start active cable power transition (cable_state = %u %s)",
				      cable_state, sl_media_jack_cable_state_str(cable_state));
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up start active cable link_up_fail failed [%d]", rtn);
		return -EBUSY;
	case SL_MEDIA_CABLE_STATE_READY:
		sl_core_log_dbg(core_link, LOG_NAME, "up start active cable already ready - high power");
		return 0;
	case SL_MEDIA_CABLE_STATE_FAULT:
		sl_core_log_err_trace(core_link, LOG_NAME, "up start active cable fault");
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up start active cable link_up_fail failed [%d]", rtn);
		return -EIO;
	case SL_MEDIA_CABLE_STATE_INVALID:
	default:
		sl_core_log_err(core_link, LOG_NAME,
				"up start active cable invalid state (cable_state = %u %s)",
				cable_state, sl_media_jack_cable_state_str(cable_state));
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn(core_link, LOG_NAME,
					 "up start active cable link_up_fail failed [%d]", rtn);
		return -EBADRQC;
	}
}

void sl_core_hw_link_up_start_work(struct work_struct *work)
{
	int                  rtn;
	struct sl_core_link *core_link;
	u32                  link_state;
	u8                   ldev_num;
	u8                   lgrp_num;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_START]);

	sl_core_log_dbg(core_link, LOG_NAME, "up start work (link = 0x%p)", core_link);

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up start work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		/* no LINK_UP timer end needed here */
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up start work link_up_fail failed [%d]", rtn);
		return;
	}

	if ((!core_link->config.fec_up_settle_wait_ms && core_link->config.fec_up_check_wait_ms) ||
	    (core_link->config.fec_up_settle_wait_ms && !core_link->config.fec_up_check_wait_ms)) {
		sl_core_log_err(core_link, LOG_NAME, "fec up invalid (settle_wait = %ums, check_wait = %ums)",
				core_link->config.fec_up_settle_wait_ms, core_link->config.fec_up_check_wait_ms);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_FEC_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up start work link up fail failed [%d]", rtn);
		return;
	}

	spin_lock(&core_link->data_lock);
	spin_lock(&core_link->core_lgrp->data_lock);
	core_link->core_lgrp->link_caps[core_link->num].tech_map  = core_link->core_lgrp->config.tech_map;
	core_link->core_lgrp->link_caps[core_link->num].fec_map   = core_link->core_lgrp->config.fec_map;
	core_link->core_lgrp->link_caps[core_link->num].pause_map = core_link->config.pause_map;
	core_link->core_lgrp->link_caps[core_link->num].hpe_map   = core_link->config.hpe_map;
	spin_unlock(&core_link->core_lgrp->data_lock);
	spin_unlock(&core_link->data_lock);

	rtn = sl_core_data_link_settings(core_link);
	if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up start data_link_settings failed [%d]", rtn);
		/* no LINK_UP timer end needed here */
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up start work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_data_link_timeouts(core_link);

	sl_core_timer_link_begin(core_link, SL_CORE_TIMER_LINK_UP);

	sl_core_hw_link_off(core_link);

	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up start work link up disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up start work link high SER disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up start work link llr max starvation disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up start work link llr starved disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up start work link fault disable failed [%d]", rtn);

	/* clear faults here to see if faults happen during up */
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_FAULT);

	if (sl_media_lgrp_media_type_is_active(ldev_num, lgrp_num)) {
		rtn = sl_core_hw_link_up_start_active_cable(core_link);
		if (rtn) {
			sl_core_log_err_trace(core_link, LOG_NAME, "up start work active cable failed [%d]", rtn);
			sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
			/* start active cable will set the cause map */
			rtn = sl_core_link_up_fail(core_link);
			if (rtn)
				sl_core_log_err_trace(core_link, LOG_NAME,
						      "up start work link_up_fail failed [%d]", rtn);
			return;
		}
	}

	queue_work(core_link->core_lgrp->core_ldev->workqueue, &core_link->work[SL_CORE_WORK_LINK_UP]);
}

void sl_core_hw_link_up_after_an_start(struct sl_core_link *core_link)
{
	int rtn;
	u32 link_state;

	sl_core_log_dbg(core_link, LOG_NAME, "up after an start (link = 0x%p)", core_link);

	spin_lock(&core_link->link.state_lock);
	link_state = core_link->link.state;
	switch (link_state) {
	case SL_CORE_LINK_STATE_AN:
		core_link->link.state = SL_CORE_LINK_STATE_GOING_UP;
		sl_core_log_dbg(core_link, LOG_NAME, "up after an start going up");
		spin_unlock(&core_link->link.state_lock);
		break;
	case SL_CORE_LINK_STATE_CANCELING:
		sl_core_log_dbg(core_link, LOG_NAME, "up after an start canceled");
		spin_unlock(&core_link->link.state_lock);
		return;
	case SL_CORE_LINK_STATE_TIMEOUT:
		sl_core_log_dbg(core_link, LOG_NAME, "up after an start timeout");
		spin_unlock(&core_link->link.state_lock);
		return;
	default:
		sl_core_log_err(core_link, LOG_NAME,
				"up after an start invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		spin_unlock(&core_link->link.state_lock);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up after an start link_up_fail failed [%d]", rtn);
		return;
	};

	rtn = sl_core_data_link_settings(core_link);
	if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up after an start data_link_settings failed [%d]", rtn);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up after an start link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_data_link_timeouts(core_link);

	sl_core_hw_link_off(core_link);

	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up after an start link up disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up after an start link high SER disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up after an start link llr max starvation disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up after an start link llr starved disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up after an start link fault disable failed [%d]", rtn);

	/* clear faults here to see if faults happen during up */
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_FAULT);

	queue_work(core_link->core_lgrp->core_ldev->workqueue, &core_link->work[SL_CORE_WORK_LINK_UP]);
}

static int sl_core_hw_link_loopback_config_check(struct sl_core_link *core_link, u32 lgrp_options)
{
	int rtn;
	u32 lgrp_furcation;

	if (hweight_long(lgrp_options & SL_LGRP_CONFIG_OPT_LOOPBACK_MASK) > 1) {
		sl_core_log_err_trace(core_link, LOG_NAME, "invalid loopback config (lgrp_options = 0x%X)",
				      lgrp_options);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_MAP);
		return -EOPNOTSUPP;
	}

	rtn = sl_core_data_lgrp_furcation_get(core_link->core_lgrp, &lgrp_furcation);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "lgrp_furcation_get failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_MAP);
		return -EOPNOTSUPP;
	}

	if (lgrp_furcation != SL_MEDIA_FURCATION_X1) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "loopback config check failed - furcation not supported (lgrp_furcation = %u %s)",
				      lgrp_furcation, sl_lgrp_furcation_str(lgrp_furcation));
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_MAP);
		return -EOPNOTSUPP;
	}

	return 0;
}

static int sl_core_hw_link_loopback_config(struct sl_core_link *core_link)
{
	int rtn;
	u8  ldev_num;
	u8  lgrp_num;
	u8  link_num;
	u32 lgrp_flags;
	u8  loopback_caps;

	sl_core_log_dbg(core_link, LOG_NAME, "loopback config (link = 0x%p)", core_link);

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;
	link_num = core_link->num;

	lgrp_flags = sl_core_data_lgrp_config_flags_get(core_link->core_lgrp);

	sl_core_log_dbg(core_link, LOG_NAME,
			"loopback config (loopback_host_enabled = %d, loopback_media_enabled = %d)",
			is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_HOST_ENABLE),
			is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE));

	rtn = sl_media_lgrp_loopback_caps_get(ldev_num, lgrp_num, &loopback_caps);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback_caps_get failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP);
		return -EOPNOTSUPP;
	}

	if (!sl_media_lgrp_media_type_is_active(ldev_num, lgrp_num)) {
		if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE)) {
			sl_core_log_err_trace(core_link, LOG_NAME, "loopback media set on non-active media");
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP);
			return -EOPNOTSUPP;
		}

		if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_HOST_ENABLE)) {
			sl_core_log_err_trace(core_link, LOG_NAME, "loopback host set on non-active media");
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP);
			return -EOPNOTSUPP;
		}

		sl_core_log_dbg(core_link, LOG_NAME, "non-active media and no loopback set (lgrp_flags = 0x%x)",
				lgrp_flags);
		return 0;
	}

	/* Nothing to do if the cable doesn't support loopback and we aren't trying to use it. */
	if (!(loopback_caps & SL_MEDIA_JACK_LOOPBACK_CAPS_MAP) &&
	    !(lgrp_flags & SL_LGRP_CONFIG_OPT_TRANSCEIVER_LOOPBACK_MASK)) {
		sl_core_log_dbg(core_link, LOG_NAME,
				"loopback no support and no request (loopback_caps = 0x%x, lgrp_flags = 0x%x)",
				loopback_caps, lgrp_flags);
		return 0;
	}

	rtn = sl_core_hw_link_loopback_config_check(core_link, lgrp_flags);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback_config_check failed [%d]", rtn);
		/* loopback config check will set the cause */
		return rtn;
	}

	if (!is_flag_set(loopback_caps, SL_MEDIA_JACK_LOOPBACK_CAP_MEDIA) &&
	    is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE)) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback not supported (loopback_caps = 0x%x)",
				      loopback_caps);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP);

		return -EOPNOTSUPP;
	}

	if (!is_flag_set(loopback_caps, SL_MEDIA_JACK_LOOPBACK_CAP_HOST) &&
	    is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_HOST_ENABLE)) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback not supported (loopback_caps = 0x%x)",
				      loopback_caps);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP);

		return -EOPNOTSUPP;
	}

	rtn = sl_media_jack_loopback_mismatch_check(ldev_num, lgrp_num);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback_mismatch_check failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH_MAP);
		return rtn;
	}

	if (lgrp_flags & SL_LGRP_CONFIG_OPT_TRANSCEIVER_LOOPBACK_MASK) {
		rtn = sl_ctrl_link_down_partners(ldev_num, lgrp_num, link_num);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "down_partners failed [%d]", rtn);
	}

	if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE))
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LOOPBACK_MEDIA_ON);
	else
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LOOPBACK_MEDIA_ON);

	rtn = sl_media_jack_loopback_media_set(ldev_num, lgrp_num,
					       is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE) ?
					       0xFF : 0x00);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback_media_set failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_IO_MAP);
		return rtn;
	}

	if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_HOST_ENABLE))
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LOOPBACK_HOST_ON);
	else
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LOOPBACK_HOST_ON);

	rtn = sl_media_jack_loopback_host_set(ldev_num, lgrp_num,
					      is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_HOST_ENABLE) ?
					      0xFF : 0x00);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "loopback_host_set failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_IO_MAP);
		return rtn;
	}

	/* When in loopback media the link will not go up. */
	if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_MEDIA_ENABLE)) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "media loopback on");
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON_MAP);
		return -ENOLINK;
	}

	return 0;
}

void sl_core_hw_link_up_work(struct work_struct *work)
{
	int                   rtn;
	struct sl_core_link  *core_link;
	struct sl_media_jack *media_jack;
	u32                   link_state;
	u8                    ldev_num;
	u8                    lgrp_num;
	u8                    link_num;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP]);

	sl_core_log_dbg(core_link, LOG_NAME, "up work (link = 0x%p)", core_link);

	ldev_num   = core_link->core_lgrp->core_ldev->num;
	lgrp_num   = core_link->core_lgrp->num;
	link_num   = core_link->num;
	media_jack = sl_media_lgrp_get(ldev_num, lgrp_num)->media_jack;

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_hw_serdes_link_down(core_link);

	sl_core_hw_pcs_config(core_link);

	if (media_jack->is_supported_ss200_cable &&
	    (core_link->pcs.settings.pcs_mode == SL_CORE_HW_PCS_MODE_CK_400G ||
	    core_link->pcs.settings.pcs_mode == SL_CORE_HW_PCS_MODE_CK_200G  ||
	    core_link->pcs.settings.pcs_mode == SL_CORE_HW_PCS_MODE_CK_100G)) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up work link_up failed speed unsupported");
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "up work (speed = %d)", core_link->pcs.settings.pcs_mode);

	if (core_link->pcs.settings.pcs_mode == SL_CORE_HW_PCS_MODE_BS_200G) {
		rtn = sl_media_jack_cable_downshift(ldev_num, lgrp_num, link_num);
		if (rtn) {
			sl_core_log_err_trace(core_link, LOG_NAME, "up work downshift failed [%d]", rtn);
			sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
			sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_DOWNSHIFT_MAP);
			rtn = sl_core_link_up_fail(core_link);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
			return;
		}
	} else {
		rtn = sl_media_jack_cable_upshift(ldev_num, lgrp_num, link_num);
		if (rtn) {
			sl_core_log_err_trace(core_link, LOG_NAME, "up work upshift failed [%d]", rtn);
			sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
			sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_UPSHIFT_MAP);
			rtn = sl_core_link_up_fail(core_link);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
			return;
		}
	}

	rtn = sl_core_hw_link_loopback_config(core_link);
	switch (rtn) {
	case 0:
		break;
	case -ENOLINK:
		sl_core_log_warn_trace(core_link, LOG_NAME, "up work loopback config failed in loopback media");
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		/* loopback config will set the cause */
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	default:
		sl_core_log_err_trace(core_link, LOG_NAME, "up work loopback config failed [%d]", rtn);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		/* loopback config will set the cause */
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	}

	rtn = sl_core_hw_serdes_link_up(core_link);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up work hw_serdes_link_up failed [%d]", rtn);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		/* no cause set here because serdes code will set it */
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_UP);
	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_UP);
	if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up work link up enable failed [%d]", rtn);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up work link_up_fail failed [%d]", rtn);
		return;
	}

	if (!SL_PLATFORM_IS_HARDWARE(core_link->core_lgrp->core_ldev))
		sl_core_hw_pcs_tx_start(core_link);

	sl_core_hw_pcs_rx_start(core_link);
}

void sl_core_hw_link_up_intr_work(struct work_struct *work)
{
	int                  rtn;
	struct sl_core_link *core_link;
	u32                  link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_INTR]);

	sl_core_log_dbg(core_link, LOG_NAME, "up intr work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up intr work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up intr work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_timer_link_begin(core_link, SL_CORE_TIMER_LINK_UP_CHECK);
}

static bool sl_core_hw_link_is_media_present(struct sl_core_link *core_link)
{
	u32                   flags;
	struct sl_media_lgrp *media_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME, "is media present");

	flags = sl_core_data_lgrp_config_flags_get(core_link->core_lgrp);

	if (is_flag_set(flags, SL_LGRP_CONFIG_OPT_LOOPBACK_SERDES_ENABLE)) {
		sl_core_log_dbg(core_link, LOG_NAME,
				"is media present loopback serdes set (flags = %u)", flags);
		return true;
	}

	media_lgrp = sl_media_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	return sl_media_jack_is_cable_inserted(media_lgrp->media_jack);
}

static bool sl_core_hw_link_is_cable_state_fault(struct sl_core_link *core_link)
{
	int rtn;
	u8  ldev_num;
	u8  lgrp_num;
	u8  cable_state;

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;

	sl_core_log_dbg(core_link, LOG_NAME, "is cable state fault");

	rtn = sl_media_jack_cable_state_get(ldev_num, lgrp_num, &cable_state);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "cable state get failed [%d]", rtn);
		return false;
	}

	return cable_state == SL_MEDIA_CABLE_STATE_FAULT;
}

static int sl_core_hw_link_media_signal_get(struct sl_core_link *core_link,
					    struct sl_media_jack_signal *media_signal)
{
	u32 lgrp_flags;
	u32 link_flags;

	sl_core_log_dbg(core_link, LOG_NAME, "media signal get");

	lgrp_flags = sl_core_data_lgrp_config_flags_get(core_link->core_lgrp);
	if (is_flag_set(lgrp_flags, SL_LGRP_CONFIG_OPT_LOOPBACK_SERDES_ENABLE)) {
		sl_core_log_dbg(core_link, LOG_NAME,
				"media signal get loopback serdes set (flags = %u)", lgrp_flags);
		memset(media_signal, 0, sizeof(*media_signal));
		return 0;
	}

	link_flags = sl_core_data_link_config_flags_get(core_link);
	if (is_flag_set(link_flags, SL_LINK_CONFIG_OPT_LOS_LOL_UP_FAIL_HIDE)) {
		sl_core_log_dbg(core_link, LOG_NAME,
				"media signal get los lol up fail hide set (flags = %u)", link_flags);
		memset(media_signal, 0, sizeof(*media_signal));
		return 0;
	}

	return sl_media_jack_signal_get(core_link->core_lgrp->core_ldev->num,
					core_link->core_lgrp->num, core_link->serdes.lane_map, media_signal);
}

static void sl_core_hw_link_up_success(struct sl_core_link *core_link)
{
	int                                rtn;
	struct sl_core_link_fec_cw_cntrs   cw_cntrs;
	struct sl_core_link_fec_lane_cntrs lane_cntrs;
	struct sl_core_link_fec_tail_cntrs tail_cntrs;
	struct sl_core_link_up_info        link_up_info;
	u32                                link_state;

	sl_core_log_dbg(core_link, LOG_NAME, "up success");

	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);

	sl_media_jack_fault_cause_clr(sl_media_lgrp_get(core_link->core_lgrp->core_ldev->num,
							core_link->core_lgrp->num)->media_jack);

	sl_ctrl_link_fec_down_cache_clear(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
							   core_link->core_lgrp->num, core_link->num));

	rtn = sl_core_hw_fec_data_get(core_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);
	if (rtn) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "up success hw_fec_data_get failed [%d]", rtn);
		sl_ctrl_link_fec_up_cache_clear(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
								 core_link->core_lgrp->num, core_link->num));
	} else {
		sl_ctrl_link_fec_up_cache_store(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
								 core_link->core_lgrp->num, core_link->num),
						&cw_cntrs,
						&lane_cntrs, &tail_cntrs);
	}

	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	if (rtn == -EALREADY) {
		sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
		sl_core_hw_link_high_ser_intr_work_priv(core_link);
	} else if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up success link high SER enable failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up success link_up_fail failed [%d]", rtn);
		return;
	}

	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up success link llr max starvation enable failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up success link_up_fail failed [%d]", rtn);
		return;
	}

	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up success link llr starved enable failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "link_up_fail failed [%d]", rtn);
		return;
	}

	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn == -EALREADY) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up success link fault");
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_ALREADY_DOWN_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "link_up_fail failed [%d]", rtn);
		return;
	} else if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up success link fault enable failed [%d]", rtn);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up success link_up_fail failed [%d]", rtn);
		return;
	}

	spin_lock(&core_link->link.state_lock);
	link_state = core_link->link.state;
	switch (link_state) {
	case SL_CORE_LINK_STATE_GOING_UP:
		sl_core_log_dbg(core_link, LOG_NAME, "up success up");
		set_bit(SL_CORE_INFO_MAP_LINK_UP, (unsigned long *)&(core_link->info_map));

		core_link->link.state                  = SL_CORE_LINK_STATE_UP;

		link_up_info.state                     = core_link->link.state;
		link_up_info.info_map                  = core_link->info_map;
		link_up_info.speed                     = core_link->pcs.settings.speed;
		link_up_info.fec_mode                  = core_link->fec.settings.mode;
		link_up_info.fec_type                  = core_link->fec.settings.type;
		link_up_info.cause_map                 = 0;

		spin_unlock(&core_link->link.state_lock);
		sl_media_jack_led_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);
		sl_core_hw_link_up_callback(core_link, &link_up_info);
		return;
	default:
		sl_core_log_err(core_link, LOG_NAME, "up success invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		spin_unlock(&core_link->link.state_lock);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INVALID_STATE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up success link_up_fail failed [%d]", rtn);
		return;
	};
}

static int sl_core_hw_link_up_ald(struct sl_core_link  *core_link)
{
	int rtn;

	sl_core_log_dbg(core_link, LOG_NAME, "link up ald");

	if ((core_link->num != 0)                             ||
	    !sl_core_link_config_is_enable_ald_set(core_link) ||
	    (core_link->core_lgrp->config.furcation != SL_MEDIA_FURCATION_X1)) {
		sl_core_log_dbg(core_link, LOG_NAME, "link up ald not configured");
		spin_lock(&core_link->data_lock);
		core_link->degrade_state = SL_LINK_DEGRADE_STATE_INACTIVE;
		spin_unlock(&core_link->data_lock);
		return 0;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG);

	memset(&(core_link->degrade_info), 0, sizeof(core_link->degrade_info));

	rtn = sl_core_hw_pcs_enable_auto_lane_degrade(core_link);
	if (rtn) {
		spin_lock(&core_link->data_lock);
		core_link->degrade_state = SL_LINK_DEGRADE_STATE_TURNED_OFF;
		spin_unlock(&core_link->data_lock);
		return 0;
	}

	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "link up ald intr enable failed [%d]", rtn);
		spin_lock(&core_link->data_lock);
		core_link->degrade_state = SL_LINK_DEGRADE_STATE_FAILED;
		spin_unlock(&core_link->data_lock);
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_INTR_LANE_DEGRADE_ENABLE_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "link up ald link_up_fail failed [%d]", rtn);
		return -EIO;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG_OK);

	spin_lock(&core_link->data_lock);
	core_link->degrade_state = SL_LINK_DEGRADE_STATE_ACTIVE;
	spin_unlock(&core_link->data_lock);

	return 0;
}

void sl_core_hw_link_up_check_work(struct work_struct *work)
{
	int                   rtn;
	u8                    temperature_state;
	u8                    temperature_prev_state;
	u32                   port;
	u32                   link_state;
	u64                   data64;
	struct sl_core_link  *core_link;
	struct sl_media_lgrp *media_lgrp;
	struct sl_core_ldev  *core_ldev;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_CHECK]);
	media_lgrp = sl_media_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "up check work (port = %u)", port);

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up check work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up check work media hot link_up_fail failed [%d]", rtn);
		return;
	}

	if (!sl_media_lgrp_media_type_is_active(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num) ||
	    is_flag_set(sl_core_data_lgrp_config_flags_get(core_link->core_lgrp),
			SL_LGRP_CONFIG_OPT_LOOPBACK_SERDES_ENABLE))
		goto out;

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_MEDIA_TEMPERATURE_CHECK);

	rtn  = sl_media_jack_cable_temp_state_get(media_lgrp->media_jack, &temperature_state);
	if (rtn) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "up check work cable_temp_state_get failed [%d]", rtn);
		goto out;
	}

	if (temperature_state == SL_MEDIA_JACK_TEMP_STATE_HOT) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "up check work media hot detected (jack_num = %u)",
				       media_lgrp->media_jack->physical_num);

		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link,
							     SL_LINK_DOWN_CAUSE_MEDIA_HOT_LINK_UP_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up check work media hot link_up_fail failed [%d]", rtn);
		return;
	}

	if (temperature_state == SL_MEDIA_JACK_TEMP_STATE_WARM) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "up check work media warm detected (jack_num = %u)",
				       media_lgrp->media_jack->physical_num);

		rtn  = sl_media_jack_cable_temp_prev_state_get(media_lgrp->media_jack, &temperature_prev_state);
		if (rtn) {
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "up check work cable_temp_prev_state_get failed [%d]", rtn);
			goto out;
		}

		if (temperature_prev_state == SL_MEDIA_JACK_TEMP_STATE_HOT) {
			sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
			sl_media_jack_fault_cause_set(media_lgrp->media_jack, SL_MEDIA_FAULT_CAUSE_WARM);
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_MEDIA_WARM_LINK_UP_MAP);
			rtn = sl_core_link_up_fail(core_link);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME,
						       "up check work media warm link_up_fail failed [%d]", rtn);
			return;
		}
	}

out:
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_MEDIA_TEMPERATURE_CHECK);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_MEDIA_TEMPERATURE_OK);

	/* check PCS */
	if (!sl_core_hw_pcs_is_ok(core_link)) {
		sl_core_log_warn_trace(core_link, LOG_NAME, "up check work pcs is not ok");
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_PCS_FAULT_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up check work link_up_fail failed [%d]", rtn);
		return;
	}

	/* check to see if there were faults during up */
	sl_core_hw_intr_flgs_check(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	sl_core_hw_intr_flgs_clr_all(core_link);

	/* clear underrun */
	SL_CSR_READ_LINK(core_ldev, core_link, ERR_INFO_PCS_TX_DP, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, ERR_INFO_PCS_TX_DP_TX_CDC_UNDERRUN, core_link->pcs.settings.mac_tx_credits);
	SL_CSR_WRITE_LINK(core_ldev, core_link, ERR_INFO_PCS_TX_DP, data64);

	if (core_link->fec.settings.up_settle_wait_ms && SL_PLATFORM_IS_HARDWARE(core_ldev)) {
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_FEC_SETTLE_START);
		sl_core_timer_link_begin(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE);
		return;
	}

	rtn = sl_core_hw_link_up_ald(core_link);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up check work link_up_ald failed [%d]", rtn);
		return;
	}

	sl_core_hw_link_up_success(core_link);
}

void sl_core_hw_link_up_fec_settle_work(struct work_struct *work)
{
	int                                 rtn;
	struct sl_core_link_fec_cw_cntrs    cw_cntrs;
	struct sl_core_link_fec_lane_cntrs  lane_cntrs;
	struct sl_core_link_fec_tail_cntrs  tail_cntrs;
	struct sl_core_link                *core_link;
	struct sl_ctrl_link                *ctrl_link;
	u32                                 link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_FEC_SETTLE]);
	ctrl_link = sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num, core_link->num);

	sl_core_log_dbg(core_link, LOG_NAME, "up fec settle work");

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_FEC_SETTLE_START);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_FEC_SETTLE_DONE);

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up fec settle work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up fec settle work link_up_fail failed [%d]", rtn);
		return;
	}

	rtn = sl_core_hw_fec_data_get(core_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up fec settle work hw_fec_data_get failed [%d]", rtn);
	else
		sl_ctrl_link_fec_data_store(ctrl_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);

	sl_core_timer_link_begin(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK);
}

void sl_core_hw_link_up_fec_check_work(struct work_struct *work)
{
	int                                 rtn;
	struct sl_core_link_fec_cw_cntrs    cw_cntrs;
	struct sl_core_link_fec_lane_cntrs  lane_cntrs;
	struct sl_core_link_fec_tail_cntrs  tail_cntrs;
	struct sl_fec_info                  fec_info;
	struct sl_core_link                *core_link;
	struct sl_ctrl_link                *ctrl_link;
	u32                                 link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_FEC_CHECK]);
	ctrl_link = sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num, core_link->num);

	sl_core_log_dbg(core_link, LOG_NAME, "up fec check work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up fec check work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CONFIG_MAP);
		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up fec check work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_FEC_CHECK);

	rtn = sl_core_hw_fec_data_get(core_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "up fec check work hw_fec_data_get failed [%d]", rtn);
	else
		sl_ctrl_link_fec_data_store(ctrl_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);

	sl_ctrl_link_fec_data_calc(ctrl_link);
	fec_info = sl_ctrl_link_fec_data_info_get(ctrl_link);

	if (SL_CTRL_LINK_FEC_UCW_LIMIT_CHECK(core_link->fec.settings.up_ucw_limit, &fec_info)) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up fec check work UCW exceeded up limit (UCW = %llu, CCW = %llu)",
				      fec_info.ucw, fec_info.ccw);
		SL_CTRL_LINK_COUNTER_INC(ctrl_link, LINK_UP_FAIL_UCW_LIMIT_CROSSED);
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_FEC_OK);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_UCW_UP_CHECK_MAP);

		rtn = sl_ctrl_link_fec_up_history_add(ctrl_link, &fec_info);
		if (rtn)
			sl_ctrl_log_err_trace(ctrl_link, LOG_NAME,
					      "UCW check fec up history add failed [%d]", rtn);

		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up fec check work link_up_fail failed [%d]", rtn);
		return;
	}

	if (SL_CTRL_LINK_FEC_CCW_LIMIT_CHECK(core_link->fec.settings.up_ccw_limit, &fec_info)) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "up fec check work CCW exceeded up limit (UCW = %llu, CCW = %llu)",
				      fec_info.ucw, fec_info.ccw);
		SL_CTRL_LINK_COUNTER_INC(ctrl_link, LINK_UP_FAIL_CCW_LIMIT_CROSSED);
		sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_CCW_UP_CHECK_MAP);

		rtn = sl_ctrl_link_fec_up_history_add(ctrl_link, &fec_info);
		if (rtn)
			sl_ctrl_log_err_trace(ctrl_link, LOG_NAME,
					      "CCW check fec up history add failed [%d]", rtn);

		rtn = sl_core_link_up_fail(core_link);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME, "up fec check work link_up_fail failed [%d]", rtn);
		return;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_FEC_CHECK);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_FEC_OK);

	rtn = sl_core_hw_link_up_ald(core_link);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "up fec check work link_up_ald failed [%d]", rtn);
		return;
	}

	sl_core_hw_link_up_success(core_link);
}

static void sl_core_hw_link_last_up_fail_cause_map_set_from_signal(struct sl_core_link *core_link,
								   struct sl_media_jack_signal *media_signal)
{
	if (media_signal->tx.lol_map & core_link->serdes.lane_map)
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_TX_LOL_UP_MAP);

	if (media_signal->rx.lol_map & core_link->serdes.lane_map)
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_RX_LOL_UP_MAP);

	if (media_signal->tx.los_map & core_link->serdes.lane_map)
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_TX_LOS_UP_MAP);

	if (media_signal->rx.los_map & core_link->serdes.lane_map)
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_RX_LOS_UP_MAP);
}

void sl_core_hw_link_up_timeout_work(struct work_struct *work)
{
	struct sl_core_link         *core_link;
	struct sl_core_link_up_info  link_up_info;
	u32                          link_state;
	int                          rtn;
	struct sl_media_jack_signal  media_signal;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_TIMEOUT]);

	sl_core_log_dbg(core_link, LOG_NAME, "up timeout work");

	spin_lock(&core_link->link.state_lock);
	link_state = core_link->link.state;
	switch (link_state) {
	case SL_CORE_LINK_STATE_GOING_UP:
	case SL_CORE_LINK_STATE_AN:
		sl_core_log_dbg(core_link, LOG_NAME, "up timeout work going down");
		core_link->link.state = SL_CORE_LINK_STATE_TIMEOUT;
		spin_unlock(&core_link->link.state_lock);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_TIMEOUT_MAP);
		break;
	default:
		sl_core_log_err(core_link, LOG_NAME, "up timeout work invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		core_link->link.state = SL_CORE_LINK_STATE_TIMEOUT;
		spin_unlock(&core_link->link.state_lock);
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_INVALID_STATE_MAP);
		return;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_TIMEOUT);

	/* stop timers */
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_CHECK);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK);

	/* cancel work - except for timeout work */
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_DONE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_SETTLE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FAIL]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CANCEL]));

	/* disable interrupts */
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (core_link->num == 0)
		sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);

	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]));
	if (core_link->num == 0)
		cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LANE_DEGRADE_INTR]));

	/* Check media */
	if (sl_core_hw_link_is_media_present(core_link)) {
		if (sl_core_hw_link_is_cable_state_fault(core_link))
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);

		/* Check signal before turning the link off */
		rtn = sl_core_hw_link_media_signal_get(core_link, &media_signal);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up timeout work media signal get failed [%d]", rtn);
		else
			sl_core_hw_link_last_up_fail_cause_map_set_from_signal(core_link, &media_signal);
	} else {
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NO_MEDIA);
	}

	/* stop hardware */
	sl_core_hw_an_stop(core_link);
	sl_core_hw_link_off(core_link);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);

	sl_core_hw_link_up_callback(core_link, sl_core_link_up_info_get(core_link, &link_up_info));

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

void sl_core_hw_link_up_cancel_work(struct work_struct *work)
{
	struct sl_core_link         *core_link;
	struct sl_core_link_up_info  link_up_info;
	u32                          link_state;
	int                          rtn;
	struct sl_media_jack_signal  media_signal;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_CANCEL]);

	sl_core_log_dbg(core_link, LOG_NAME, "up cancel work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_CANCELING) {
		sl_core_log_err(core_link, LOG_NAME,
				"up cancel work invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_CANCEL);

	/* stop timers */
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_CHECK);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK);

	/* cancel work */
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_DONE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_TIMEOUT]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_SETTLE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FAIL]));

	/* disable interrupts */
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (core_link->num == 0)
		sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);

	/* Cancel work queued from interrupt */
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]));
	if (core_link->num == 0)
		cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LANE_DEGRADE_INTR]));

	/* Check media */
	if (sl_core_hw_link_is_media_present(core_link)) {
		if (sl_core_hw_link_is_cable_state_fault(core_link))
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);

		/* Check signal before turning the link off */
		rtn = sl_core_hw_link_media_signal_get(core_link, &media_signal);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up timeout work media signal get failed [%d]", rtn);
		else
			sl_core_hw_link_last_up_fail_cause_map_set_from_signal(core_link, &media_signal);
	} else {
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NO_MEDIA);
	}

	/* stop hardware */
	sl_core_hw_an_stop(core_link);
	sl_core_hw_link_off(core_link);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);

	sl_core_hw_link_up_callback(core_link, sl_core_link_up_info_get(core_link, &link_up_info));

	sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_UP_CANCELED_MAP);
	sl_core_hw_link_down_callback(core_link);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

void sl_core_hw_link_up_fail_work(struct work_struct *work)
{
	struct sl_core_link         *core_link;
	struct sl_core_link_up_info  link_up_info;
	u32                          link_state;
	int                          rtn;
	struct sl_media_jack_signal  media_signal;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_UP_FAIL]);

	sl_core_log_dbg(core_link, LOG_NAME, "up fail work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_DOWN) {
		sl_core_log_err(core_link, LOG_NAME,
				"up fail work invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_UP_FAIL);

	/* stop timers */
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_CHECK);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK);

	/* cancel work */
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_DONE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_START]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_TIMEOUT]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_SETTLE]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_CHECK]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CANCEL]));

	/* disable interrupts */
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (core_link->num == 0)
		sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);

	/* Cancel work queued from interrupt */
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]));
	if (core_link->num == 0)
		cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LANE_DEGRADE_INTR]));

	/* Check media */
	if (sl_core_hw_link_is_media_present(core_link)) {
		if (sl_core_hw_link_is_cable_state_fault(core_link))
			sl_core_data_link_last_up_fail_cause_map_set(core_link,
								     SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);

		/* Check signal before turning the link off */
		rtn = sl_core_hw_link_media_signal_get(core_link, &media_signal);
		if (rtn)
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "up timeout work media signal get failed [%d]", rtn);
		else
			sl_core_hw_link_last_up_fail_cause_map_set_from_signal(core_link, &media_signal);
	} else {
		sl_core_data_link_last_up_fail_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NO_MEDIA);
	}

	/* stop hardware */
	sl_core_hw_an_stop(core_link);
	sl_core_hw_link_off(core_link);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);

	sl_core_hw_link_up_callback(core_link, sl_core_link_up_info_get(core_link, &link_up_info));

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

static void sl_core_hw_link_down_no_pcs(struct sl_core_link *core_link)
{
	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);
	sl_core_hw_link_down_callback(core_link);
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

void sl_core_hw_link_down_work(struct work_struct *work)
{
	int                                 rtn;
	struct sl_core_link_fec_cw_cntrs    cw_cntrs;
	struct sl_core_link_fec_lane_cntrs  lane_cntrs;
	struct sl_core_link_fec_tail_cntrs  tail_cntrs;
	struct sl_core_link                *core_link;
	u32                                 link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_DOWN]);

	sl_core_log_dbg(core_link, LOG_NAME, "down work");

	if (SL_PLATFORM_IS_NO_PCS(core_link->core_lgrp->core_ldev)) {
		sl_core_hw_link_down_no_pcs(core_link);
		return;
	}

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_GOING_DOWN) {
		sl_core_log_err(core_link, LOG_NAME,
				"down work invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_DOWN);

	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "down work link high SER disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "down work link llr max starvation disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "down work link llr starved disable failed [%d]", rtn);
	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "down work link fault disable failed [%d]", rtn);
	if (core_link->num == 0) {
		rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
		if (rtn != 0)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "down work lane degrade disable failed [%d]", rtn);
	}

	cancel_work_sync(&core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]);
	cancel_work_sync(&core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]);
	cancel_work_sync(&core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]);
	cancel_work_sync(&core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]);
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]));
	if (core_link->num == 0)
		cancel_work_sync(&core_link->work[SL_CORE_WORK_LINK_LANE_DEGRADE_INTR]);

	rtn = sl_core_hw_fec_data_get(core_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "down work hw_fec_data_get failed [%d]", rtn);
	else
		sl_ctrl_link_fec_down_cache_store(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
			core_link->core_lgrp->num, core_link->num), &cw_cntrs, &lane_cntrs, &tail_cntrs);

	/* Check media */
	if (!sl_core_hw_link_is_media_present(core_link))
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NO_MEDIA);
	else
		if (sl_core_hw_link_is_cable_state_fault(core_link))
			sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);


	sl_core_hw_link_off(core_link);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);

	sl_core_hw_link_down_callback(core_link);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

void sl_core_hw_link_high_ser_intr_work(struct work_struct *work)
{
	struct sl_core_link *core_link;
	u32                  link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_HIGH_SER_INTR]);

	sl_core_log_dbg(core_link, LOG_NAME, "high SER intr work");

	sl_core_data_link_state_get(core_link, &link_state);
	switch (link_state) {
	case SL_CORE_LINK_STATE_UP:
	case SL_CORE_LINK_STATE_GOING_UP:
	case SL_CORE_LINK_STATE_AN:
	case SL_CORE_LINK_STATE_GOING_DOWN:
		break;
	default:
		sl_core_log_dbg(core_link, LOG_NAME,
				"high SER intr work invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_hw_link_high_ser_intr_work_priv(core_link);
}

void sl_core_hw_link_llr_max_starvation_intr_work(struct work_struct *work)
{
	struct sl_core_link *core_link;
	u32                  link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]);

	sl_core_log_dbg(core_link, LOG_NAME, "llr max starvation intr work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "llr max starvation intr work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LLR_MAX_STARVATION);
	sl_core_data_link_llr_max_starvation_time_set(core_link);

	sl_core_log_warn_trace(core_link, LOG_NAME, "llr max starvation occurred");

	while (sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION) == -EALREADY) {
		sl_core_data_link_state_get(core_link, &link_state);
		switch (link_state) {
		case SL_CORE_LINK_STATE_GOING_DOWN:
		case SL_CORE_LINK_STATE_CANCELING:
		case SL_CORE_LINK_STATE_TIMEOUT:
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "llr max starvation intr work invalid state (state = %u %s)",
					      link_state, sl_core_link_state_str(link_state));
			return;
		default:
			sl_core_log_dbg(core_link, LOG_NAME,
					"llr max starvation intr work clearing flags (state = %u %s)",
					link_state, sl_core_link_state_str(link_state));
			usleep_range(10000, 12000);
			sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
			continue;
		}
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LLR_MAX_STARVATION);
}

void sl_core_hw_link_llr_starved_intr_work(struct work_struct *work)
{
	struct sl_core_link *core_link;
	u32                  link_state;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]);

	sl_core_log_dbg(core_link, LOG_NAME, "llr starved intr work");

	sl_core_data_link_state_get(core_link, &link_state);
	if (link_state != SL_CORE_LINK_STATE_UP) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "llr starved intr work invalid state (link_state = %u %s)",
				      link_state, sl_core_link_state_str(link_state));
		return;
	}

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LLR_STARVED);
	sl_core_data_link_llr_starved_time_set(core_link);

	sl_core_log_warn_trace(core_link, LOG_NAME, "llr starved occurred");

	while (sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED) == -EALREADY) {
		sl_core_data_link_state_get(core_link, &link_state);
		switch (link_state) {
		case SL_CORE_LINK_STATE_GOING_DOWN:
		case SL_CORE_LINK_STATE_CANCELING:
		case SL_CORE_LINK_STATE_TIMEOUT:
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "llr starved intr work invalid state (state = %u %s)",
					      link_state, sl_core_link_state_str(link_state));
			return;
		default:
			sl_core_log_dbg(core_link, LOG_NAME,
					"llr starved intr work clearing flags (state = %u %s)",
					link_state, sl_core_link_state_str(link_state));
			usleep_range(10000, 12000);
			sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
			continue;
		}
	}

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LLR_STARVED);
}

static void sl_core_hw_link_fault_callback_start(struct sl_core_link *core_link)
{
	u32 link_state;

	sl_core_log_dbg(core_link, LOG_NAME, "fault callback start");

	spin_lock(&core_link->link.state_lock);
	link_state = core_link->link.state;
	switch (link_state) {
	case SL_CORE_LINK_STATE_UP:
		core_link->link.state = SL_CORE_LINK_STATE_GOING_DOWN;
		spin_unlock(&core_link->link.state_lock);
		core_link->config.fault_start_callback(core_link->core_lgrp->core_ldev->num,
						       core_link->core_lgrp->num, core_link->num);
		break;
	default:
		sl_core_log_dbg(core_link, LOG_NAME,
				"fault callback start invalid state (link_state = %u %s)",
				link_state, sl_core_link_state_str(link_state));
		spin_unlock(&core_link->link.state_lock);
		return;
	}
}

static void sl_core_hw_link_fault_link_down(struct sl_core_link *core_link)
{
	int                                 rtn;
	struct sl_core_link_fec_cw_cntrs    cw_cntrs;
	struct sl_core_link_fec_lane_cntrs  lane_cntrs;
	struct sl_core_link_fec_tail_cntrs  tail_cntrs;
	struct sl_media_lgrp               *media_lgrp;
	u8                                  temperature_state;
	u8                                  ldev_num;
	u8                                  lgrp_num;
	u8                                  link_num;

	sl_core_log_dbg(core_link, LOG_NAME, "fault link down");

	ldev_num = core_link->core_lgrp->core_ldev->num;
	lgrp_num = core_link->core_lgrp->num;
	link_num = core_link->num;

	rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "fault link down link up disable failed [%d]", rtn);
	if (link_num == 0) {
		rtn = sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
		if (rtn != 0)
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "fault link down lane degrade disable failed [%d]", rtn);
	}

	rtn = sl_core_hw_fec_data_get(core_link, &cw_cntrs, &lane_cntrs, &tail_cntrs);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "fault link down hw_fec_data_get failed [%d]", rtn);
	else
		sl_ctrl_link_fec_down_cache_store(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
						  core_link->core_lgrp->num, core_link->num),
						  &cw_cntrs, &lane_cntrs, &tail_cntrs);

	sl_core_hw_link_off(core_link);

	if (!sl_core_hw_link_is_media_present(core_link))
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_NO_MEDIA);
	else
		if (sl_core_hw_link_is_cable_state_fault(core_link))
			sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP);

	if (!is_flag_set(sl_core_data_lgrp_config_flags_get(core_link->core_lgrp),
							    SL_LGRP_CONFIG_OPT_LOOPBACK_SERDES_ENABLE)) {
		if (sl_media_lgrp_media_type_is_active(ldev_num, lgrp_num)) {
			media_lgrp = sl_media_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);
			rtn  = sl_media_jack_cable_temp_state_get(media_lgrp->media_jack, &temperature_state);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME,
						       "fault link down cable_temp_state_get failed [%d]", rtn);

			if (temperature_state == SL_MEDIA_JACK_TEMP_STATE_HOT) {
				sl_core_log_warn_trace(core_link, LOG_NAME,
						       "fault link down cable hot detected");
				sl_core_data_link_last_down_cause_map_set(core_link,
									  SL_LINK_DOWN_CAUSE_MEDIA_HOT_FAULT_MAP);
				rtn = sl_media_jack_cable_power_low_set(ldev_num, lgrp_num);
				if (rtn)
					sl_core_log_warn_trace(core_link, LOG_NAME,
							       "fault link down cable_low_power_set failed [%d]", rtn);
			}
		}
	}
	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_DOWN);

	rtn = core_link->config.fault_callback(core_link->link.tags.up, SL_CORE_LINK_STATE_DOWN,
					       sl_core_data_link_last_down_cause_map_get(core_link),
					       sl_core_data_link_info_map_get(core_link));
	if (rtn != 0)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "fault link down callback failed [%d]", rtn);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);
}

static bool sl_core_hw_link_is_pml_rec_window_valid(struct sl_core_link *core_link, ktime_t current_time)
{
	sl_core_log_dbg(core_link, LOG_NAME, "is pml rec window valid");

	if (ktime_ms_delta(current_time, core_link->pml_rec.pml_rec_window_start_time) >
	    core_link->config.pml_rec_rate_limit_window_size_ms)
		return false;

	return true;
}

static void sl_core_hw_link_pml_rec_success(struct sl_core_link *core_link)
{
	struct sl_ctrl_lgrp      *ctrl_lgrp;
	union sl_lgrp_notif_info  info;
	int                       rtn;
	u64                       data64;
	u32                       port;
	struct sl_core_ldev      *core_ldev;

	ctrl_lgrp = sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);
	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "pml recovery success (port = %u)", port);

	info.pml_rec_info = core_link->pml_rec.pml_rec_info;
	rtn = sl_ctrl_lgrp_notif_enqueue(ctrl_lgrp, core_link->num, SL_LGRP_NOTIF_PML_RECOVERY, &info, 0);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "pml recovery success ctrl_lgrp_notif_enqueue failed [%d]", rtn);

	msleep(200);

	/* restore restart lock on bad cws and ams settings */
	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS,
		      core_link->pml_rec.restart_lock_on_bad_cws_save);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS,
		      core_link->pml_rec.restart_lock_on_bad_ams_save);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "pml recovery success intr flgs enable failed [%d]", rtn);
}

static void sl_core_hw_link_pml_rec_fail(struct sl_core_link *core_link)
{
	struct sl_ctrl_lgrp     *ctrl_lgrp;
	union sl_lgrp_notif_info info;
	int                      rtn;
	u64                      pml_rec_last_down_cause_map;

	ctrl_lgrp = sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	sl_core_log_dbg(core_link, LOG_NAME, "pml recovery fail work");

	info.pml_rec_info = core_link->pml_rec.pml_rec_info;
	rtn = sl_ctrl_lgrp_notif_enqueue(ctrl_lgrp, core_link->num, SL_LGRP_NOTIF_PML_RECOVERY, &info, 0);
	if (rtn)
		sl_media_log_warn_trace(core_link, LOG_NAME,
					"pml recovery fail work ctrl_lgrp_notif_enqueue failed [%d]", rtn);

	sl_core_hw_link_fault_callback_start(core_link);

	sl_media_jack_led_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);

	sl_core_data_link_pml_rec_last_down_cause_map_get(core_link, &pml_rec_last_down_cause_map);

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_LOCAL_FAULT) {
		sl_core_log_err_trace(core_link, LOG_NAME, "local fault occurred");
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_LOCAL_FAULT);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LF_MAP);
	}

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_LINK_DOWN) {
		sl_core_log_err_trace(core_link, LOG_NAME, "link down occurred");
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_LINK_DOWN);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_DOWN_MAP);
	}

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_REMOTE_FAULT) {
		sl_core_log_err_trace(core_link, LOG_NAME, "remote fault occurred");
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_REMOTE_FAULT);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_RF_MAP);
	}

	sl_core_hw_link_fault_link_down(core_link);
}

void sl_core_hw_link_pml_rec_poll_work(struct work_struct *work)
{
	struct sl_core_link *core_link;
	ktime_t              current_time;
	s64                  elapsed_time;
	char                 cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_PML_REC_POLL]);

	sl_core_log_dbg(core_link, LOG_NAME, "pml rec poll work");

	while (1) {
		if (atomic_read(&core_link->pml_rec.pml_rec_running) == 0)
			return;

		current_time = ktime_get();

		if (!sl_core_hw_link_is_pml_rec_window_valid(core_link, current_time)) {
			sl_core_log_dbg(core_link, LOG_NAME, "pml rec poll work window elapsed");
			core_link->pml_rec.pml_rec_window_start_time   = current_time;
			core_link->pml_rec.pml_rec_poll_start_time     = current_time;
			core_link->pml_rec.pml_rec_attempts_total_time = 0;
		}

		core_link->pml_rec.pml_rec_attempts_total_time = ktime_add(core_link->pml_rec.pml_rec_attempts_total_time,
									   ktime_sub(current_time, core_link->pml_rec.pml_rec_poll_start_time));

		sl_core_log_dbg(core_link, LOG_NAME, "pml rec poll work (attempt_total_time = %lldms)",
				ktime_to_ms(core_link->pml_rec.pml_rec_attempts_total_time));

		if (sl_core_hw_pcs_is_pml_rec_success(core_link)) {

			elapsed_time = ktime_ms_delta(current_time, core_link->pml_rec.pml_rec_attempt_start_time);

			sl_core_data_link_pml_rec_down_cause_map_str(core_link->pml_rec.pml_rec_last_down_cause_map,
								     cause_str, sizeof(cause_str));
			sl_core_log_warn_trace(core_link, LOG_NAME,
					       "pml rec poll work successful (elapsed_time = %lldms, down_cause = %s)",
					       elapsed_time,
					       cause_str);

			atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_SUCCESSES]);
			atomic_set(&core_link->pml_rec.pml_rec_running, 0);

			sl_core_hw_link_pml_rec_success(core_link);

			return;
		}

		if (ktime_ms_delta(current_time, core_link->pml_rec.pml_rec_attempt_start_time) >
		    core_link->config.pml_rec_timeout_ms) {

			elapsed_time = ktime_ms_delta(current_time, core_link->pml_rec.pml_rec_attempt_start_time);

			sl_core_data_link_pml_rec_down_cause_map_str(core_link->pml_rec.pml_rec_last_down_cause_map,
								     cause_str, sizeof(cause_str));
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "pml rec poll work timedout (elapsed_time = %lldms, down_cause = %s)",
					      elapsed_time,
					      cause_str);

			sl_core_data_link_pml_rec_last_down_cause_cntr_inc(core_link);

			atomic_set(&core_link->pml_rec.pml_rec_running, 0);

			sl_core_hw_link_pml_rec_fail(core_link);

			return;
		}

		if (ktime_to_ms(core_link->pml_rec.pml_rec_attempts_total_time) >
		    core_link->config.pml_rec_rate_limit_max_time_ms) {
			sl_core_log_err_trace(core_link, LOG_NAME, "pml rec poll work rate limit exceeded");

			sl_core_data_link_pml_rec_last_down_cause_cntr_inc(core_link);

			atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_RATE_LIMIT_EXCEEDED]);
			atomic_set(&core_link->pml_rec.pml_rec_running, 0);
			atomic_set(&core_link->pml_rec.pml_rec_rate_limit_exceeded, 1);

			sl_core_hw_link_pml_rec_fail(core_link);

			return;
		}

		core_link->pml_rec.pml_rec_poll_start_time = current_time;

		usleep_range(3500, 4000);
	}
}

static void sl_core_hw_link_pml_recovery(struct sl_core_link *core_link)
{
	ktime_t                   current_time;
	u64                       data64;
	u32                       port;
	struct sl_core_ldev      *core_ldev;

	port = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME, "pml recovery (port = %u)", port);

	// FIXME: this is all constant stuff, move to an init place not runtime
	core_link->pml_rec.pml_rec_info.magic = SL_LINK_PML_REC_MAGIC;
	core_link->pml_rec.pml_rec_info.ver   = SL_LINK_PML_REC_VER;
	core_link->pml_rec.pml_rec_info.size  = sizeof(struct sl_link_pml_rec_info);

	atomic_set(&core_link->pml_rec.pml_rec_rate_limit_exceeded, 0);
	atomic_set(&core_link->pml_rec.pml_rec_running, 1);

	/* save away old settings and set restart lock on bad cws and ams for recovery */
	SL_CSR_READ_LINK(core_ldev, core_link, CFG_RX_PCS, &data64);
	SL_CSR_GET(core_ldev, &core_link->pml_rec.restart_lock_on_bad_cws_save,
		   CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_CWS, 1);
	SL_CSR_GET(core_ldev, &core_link->pml_rec.restart_lock_on_bad_ams_save,
		   CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_RX_PCS_RESTART_LOCK_ON_BAD_AMS, 1);
	SL_CSR_WRITE_LINK(core_ldev, core_link, CFG_RX_PCS, data64);

	current_time = ktime_get();

	if ((core_link->pml_rec.pml_rec_window_start_time == 0) ||
	    (!sl_core_hw_link_is_pml_rec_window_valid(core_link, current_time))) {

		core_link->pml_rec.pml_rec_window_start_time   = current_time;
		core_link->pml_rec.pml_rec_attempts_total_time = 0;
	}

	core_link->pml_rec.pml_rec_attempt_start_time = current_time;
	core_link->pml_rec.pml_rec_poll_start_time    = current_time;

	sl_core_hw_pcs_toggle_lock(core_link);

	atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_ATTEMPTS]);

	// FIXME: call directly instead of using another work function
	queue_work(core_link->core_lgrp->core_ldev->workqueue, &core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]);
}

static inline void sl_core_hw_link_fault_handling_start(struct sl_core_link *core_link)
{
	sl_core_hw_link_fault_callback_start(core_link);
	sl_media_jack_led_set(core_link->core_lgrp->core_ldev->num,
			      core_link->core_lgrp->num);
}

void sl_core_hw_link_fault_intr_work(struct work_struct *work)
{
	u64                  link_down;
	u64                  remote_fault;
	u64                  local_fault;
	u64                  llr_replay_max;
	struct sl_core_link *core_link;
	u64                  data64;
	u64                  replay_ct_max;
	u32                  port;
	int                  rtn;
	ktime_t              current_time;
	struct sl_core_ldev *core_ldev;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_FAULT_INTR]);
	port      = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME,
			"fault intr work (port = %u, flgs = 0x%016llX, 0x%016llX, 0x%016llX, 0x%016llX)",
			port,
			core_link->intrs[SL_CORE_HW_INTR_LINK_FAULT].source[0],
			core_link->intrs[SL_CORE_HW_INTR_LINK_FAULT].source[1],
			core_link->intrs[SL_CORE_HW_INTR_LINK_FAULT].source[2],
			core_link->intrs[SL_CORE_HW_INTR_LINK_FAULT].source[3]);

	data64 = core_link->intrs[SL_CORE_HW_INTR_LINK_FAULT].source[1];
	switch (core_link->num) {
	case 0:
		SL_CSR_GET(core_ldev, &link_down,      ERR_FLG_WORD1_PCS_LINK_DOWN_0,     data64);
		SL_CSR_GET(core_ldev, &remote_fault,   ERR_FLG_WORD1_PCS_LINK_DOWN_RF_0,  data64);
		SL_CSR_GET(core_ldev, &local_fault,    ERR_FLG_WORD1_PCS_LINK_DOWN_LF_0,  data64);
		SL_CSR_GET(core_ldev, &llr_replay_max, ERR_FLG_WORD1_LLR_REPLAY_AT_MAX_0, data64);
		break;
	case 1:
		SL_CSR_GET(core_ldev, &link_down,      ERR_FLG_WORD1_PCS_LINK_DOWN_1,     data64);
		SL_CSR_GET(core_ldev, &remote_fault,   ERR_FLG_WORD1_PCS_LINK_DOWN_RF_1,  data64);
		SL_CSR_GET(core_ldev, &local_fault,    ERR_FLG_WORD1_PCS_LINK_DOWN_LF_1,  data64);
		SL_CSR_GET(core_ldev, &llr_replay_max, ERR_FLG_WORD1_LLR_REPLAY_AT_MAX_1, data64);
		break;
	case 2:
		SL_CSR_GET(core_ldev, &link_down,      ERR_FLG_WORD1_PCS_LINK_DOWN_2,     data64);
		SL_CSR_GET(core_ldev, &remote_fault,   ERR_FLG_WORD1_PCS_LINK_DOWN_RF_2,  data64);
		SL_CSR_GET(core_ldev, &local_fault,    ERR_FLG_WORD1_PCS_LINK_DOWN_LF_2,  data64);
		SL_CSR_GET(core_ldev, &llr_replay_max, ERR_FLG_WORD1_LLR_REPLAY_AT_MAX_2, data64);
		break;
	case 3:
		SL_CSR_GET(core_ldev, &link_down,      ERR_FLG_WORD1_PCS_LINK_DOWN_3,     data64);
		SL_CSR_GET(core_ldev, &remote_fault,   ERR_FLG_WORD1_PCS_LINK_DOWN_RF_3,  data64);
		SL_CSR_GET(core_ldev, &local_fault,    ERR_FLG_WORD1_PCS_LINK_DOWN_LF_3,  data64);
		SL_CSR_GET(core_ldev, &llr_replay_max, ERR_FLG_WORD1_LLR_REPLAY_AT_MAX_3, data64);
		break;
	default:
		link_down      = 0;
		remote_fault   = 0;
		local_fault    = 0;
		llr_replay_max = 0;
		break;
	}

	sl_core_log_dbg(core_link, LOG_NAME,
			"fault intr work (llr_replay = 0x%llX, local = 0x%llX, remote = 0x%llX, down = 0x%llX)",
			llr_replay_max, local_fault, remote_fault, link_down);

	if (llr_replay_max) {
		sl_core_log_dbg(core_link, LOG_NAME, "fault intr work LLR replay max");
		goto link_down;
	}

	if (!sl_core_link_config_is_enable_pml_recovery_set(core_link)) {
		sl_core_log_dbg(core_link, LOG_NAME, "fault intr work PML recovery not set");
		goto link_down;
	}

	if (sl_core_link_is_pml_recovery_running(core_link)) {
		sl_core_log_dbg(core_link, LOG_NAME, "fault intr work PML recovery running already");
		goto link_down;
	}

	// FIXME: maybe this deserves a pml_rec function
	current_time = ktime_get();
	if (sl_core_hw_link_is_pml_rec_window_valid(core_link, current_time)) {
		if (ktime_to_ms(core_link->pml_rec.pml_rec_attempts_total_time) >
		    core_link->config.pml_rec_rate_limit_max_time_ms) {
			if (atomic_read(&core_link->pml_rec.pml_rec_rate_limit_exceeded) == 0) {
				atomic_set(&core_link->pml_rec.pml_rec_rate_limit_exceeded, 1);
				atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_RATE_LIMIT_EXCEEDED]);
			}
			sl_core_log_err_trace(core_link, LOG_NAME,
					      "fault intr work rate limit exceeded for this window");
			goto link_down;
		}
	}

	if (local_fault) {
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_LOCAL_FAULT_CAUSE]);
		sl_core_data_link_pml_rec_last_down_cause_map_set(core_link, PML_REC_DOWN_CAUSE_LOCAL_FAULT);
	}

	if (link_down) {
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_DOWN_CAUSE]);
		sl_core_data_link_pml_rec_last_down_cause_map_set(core_link, PML_REC_DOWN_CAUSE_LINK_DOWN);
	}

	if (remote_fault) {
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_REMOTE_FAULT_CAUSE]);
		sl_core_data_link_pml_rec_last_down_cause_map_set(core_link, PML_REC_DOWN_CAUSE_REMOTE_FAULT);
	}

	sl_core_hw_link_pml_recovery(core_link);

	return;

link_down:
	sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_NUM_BITS);

	if (llr_replay_max) {
		SL_CSR_READ_LINK_NUM(core_ldev, core_link, CFG_LLR_SM, &data64);
		SL_CSR_GET(core_ldev, &replay_ct_max, CFG_LLR_SM_REPLAY_CT_MAX, data64);

		if (replay_ct_max == 0xFF && !local_fault && !remote_fault && !link_down) {
			sl_core_log_err_trace(core_link, LOG_NAME, "llr replay max occurred, ignored");
			msleep(200);
			sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_FAULT);

			rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
			if (rtn)
				sl_core_log_warn_trace(core_link, LOG_NAME,
						       "fault intr work intr flgs enable failed [%d]", rtn);
			return;
		}

		sl_core_log_err_trace(core_link, LOG_NAME, "llr replay max occurred");
		sl_core_hw_link_fault_handling_start(core_link);
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LLR_REPLAY_MAX);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX_MAP);
	}

	if (local_fault) {
		sl_core_log_err_trace(core_link, LOG_NAME, "local fault occurred");
		sl_core_hw_link_fault_handling_start(core_link);
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_LOCAL_FAULT);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_LF_MAP);
	}

	if (remote_fault) {
		sl_core_log_err_trace(core_link, LOG_NAME, "remote fault occurred");
		sl_core_hw_link_fault_handling_start(core_link);
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_REMOTE_FAULT);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_RF_MAP);
	}

	if (link_down) {
		sl_core_log_err_trace(core_link, LOG_NAME, "link down occurred");
		sl_core_hw_link_fault_handling_start(core_link);
		sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_PCS_LINK_DOWN);
		sl_core_data_link_last_down_cause_map_set(core_link, SL_LINK_DOWN_CAUSE_DOWN_MAP);
	}

	sl_core_hw_link_fault_link_down(core_link);
}

static inline int sl_core_hw_link_speed_get(u32 pcs_mode, int hweight)
{
// FIXME: need to fix this for DJ
	return hweight * (pcs_mode == SL_CORE_HW_PCS_MODE_CK_400G ? 100 : 50);
}

void sl_core_hw_link_lane_degrade_intr_work(struct work_struct *work)
{
	int                         rtn;
	struct sl_core_link        *core_link;
	union sl_lgrp_notif_info    info;
	struct sl_link_degrade_info ald_info;
	bool                        is_recoverable;
	u32                         port;
	u64                         val64;
	u64                         data64;
	struct sl_core_ldev        *core_ldev;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_LANE_DEGRADE_INTR]);
	port      = core_link->core_lgrp->num;
	core_ldev = core_link->core_lgrp->core_ldev;

	sl_core_log_dbg(core_link, LOG_NAME,
			"lane degrade intr work (port = %u, source = 0x%016llX)",
			port, core_link->intrs[SL_CORE_HW_INTR_LANE_DEGRADE].source[1]);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_DEGRADED);

	/* wait before reading CSR so the lane degrade values stabilize */
	msleep(20);

	SL_CSR_READ_LINK(core_ldev, core_link, STS_PCS_LANE_DEGRADE, &data64);

	SL_CSR_GET(core_ldev, &val64, STS_PCS_LANE_DEGRADE_WORD0_RX_PLS_AVAILABLE, data64);
	ald_info.rx_degrade_map = (u8)val64;

	SL_CSR_GET(core_ldev, &val64, STS_PCS_LANE_DEGRADE_WORD0_LP_PLS_AVAILABLE, data64);
	ald_info.tx_degrade_map = (u8)val64;

	if ((ald_info.rx_degrade_map != core_link->degrade_info.rx_degrade_map) && (ald_info.rx_degrade_map != 0xF))
		ald_info.is_rx_degrade = true;
	else
		ald_info.is_rx_degrade = false;

	if ((ald_info.tx_degrade_map != core_link->degrade_info.tx_degrade_map) && (ald_info.tx_degrade_map != 0xF))
		ald_info.is_tx_degrade = true;
	else
		ald_info.is_tx_degrade = false;

	ald_info.rx_link_speed = sl_core_hw_link_speed_get(core_link->pcs.settings.pcs_mode,
		hweight8(ald_info.rx_degrade_map));
	ald_info.tx_link_speed = sl_core_hw_link_speed_get(core_link->pcs.settings.pcs_mode,
		hweight8(ald_info.tx_degrade_map));

	core_link->degrade_info.magic = SL_LINK_DEGRADE_INFO_MAGIC;
	core_link->degrade_info.ver   = SL_LINK_DEGRADE_INFO_VER;
	core_link->degrade_info.size  = sizeof(struct sl_link_degrade_info);

	spin_lock(&core_link->data_lock);
	core_link->degrade_info = ald_info;
	info.degrade_info       = ald_info;
	spin_unlock(&core_link->data_lock);

	sl_core_hw_serdes_degraded_lanes_state_set(core_link, ald_info.tx_degrade_map, ald_info.rx_degrade_map);

	sl_core_log_dbg(core_link, LOG_NAME,
			"lane degrade intr work (is_rx_degrade = %s, rx_degrade_map = 0x%X, rx_link_speed = %u)",
			info.degrade_info.is_rx_degrade ? "yes" : "no",
			info.degrade_info.rx_degrade_map, info.degrade_info.rx_link_speed);
	sl_core_log_dbg(core_link, LOG_NAME,
			"lane degrade intr work (is_tx_degrade = %s, tx_degrade_map = 0x%X, tx_link_speed = %u)",
			info.degrade_info.is_tx_degrade ? "yes" : "no",
			info.degrade_info.tx_degrade_map, info.degrade_info.tx_link_speed);

	rtn = sl_ctrl_lgrp_notif_enqueue(sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num,
					 core_link->core_lgrp->num),
					 core_link->num, SL_LGRP_NOTIF_LANE_DEGRADE, &info, 0);
	if (rtn)
		sl_media_log_warn_trace(core_link, LOG_NAME,
					"lane degrade intr work ctrl_lgrp_notif_enqueue failed [%d]", rtn);

	rtn = sl_core_hw_serdes_lanes_up_prbs(core_link, ald_info.tx_degrade_map, ald_info.rx_degrade_map);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "lane degrade intr work lanes up prbs failed [%d] (tx_degrade_map = 0x%X, rx_degrade_map = 0x%X)",
				      rtn, ald_info.tx_degrade_map, ald_info.rx_degrade_map);
		is_recoverable = false;
	} else {
		is_recoverable = true;
	}

	spin_lock(&core_link->data_lock);
	core_link->degrade_info.is_recoverable = is_recoverable;
	info.is_degrade_recoverable = is_recoverable;
	spin_unlock(&core_link->data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "lane degrade intr work (is_recoverable = %s)",
			info.is_degrade_recoverable ? "yes" : "no");

	rtn = sl_ctrl_lgrp_notif_enqueue(sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num,
					 core_link->core_lgrp->num),
					 core_link->num, SL_LGRP_NOTIF_LANE_DEGRADE_RECOVERY, &info, 0);
	if (rtn)
		sl_media_log_warn_trace(core_link, LOG_NAME,
					"lane degrade intr work ctrl_lgrp_notif_enqueue failed [%d]", rtn);

	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LANE_DEGRADE);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "lane degrade intr work ald enable failed [%d]", rtn);
}

int sl_core_hw_link_is_pml_rec_running(struct sl_core_link *core_link, bool *is_pml_rec_running)
{
	if (atomic_read(&core_link->pml_rec.pml_rec_running))
		*is_pml_rec_running = true;
	else
		*is_pml_rec_running = false;

	sl_core_log_dbg(core_link, LOG_NAME,
			"is pml rec running (is_pml_rec_running = %s)", *is_pml_rec_running ? "true" : "false");

	return 0;
}
