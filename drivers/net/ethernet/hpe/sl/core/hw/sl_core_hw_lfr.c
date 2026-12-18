// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <linux/string.h>
#include <linux/workqueue.h>

#include "sl_platform.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_lgrp_notif.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_link_priv.h"
#include "sl_ctrl_link_fec_priv.h"
#include "sl_core_link.h"
#include "base/sl_core_log.h"
#include "base/sl_core_timer_link.h"
#include "base/sl_core_work_link.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_ald.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_lfr.h"
#include "hw/sl_core_hw_link.h"
#include "hw/sl_core_hw_pcs.h"

#define LOG_NAME SL_CORE_HW_LFR_LOG_NAME

static void sl_core_hw_lfr_history_add(struct sl_core_link *core_link, bool recovered, u32 time_ms,
				       const struct sl_core_hw_pcs_status *pcs_status)
{
	struct sl_core_link_lfr_history_record record;
	u32                                    slot;

	memset(&record, 0, sizeof(record));
	record.timestamp  = ktime_get_real_seconds();
	record.time_ms    = time_ms;
	record.recovered  = recovered;
	record.pcs_status = *pcs_status;
	sl_history_record_add(&core_link->lfr.history.ring_buffer, &record, &slot);

	sl_core_log_dbg(core_link, LOG_NAME, "history add (slot = %u, recovered = %s)",
			slot, recovered ? "true" : "false");
}

static int sl_core_hw_lfr_success_handle(struct sl_core_link *core_link,
					 const struct sl_core_hw_pcs_status *pcs_status)
{
	struct sl_ctrl_lgrp      *ctrl_lgrp;
	struct sl_ctrl_link      *ctrl_link;
	union sl_lgrp_notif_info  notif;
	ktime_t                   start_time;
	ktime_t                   stop_time;
	u32                       time_ms;
	int                       rtn;

	stop_time = ktime_get();
	sl_core_data_link_lfr_start_time_get(core_link, &start_time);
	time_ms = ktime_ms_delta(stop_time, start_time);
	atomic64_inc(&core_link->lfr.counters.successes);
	sl_core_hw_lfr_history_add(core_link, true, time_ms, pcs_status);

	sl_core_log_dbg(core_link, LOG_NAME, "success handle");


	ctrl_link = sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
				     core_link->core_lgrp->num, core_link->num);

	/* If we can't enable the link fault interrupt, we need to continue to bring the link down. */
	sl_core_hw_intr_flgs_clr(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	rtn = sl_core_hw_intr_flgs_enable(core_link, SL_CORE_HW_INTR_LINK_FAULT);
	if (rtn) {
		/* LFR still succeeded even though we need to continue going down. */
		sl_core_log_err_trace(core_link, LOG_NAME, "success handle intr flgs enable failed [%d]", rtn);
		sl_core_hw_link_fault_intr_enable_failed(core_link);
		return rtn;
	}

	/* Restart the FEC monitor we stopped earlier when starting LFR */
	rtn = sl_ctrl_link_fec_mon_start(ctrl_link);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "success handle fec monitor start failed [%d]", rtn);


	memset(&notif, 0, sizeof(notif));
	notif.lfr_info.magic   = SL_LFR_INFO_MAGIC;
	notif.lfr_info.size    = sizeof(notif.lfr_info);
	notif.lfr_info.ver     = SL_LFR_INFO_VER;
	notif.lfr_info.time_ms = time_ms;

	ctrl_lgrp = sl_ctrl_lgrp_get(core_link->core_lgrp->core_ldev->num,
				     core_link->core_lgrp->num);

	rtn = sl_ctrl_lgrp_notif_enqueue(ctrl_lgrp, core_link->num, SL_LGRP_NOTIF_LFR, &notif, 0);
	if (rtn)
		sl_core_log_warn_trace(core_link, LOG_NAME, "success handle notif enqueue failed [%d]", rtn);

	return 0;
}

static bool sl_core_hw_lfr_timer_begin(struct sl_core_link *core_link, unsigned long deadline_jiffies)
{
	unsigned long now;
	u32           poll_ms;
	u32           remaining_ms;

	sl_core_log_dbg(core_link, LOG_NAME, "timer begin (deadline_jiffies = %lu)", deadline_jiffies);

	now = jiffies;

	if (!time_before(now, deadline_jiffies)) {
		sl_core_log_dbg(core_link, LOG_NAME, "timer begin deadline passed (now = %lu)", now);
		return false;
	}

	remaining_ms = max_t(u32, 1, jiffies_to_msecs(deadline_jiffies - now));
	sl_core_data_link_lfr_poll_ms_get(core_link, &poll_ms);

	core_link->timers[SL_CORE_TIMER_LINK_LFR_CHECK].data.timeout_ms = min(poll_ms, remaining_ms);

	sl_core_timer_link_begin(core_link, SL_CORE_TIMER_LINK_LFR_CHECK);

	return true;
}

static void sl_core_hw_lfr_timeout(struct sl_core_link *core_link,
				   const struct sl_core_hw_pcs_status *pcs_status)
{
	ktime_t start_time;
	ktime_t stop_time;
	u32     time_ms;

	/* Even though we failed, record the stop time for history. */
	stop_time = ktime_get();
	sl_core_data_link_lfr_start_time_get(core_link, &start_time);
	time_ms = ktime_ms_delta(stop_time, start_time);

	sl_core_log_dbg(core_link, LOG_NAME, "timeout (time_ms = %u)", time_ms);

	sl_core_hw_lfr_history_add(core_link, false, time_ms, pcs_status);

	sl_core_data_link_lfr_attempted_set(core_link, true);

	/* The LFR attempted timed out and we need to handle the link fault */
	queue_work(core_link->core_lgrp->core_ldev->workqueue,
		   &core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]);
}

void sl_core_hw_lfr_init(struct sl_core_link *core_link)
{
	u32 poll_ms;

	poll_ms = SL_PLATFORM_IS_HARDWARE(core_link->core_lgrp->core_ldev) ?
					  SL_CORE_HW_LFR_HW_POLL_MS : SL_CORE_HW_LFR_EMU_POLL_MS;

	sl_core_log_dbg(core_link, LOG_NAME, "init (poll_ms = %u)", poll_ms);

	sl_core_data_link_lfr_poll_ms_set(core_link, poll_ms);
}

bool sl_core_hw_lfr_is_eligible(struct sl_core_link *core_link)
{
	u8 is_ald_active;

	/* LFR is attempted only once. Only on failure do we set attempted to true forcing LFR to no longer be
	 * eligible for subsequent attempts. When LFR succeeds we do not set attempted to true.
	 */
	if (sl_core_data_link_lfr_is_attempted(core_link)) {
		sl_core_log_dbg(core_link, LOG_NAME, "is eligible (lfr_is_attempted = true)");
		return false;
	}

	/* ALD takes precedence over LFR */
	sl_core_hw_link_ald_state_is_active(core_link, &is_ald_active);
	if (is_ald_active) {
		sl_core_log_dbg(core_link, LOG_NAME, "is eligible (is_eligible = false)");
		return false;
	}

	if (!sl_core_link_config_is_lfr_enabled(core_link)) {
		sl_core_log_dbg(core_link, LOG_NAME, "is eligible (is_eligible = false)");
		return false;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "is eligible (is_eligible = true)");

	return true;
}

void sl_core_hw_lfr_start(struct sl_core_link *core_link)
{
	struct sl_ctrl_link          *ctrl_link;
	struct sl_core_hw_pcs_status  pcs_status;
	bool                          pcs_is_ok;
	int                           rtn;
	u32                           lfr_timeout_ms;
	unsigned long                 deadline_jiffies;

	ctrl_link = sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
				     core_link->core_lgrp->num, core_link->num);

	/* Stop the FEC monitor before starting LFR to avoid taking the link down during recovery */
	sl_ctrl_link_fec_mon_stop(ctrl_link);
	cancel_work_sync(&ctrl_link->fec_mon_timer_work);

	sl_core_data_link_lfr_start_time_set(core_link, ktime_get());
	atomic64_inc(&core_link->lfr.counters.attempts);

	pcs_is_ok = sl_core_hw_pcs_check(core_link, &pcs_status);

	sl_core_log_dbg(core_link, LOG_NAME, "start (pcs_is_ok = %s)", pcs_is_ok ? "true" : "false");

	if (pcs_is_ok) {
		rtn = sl_core_hw_lfr_success_handle(core_link, &pcs_status);
		if (rtn < 0) {
			sl_core_log_err_trace(core_link, LOG_NAME, "lfr success handle failed [%d]", rtn);
			return;
		}

		sl_core_log_info(core_link, LOG_NAME, "start recovered");
		return;
	}

	sl_core_data_link_lfr_timeout_ms_get(core_link, &lfr_timeout_ms);
	deadline_jiffies = jiffies + msecs_to_jiffies(lfr_timeout_ms);
	sl_core_data_link_lfr_deadline_jiffies_set(core_link, deadline_jiffies);

	sl_core_data_link_info_map_set(core_link, SL_CORE_INFO_MAP_LINK_LFR_CHECK);
	if (!sl_core_hw_lfr_timer_begin(core_link, deadline_jiffies)) {
		sl_core_hw_lfr_timeout(core_link, &pcs_status);
		return;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "lfr started");
}

void sl_core_hw_lfr_check_work(struct work_struct *work)
{
	int                           rtn;
	struct sl_core_link          *core_link;
	struct sl_core_hw_pcs_status  pcs_status;
	bool                          pcs_is_ok;
	unsigned long                 deadline_jiffies;

	core_link = container_of(work, struct sl_core_link, work[SL_CORE_WORK_LINK_LFR_CHECK]);

	pcs_is_ok = sl_core_hw_pcs_check(core_link, &pcs_status);

	sl_core_log_dbg(core_link, LOG_NAME, "check work (pcs_is_ok = %s)", pcs_is_ok ? "true" : "false");

	if (pcs_is_ok) {
		rtn = sl_core_hw_lfr_success_handle(core_link, &pcs_status);
		if (rtn < 0) {
			sl_core_log_err_trace(core_link, LOG_NAME, "check work success handle failed [%d]", rtn);
			return;
		}
		sl_core_data_link_info_map_clr(core_link, SL_CORE_INFO_MAP_LINK_LFR_CHECK);

		sl_core_log_info(core_link, LOG_NAME, "check work recovered");
		return;
	}

	sl_core_data_link_lfr_deadline_jiffies_get(core_link, &deadline_jiffies);
	if (sl_core_hw_lfr_timer_begin(core_link, deadline_jiffies)) {
		sl_core_log_dbg(core_link, LOG_NAME, "check work retrying");
		return;
	}

	sl_core_log_warn_trace(core_link, LOG_NAME, "check work timed out");

	sl_core_hw_lfr_timeout(core_link, &pcs_status);
}
