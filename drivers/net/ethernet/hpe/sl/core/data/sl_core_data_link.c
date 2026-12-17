// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/err.h>
#include <linux/workqueue.h>
#include <linux/ktime.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "base/sl_core_work_link.h"
#include "base/sl_core_log.h"
#include "sl_common.h"
#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "sl_core_str.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_link_counters.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_link.h"
#include "hw/sl_core_hw_ald.h"
#include "hw/sl_core_hw_an.h"
#include "hw/sl_core_hw_an_up.h"
#include "hw/sl_core_hw_an_lp.h"
#include "hw/sl_core_hw_fec.h"
#include "hw/sl_core_hw_reset.h"
#include "sl_core_hw_intr_flgs.h"
#include "hw/sl_core_hw_settings.h"
#include "hw/sl_core_hw_llr.h"
#include "hw/sl_core_hw_io.h"

#if defined(SL_TEST)
#include "test/sl_test_data.h"
#include "test/sl_test_data_fec.h"
#endif

/* 0x01002510 (hni_pcs_corrected_cw)
 * 0x01002618 (hni_pcs_corrected_cw_bin_14)
 * (0x01002618 + 0x8) - 0x01002510 = 0x110 = Size
 */
#define SL_CORE_HW_FEC_CNTRS_OFFSET 0x01002510
#define SL_CORE_HW_FEC_CNTRS_SIZE   0x110

#define SL_CORE_HW_FEC_UP_SETTLE_WAIT_MS 250
#define SL_CORE_HW_FEC_UP_CHECK_WAIT_MS  500

static struct sl_core_link *core_links[SL_ASIC_MAX_LDEVS][SL_ASIC_MAX_LGRPS][SL_ASIC_MAX_LINKS];
static DEFINE_SPINLOCK(core_links_lock);

#define LOG_NAME SL_CORE_DATA_LINK_LOG_NAME

#define SL_CORE_TIMER_INIT(_link, _timer_num, _work_num, _log)      \
	do {                                                        \
		typeof(_link)      link      = _link;               \
		typeof(_timer_num) timer_num = _timer_num;          \
								    \
		link->timers[timer_num].data.link      = link;      \
		link->timers[timer_num].data.timer_num = timer_num; \
		link->timers[timer_num].data.work_num  = _work_num; \
		strscpy(link->timers[timer_num].data.log,           \
			_log, SL_CORE_TIMER_LINK_LOG_SIZE);         \
	} while (0)

#define SL_CORE_INTR_INIT(_link, _intr_num, _work_num, _log)                             \
	do {                                                                             \
		typeof(_link)     link     = _link;                                      \
		typeof(_intr_num) intr_num = _intr_num;                                  \
											 \
		link->intrs[intr_num].flgs = sl_core_hw_intr_flgs[intr_num][link->num];  \
		link->intrs[intr_num].data.link     = link;                              \
		link->intrs[intr_num].data.intr_num = intr_num;                          \
		link->intrs[intr_num].data.work_num = _work_num;                         \
		strscpy(link->intrs[intr_num].data.log, _log, SL_CORE_HW_INTR_LOG_SIZE); \
	} while (0)

static int sl_core_data_link_init(struct sl_core_lgrp *core_lgrp, u8 link_num, struct sl_core_link *core_link)
{
	sl_core_log_dbg(core_link, LOG_NAME,
		"link init (link = 0x%p, lgrp = 0x%p)", core_link, core_lgrp);

	/* ----- general ----- */

	core_link->magic         = SL_CORE_LINK_MAGIC;
	core_link->num           = link_num;
	core_link->core_lgrp     = core_lgrp;
	core_link->an.fail_cause = SL_CORE_HW_AN_FAIL_CAUSE_NONE;
	spin_lock_init(&(core_link->data_lock));
	spin_lock_init(&(core_link->irq_data_lock));
	spin_lock_init(&(core_link->serdes.data_lock));

	/* ----- link ----- */

	spin_lock_init(&core_link->link.data_lock);
	spin_lock_init(&core_link->link.state_lock);

	timer_setup(&(core_link->timers[SL_CORE_TIMER_LINK_UP].timer),
		sl_core_timer_link_timeout, 0);
	SL_CORE_TIMER_INIT(core_link, SL_CORE_TIMER_LINK_UP,
		SL_CORE_WORK_LINK_UP_TIMEOUT, "link up");
	timer_setup(&(core_link->timers[SL_CORE_TIMER_LINK_UP_CHECK].timer),
		sl_core_timer_link_timeout, 0);
	SL_CORE_TIMER_INIT(core_link, SL_CORE_TIMER_LINK_UP_CHECK,
		SL_CORE_WORK_LINK_UP_CHECK, "link up check");

	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_LINK_UP,
		SL_CORE_WORK_LINK_UP_INTR, "link up");
	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER,
		SL_CORE_WORK_LINK_HIGH_SER_INTR, "link high SER");
	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION,
		SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR, "link llr max starvation");
	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED,
		SL_CORE_WORK_LINK_LLR_STARVED_INTR, "link llr starved");
	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_LINK_FAULT,
		SL_CORE_WORK_LINK_FAULT_INTR, "link fault");

	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_START]),
		sl_core_hw_an_up_start_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_START]),
		sl_core_hw_link_up_start_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP]),
		sl_core_hw_link_up_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_INTR]),
		sl_core_hw_link_up_intr_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_TIMEOUT]),
		sl_core_hw_link_up_timeout_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_CHECK]),
		sl_core_hw_link_up_check_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]),
		sl_core_hw_link_high_ser_intr_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]),
		sl_core_hw_link_llr_max_starvation_intr_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]),
		sl_core_hw_link_llr_starved_intr_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]),
		sl_core_hw_link_fault_intr_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_CANCEL]),
		sl_core_hw_link_up_cancel_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_FAIL]),
		sl_core_hw_link_up_fail_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_DOWN]),
		sl_core_hw_link_down_work);

	/* ----- pml recovery ----- */

	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]),
		  sl_core_hw_link_pml_rec_poll_work);

	/* ----- an ----- */

	spin_lock_init(&(core_link->an.data_lock));
	core_link->an.lp_caps_state = SL_CORE_LINK_LP_CAPS_NOT_RUNNING;

	timer_setup(&(core_link->timers[SL_CORE_TIMER_LINK_AN_LP_CAPS_GET].timer),
		sl_core_timer_link_timeout, 0);
	SL_CORE_TIMER_INIT(core_link, SL_CORE_TIMER_LINK_AN_LP_CAPS_GET,
		SL_CORE_WORK_LINK_AN_LP_CAPS_GET_TIMEOUT, "an lp caps get");

	SL_CORE_INTR_INIT(core_link, SL_CORE_HW_INTR_AN_PAGE_RECV, 0, "an page recv");

	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET]),
		sl_core_hw_an_lp_caps_get_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET_TIMEOUT]),
		sl_core_hw_an_lp_caps_get_timeout_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET_DONE]),
		sl_core_hw_an_lp_caps_get_done_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_UP]),
		sl_core_hw_an_up_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_AN_UP_DONE]),
		sl_core_hw_an_up_done_work);

	/* ----- fec ----- */

	timer_setup(&(core_link->timers[SL_CORE_TIMER_LINK_UP_FEC_SETTLE].timer),
		sl_core_timer_link_timeout, 0);
	SL_CORE_TIMER_INIT(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE,
		SL_CORE_WORK_LINK_UP_FEC_SETTLE, "link up fec settle");
	timer_setup(&(core_link->timers[SL_CORE_TIMER_LINK_UP_FEC_CHECK].timer),
		sl_core_timer_link_timeout, 0);
	SL_CORE_TIMER_INIT(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK,
		SL_CORE_WORK_LINK_UP_FEC_CHECK, "link up fec check");

	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_SETTLE]),
		sl_core_hw_link_up_fec_settle_work);
	INIT_WORK(&(core_link->work[SL_CORE_WORK_LINK_UP_FEC_CHECK]),
		sl_core_hw_link_up_fec_check_work);

	atomic_set(&core_link->an.retry_count, 0);

	/* ----- ald ----- */

	SL_HISTORY_INIT(&core_link->ald.history, core_link->ald.records);

	/* do very last thing */
	core_link->link.state = SL_CORE_LINK_STATE_UNCONFIGURED;
	sl_media_jack_led_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	return 0;
}

int sl_core_data_link_new(u8 ldev_num, u8 lgrp_num, u8 link_num)
{
	int                  rtn;
	struct sl_core_link *core_link;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;
	u8                   is_configuring;

	core_ldev = sl_core_ldev_get(ldev_num);
	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);
	spin_lock(&core_lgrp->data_lock);
	is_configuring = core_lgrp->is_configuring;
	spin_unlock(&core_lgrp->data_lock);
	if (is_configuring) {
		sl_core_log_err(core_lgrp, LOG_NAME, "lgrp is configuring");
		return -EBADRQC;
	}

	core_link = sl_core_link_get(ldev_num, lgrp_num, link_num);
	if (core_link) {
		sl_core_log_err(core_link, LOG_NAME, "exists (link = 0x%p)", core_link);
		return -EBADRQC;
	}

	core_link = kzalloc(sizeof(struct sl_core_link), GFP_KERNEL);
	if (core_link == NULL)
		return -ENOMEM;

	rtn = sl_core_data_link_init(core_lgrp, link_num, core_link);
	if (rtn != 0) {
		sl_core_log_err(core_link, LOG_NAME, "core_data_link_init failed [%d]", rtn);
		kfree(core_link);
		return rtn;
	}

	rtn = sl_core_hw_intr_hdlr_register(core_link);
	if (rtn != 0) {
		sl_core_log_err_trace(core_link, LOG_NAME, "core_hw_intr_hdlr_register failed [%d]", rtn);
		kfree(core_link);
		return rtn;
	}

	sl_core_hw_llr_link_init(core_link);

	if (core_ldev->ops.dmac_alloc) {
		rtn = core_ldev->ops.dmac_alloc(
			core_ldev->accessors.dmac,
			SL_CORE_HW_FEC_CNTRS_OFFSET,
			SL_CORE_HW_FEC_CNTRS_SIZE);
		if (rtn) {
			sl_core_log_err(core_link, LOG_NAME, "dmac_alloc failed [%d]", rtn);
			sl_core_hw_intr_hdlr_unregister(core_link);
			kfree(core_link);
			return rtn;
		}
	}

	sl_core_log_dbg(core_link, LOG_NAME, "new (link = 0x%p)", core_link);

#if defined(SL_TEST)
	sl_test_data_link_reset(ldev_num, lgrp_num, link_num);
	sl_test_data_fec_link_reset(ldev_num, lgrp_num, link_num);
#endif

	spin_lock(&core_links_lock);
	core_links[ldev_num][lgrp_num][link_num] = core_link;
	spin_unlock(&core_links_lock);

	return 0;
}

static void sl_core_data_link_free(struct sl_core_link *core_link)
{
	sl_core_log_dbg(core_link, LOG_NAME,
		"link free (link = 0x%p, lgrp = 0x%p)", core_link, core_link->core_lgrp);

	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_AN_LP_CAPS_GET);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_SETTLE);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_FEC_CHECK);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP);
	sl_core_timer_link_end(core_link, SL_CORE_TIMER_LINK_UP_CHECK);

	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET_TIMEOUT]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_AN_LP_CAPS_GET_DONE]));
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
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_CANCEL]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_DOWN]));

	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_UP);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_HIGH_SER);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_LLR_STARVED);
	sl_core_hw_intr_flgs_disable(core_link, SL_CORE_HW_INTR_LINK_FAULT);

	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_UP_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_HIGH_SER_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_MAX_STARVATION_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_LLR_STARVED_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_FAULT_INTR]));
	cancel_work_sync(&(core_link->work[SL_CORE_WORK_LINK_PML_REC_POLL]));

	sl_core_hw_intr_hdlr_unregister(core_link);
}

void sl_core_data_link_del(u8 ldev_num, u8 lgrp_num, u8 link_num)
{
	struct sl_core_link *core_link;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;
	u8                   is_configuring;

	core_ldev = sl_core_ldev_get(ldev_num);
	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);
	spin_lock(&core_lgrp->data_lock);
	is_configuring = core_lgrp->is_configuring;
	spin_unlock(&core_lgrp->data_lock);
	if (is_configuring) {
		sl_core_log_err(core_lgrp, LOG_NAME, "lgrp is configuring");
		return;
	}

	core_link = sl_core_link_get(ldev_num, lgrp_num, link_num);
	if (!core_link) {
		sl_core_log_dbg(NULL, LOG_NAME,
			"not found (ldev_num = %u, lgrp_num = %u, link_num = %u)",
			ldev_num, lgrp_num, link_num);
		return;
	}

	spin_lock(&core_links_lock);
	core_links[ldev_num][lgrp_num][link_num] = NULL;
	spin_unlock(&core_links_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "del (link = 0x%p)", core_link);

	sl_core_data_link_free(core_link);

	if (core_ldev->ops.dmac_free)
		core_ldev->ops.dmac_free(core_ldev->accessors.dmac);

	kfree(core_link);
}

struct sl_core_link *sl_core_data_link_get(u8 ldev_num, u8 lgrp_num, u8 link_num)
{
	struct sl_core_link *core_link;

	spin_lock(&core_links_lock);
	core_link = core_links[ldev_num][lgrp_num][link_num];
	spin_unlock(&core_links_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "get (link = 0x%p)", core_link);

	return core_link;
}

void sl_core_data_link_config_set(struct sl_core_link *core_link,
	struct sl_core_link_config *link_config)
{
	sl_core_log_dbg(core_link, LOG_NAME,
		"config set (flags = 0x%X, hpe_map = 0x%X, pause_map = 0x%X)",
		link_config->flags, link_config->hpe_map, link_config->pause_map);

	spin_lock(&core_link->data_lock);
	core_link->config = *link_config;
	if (!is_flag_set(core_link->config.flags, SL_LINK_CONFIG_OPT_AUTONEG_ENABLE))
		memset(core_link->core_lgrp->link_caps, 0, sizeof(core_link->core_lgrp->link_caps));
	spin_unlock(&core_link->data_lock);

	sl_core_data_link_state_set(core_link, SL_CORE_LINK_STATE_CONFIGURED);
}

int sl_core_data_link_settings(struct sl_core_link *core_link)
{
	struct sl_lgrp_config *lgrp_config;
	struct sl_link_caps   *link_caps;

	sl_core_log_dbg(core_link, LOG_NAME, "settings");

	lgrp_config = &(core_link->core_lgrp->config);
	link_caps   = &(core_link->core_lgrp->link_caps[core_link->num]);

	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - tech map  = 0x%08X", link_caps->tech_map);
	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - fec map   = 0x%08X", link_caps->fec_map);
	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - pause map = 0x%08X", link_caps->pause_map);
	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - hpe map   = 0x%08X", link_caps->hpe_map);
	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - furcation = %u", lgrp_config->furcation);
	sl_core_log_dbg(core_link, LOG_NAME,
			"settings - options   = %u", lgrp_config->options);

	/* abilities */
	if (hweight_long(link_caps->tech_map) != 1) {
		sl_core_log_err_trace(core_link, LOG_NAME, "settings - tech map invalid (map = 0x%08X)",
				      link_caps->tech_map);
		return -EINVAL;
	}
	if (hweight_long(link_caps->fec_map) > 1) {
		sl_core_log_err_trace(core_link, LOG_NAME, "settings - fec map invalid (map = 0x%08X)",
				      link_caps->fec_map);
		return -EINVAL;
	}

	/* PCS */
	core_link->pcs.settings.clock_period = sl_core_data_link_clock_period_get();
	if (SL_LGRP_CONFIG_TECH_DJ_800G & link_caps->tech_map) {
		core_link->pcs.settings.speed           = SL_LGRP_CONFIG_TECH_DJ_800G;
		core_link->pcs.settings.pcs_mode        = SL_CORE_HW_PCS_MODE_DJ_800G;
		core_link->pcs.settings.rx_active_lanes = SL_CORE_HW_ACTIVE_LANES_DJ_800G;
// FIXME: check these values
		if (is_flag_set(lgrp_config->options, SL_LGRP_CONFIG_OPT_FABRIC)) {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
			core_link->pcs.settings.tx_gearbox_credits         = 12;
			core_link->pcs.settings.cw_gap                     = 6;
		} else {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
			core_link->pcs.settings.tx_gearbox_credits         = 8;
			core_link->pcs.settings.cw_gap                     = 6;
		}
		if (sl_core_link_config_is_ald_enabled(core_link))
			core_link->pcs.settings.tx_gearbox_credits = 12;
	}
	if (SL_LGRP_CONFIG_TECH_DJ_400G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_DJ_400G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_DJ_400G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_DJ_400G(core_link->num);
// FIXME: check these values
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 8;
		core_link->pcs.settings.cw_gap                     = 6;
	}
	if (SL_LGRP_CONFIG_TECH_DJ_200G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_DJ_200G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_DJ_200G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_DJ_200G(core_link->num);
// FIXME: check these values
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 4;
		core_link->pcs.settings.cw_gap                     = 16;
	}
	if (SL_LGRP_CONFIG_TECH_CK_400G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_CK_400G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_CK_400G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_CK_400G;
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_CK_400G;
		if (is_flag_set(lgrp_config->options, SL_LGRP_CONFIG_OPT_FABRIC)) {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
			core_link->pcs.settings.tx_gearbox_credits         = 12;
			core_link->pcs.settings.cw_gap                     = 6;
		} else {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
			core_link->pcs.settings.tx_gearbox_credits         = 8;
			core_link->pcs.settings.cw_gap                     = 6;
		}
		if (sl_core_link_config_is_ald_enabled(core_link))
			core_link->pcs.settings.tx_gearbox_credits = 12;
	}
	if (SL_LGRP_CONFIG_TECH_CK_200G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_CK_200G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_CK_200G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_CK_200G(core_link->num);
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_CK_200G(core_link->num);
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 8;
		core_link->pcs.settings.cw_gap                     = 6;
	}
	if (SL_LGRP_CONFIG_TECH_CK_100G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_CK_100G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_CK_100G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_CK_100G(core_link->num);
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_CK_100G(core_link->num);
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 4;
		core_link->pcs.settings.cw_gap                     = 16;
	}
	if (SL_LGRP_CONFIG_TECH_BS_200G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_BS_200G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_BS_200G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_BS_200G;
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_BS_200G;
		if (is_flag_set(lgrp_config->options, SL_LGRP_CONFIG_OPT_FABRIC)) {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 0;
			core_link->pcs.settings.tx_gearbox_credits         = 12;
			core_link->pcs.settings.cw_gap                     = 6;
		} else {
			core_link->pcs.settings.tx_cdc_ready_level         = 8;
			core_link->pcs.settings.tx_en_pk_bw_limiter        = 0;
			core_link->pcs.settings.tx_gearbox_credits         = 8;
			if (is_flag_set(lgrp_config->options, SL_LGRP_CONFIG_OPT_R1))
				core_link->pcs.settings.cw_gap             = 24;
			else
				core_link->pcs.settings.cw_gap             = 6;
		}
		if (sl_core_link_config_is_ald_enabled(core_link))
			core_link->pcs.settings.tx_gearbox_credits = 12;
	}
	if (SL_LGRP_CONFIG_TECH_CD_100G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_CD_100G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_CD_100G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_CD_100G(core_link->num);
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_CD_100G(core_link->num);
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 4;
		core_link->pcs.settings.cw_gap                     = 6;
	}
	if (SL_LGRP_CONFIG_TECH_CD_50G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_CD_50G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_CD_50G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_CD_50G(core_link->num);
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_CD_50G(core_link->num);
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 1;
		core_link->pcs.settings.tx_gearbox_credits         = 2;
		core_link->pcs.settings.cw_gap                     = 12;
	}
	if (SL_LGRP_CONFIG_TECH_BJ_100G & link_caps->tech_map) {
		core_link->pcs.settings.speed                      = SL_LGRP_CONFIG_TECH_BJ_100G;
		core_link->pcs.settings.pcs_mode                   = SL_CORE_HW_PCS_MODE_BJ_100G;
		core_link->pcs.settings.rx_active_lanes            = SL_CORE_HW_ACTIVE_LANES_BJ_100G;
		core_link->pcs.settings.rx_am_lock_lanes           = SL_CORE_HW_AM_LOCK_LANES_BJ_100G;
		core_link->pcs.settings.tx_cdc_ready_level         = 8;
		core_link->pcs.settings.tx_en_pk_bw_limiter        = 0;
		core_link->pcs.settings.tx_gearbox_credits         = 8;
		core_link->pcs.settings.cw_gap                     = 6;
	}

	if (is_flag_set(lgrp_config->options, SL_LGRP_CONFIG_OPT_FABRIC)) {
		core_link->pcs.settings.mac_tx_credits = 8;
	} else {
		switch (lgrp_config->furcation) {
		case SL_MEDIA_FURCATION_X1:
			core_link->pcs.settings.mac_tx_credits = 8;
			break;
		case SL_MEDIA_FURCATION_X2:
			core_link->pcs.settings.mac_tx_credits = 4;
			break;
		case SL_MEDIA_FURCATION_X4:
			core_link->pcs.settings.mac_tx_credits = 2;
			break;
		}
	}

	switch (lgrp_config->furcation) {
	case SL_MEDIA_FURCATION_X1:
		core_link->pcs.settings.underrun_clr = 0;
		break;
	case SL_MEDIA_FURCATION_X2:
		core_link->pcs.settings.underrun_clr = (~(3 << (core_link->num * 2)) & 0xF);
		break;
	case SL_MEDIA_FURCATION_X4:
		core_link->pcs.settings.underrun_clr = (~(1 << core_link->num) & 0xF);
		break;
	}

	/* FEC */
	if (SL_LGRP_CONFIG_FEC_RS_LL & link_caps->fec_map) {
		core_link->pcs.settings.rs_mode  = SL_CORE_HW_RS_MODE_CORRECT;
		core_link->fec.settings.mode     = SL_LGRP_FEC_MODE_CORRECT;
		core_link->fec.settings.type     = SL_LGRP_CONFIG_FEC_RS_LL;
	} else if (SL_LGRP_CONFIG_FEC_RS & link_caps->fec_map) {
		core_link->pcs.settings.rs_mode  = SL_CORE_HW_RS_MODE_CORRECT;
		core_link->fec.settings.mode     = SL_LGRP_FEC_MODE_CORRECT;
		core_link->fec.settings.type     = SL_LGRP_CONFIG_FEC_RS;
	} else {
		core_link->pcs.settings.rs_mode  = SL_CORE_HW_RS_MODE_OFF;
		core_link->fec.settings.mode     = SL_LGRP_FEC_MODE_OFF;
		core_link->fec.settings.type     = 0;
	}

	core_link->fec.settings.up_settle_wait_ms = (core_link->config.fec_up_settle_wait_ms < 0) ?
		SL_CORE_HW_FEC_UP_SETTLE_WAIT_MS : core_link->config.fec_up_settle_wait_ms;
	core_link->fec.settings.up_check_wait_ms  = (core_link->config.fec_up_check_wait_ms < 0) ?
		SL_CORE_HW_FEC_UP_CHECK_WAIT_MS : core_link->config.fec_up_check_wait_ms;

	if (core_link->config.fec_up_ucw_limit < 0)
		core_link->fec.settings.up_ucw_limit =
			sl_ctrl_link_fec_limit_calc(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
			core_link->core_lgrp->num, core_link->num),
			SL_CTRL_LINK_FEC_UCW_MANT, SL_CTRL_LINK_FEC_UCW_EXP);
	else
		core_link->fec.settings.up_ucw_limit = core_link->config.fec_up_ucw_limit;

	if (core_link->config.fec_up_ccw_limit < 0)
		core_link->fec.settings.up_ccw_limit = 0;
	else
		core_link->fec.settings.up_ccw_limit = core_link->config.fec_up_ccw_limit;

	return 0;
}

void sl_core_data_link_timeouts(struct sl_core_link *core_link)
{
	sl_core_log_dbg(core_link, LOG_NAME, "timeouts");

	if (core_link->config.link_up_timeout_ms == 0) {
		sl_core_log_warn_trace(core_link, LOG_NAME,
			"timeouts - link up timeout is 0, setting to default");
		core_link->timers[SL_CORE_TIMER_LINK_UP].data.timeout_ms = 10000;
	} else {
		core_link->timers[SL_CORE_TIMER_LINK_UP].data.timeout_ms = core_link->config.link_up_timeout_ms;
	}

	core_link->timers[SL_CORE_TIMER_LINK_UP_CHECK].data.timeout_ms = 100;

	core_link->timers[SL_CORE_TIMER_LINK_UP_FEC_SETTLE].data.timeout_ms = core_link->fec.settings.up_settle_wait_ms;
	core_link->timers[SL_CORE_TIMER_LINK_UP_FEC_CHECK].data.timeout_ms  = core_link->fec.settings.up_check_wait_ms;
}

void sl_core_data_link_state_set(struct sl_core_link *core_link, u32 link_state)
{
	spin_lock(&core_link->link.state_lock);
	core_link->link.state = link_state;
	spin_unlock(&core_link->link.state_lock);

	sl_media_jack_led_set(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num);

	sl_core_log_dbg(core_link, LOG_NAME,
			"set (link_state = %u %s)",
			link_state, sl_core_link_state_str(link_state));
}

void sl_core_data_link_state_get(struct sl_core_link *core_link, u32 *link_state)
{
	spin_lock(&core_link->link.state_lock);
	*link_state = core_link->link.state;
	spin_unlock(&core_link->link.state_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"get (link_state = %u %s)",
			*link_state, sl_core_link_state_str(*link_state));
}

bool sl_core_data_link_is_state_canceling_or_timeout(struct sl_core_link *core_link)
{
	u32 link_state;

	sl_core_data_link_state_get(core_link, &link_state);

	return (link_state == SL_CORE_LINK_STATE_CANCELING || link_state == SL_CORE_LINK_STATE_TIMEOUT);
}

bool sl_core_data_is_link_state_going_up(struct sl_core_link *core_link)
{
	bool is_going_up;

	spin_lock(&core_link->link.state_lock);
	is_going_up = (core_link->link.state == SL_CORE_LINK_STATE_GOING_UP);
	spin_unlock(&core_link->link.state_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "is link state going up = %s",
			is_going_up ? "true" : "false");

	return is_going_up;
}

int sl_core_data_link_speed_get(struct sl_core_link *core_link, u32 *link_speed)
{
	u32 state;

	spin_lock(&core_link->link.state_lock);
	state = core_link->link.state;
	spin_unlock(&core_link->link.state_lock);

	spin_lock(&core_link->link.data_lock);
	*link_speed = core_link->pcs.settings.speed;
	spin_unlock(&core_link->link.data_lock);

	if ((state != SL_CORE_LINK_STATE_UP) && (state != SL_LINK_STATE_UP_DOWN_REQ)) {
		sl_core_log_warn_trace(core_link, LOG_NAME,
				       "get speed no link (state = %u %s)",
				       state, sl_core_link_state_str(state));
		return -ENOLINK;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "get speed = %u", *link_speed);

	return 0;
}

u16 sl_core_data_link_clocking_get(struct sl_core_link *core_link)
{
	u16 link_clocking;

	spin_lock(&core_link->link.data_lock);
	link_clocking = core_link->serdes.core_serdes_settings.clocking;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
		"get clocking = %u", link_clocking);

	return link_clocking;
}

void sl_core_data_link_info_map_clr(struct sl_core_link *core_link, u32 bit_num)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);

	if (bit_num == SL_CORE_INFO_MAP_NUM_BITS)
		bitmap_zero((unsigned long *)&(core_link->info_map), SL_CORE_INFO_MAP_NUM_BITS);
	else
		clear_bit(bit_num, (unsigned long *)&(core_link->info_map));

	sl_core_log_dbg(core_link, LOG_NAME,
		"clr info map 0x%016llX", core_link->info_map);

	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);
}

void sl_core_data_link_info_map_set(struct sl_core_link *core_link, u32 bit_num)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);

	set_bit(bit_num, (unsigned long *)&(core_link->info_map));

	sl_core_log_dbg(core_link, LOG_NAME,
		"set info map 0x%016llX", core_link->info_map);

	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);
}

u64 sl_core_data_link_info_map_get(struct sl_core_link *core_link)
{
	u64           info_map;
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	info_map = core_link->info_map;
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_core_log_dbg(core_link, LOG_NAME,
		"get info map 0x%016llX", info_map);

	return info_map;
}

void sl_core_data_link_is_last_down_new_set(struct sl_core_link *core_link, bool is_last_down_new)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.is_last_down_new = is_last_down_new;
	spin_unlock(&core_link->link.data_lock);
}

void sl_core_data_link_last_down_cause_map_set(struct sl_core_link *core_link, u64 down_cause_map)
{
	spin_lock(&core_link->link.data_lock);

	if (core_link->link.is_last_down_new) {
		core_link->link.last_down_entry_num++;
		if (core_link->link.last_down_entry_num >= SL_CTRL_LAST_DOWN_NUM_ENTRIES)
			core_link->link.last_down_entry_num = 0;

		core_link->link.last_down_cause_map[core_link->link.last_down_entry_num] = down_cause_map;
		core_link->link.last_down_time[core_link->link.last_down_entry_num]      = ktime_get_real_seconds();

		core_link->link.is_last_down_new = false;
	} else {
		/* If last down map includes command we don't want to add any additional bits. Command cause
		 * takes precedence over other bits. Any additional bits are not incremented in the counters.
		 */
		if (core_link->link.last_down_cause_map[core_link->link.last_down_entry_num] &
		    SL_LINK_DOWN_CAUSE_COMMAND) {
			sl_core_log_dbg(core_link, LOG_NAME,
					"last down cause map set command bit set (num = %u)",
					core_link->link.last_down_entry_num);
			spin_unlock(&core_link->link.data_lock);
			return;
		}

		core_link->link.last_down_cause_map[core_link->link.last_down_entry_num] |= down_cause_map;
	}

	sl_core_log_dbg(core_link, LOG_NAME,
			"last down cause map set (num = %u, down_cause_map = 0x%llX)",
			core_link->link.last_down_entry_num, down_cause_map);

	spin_unlock(&core_link->link.data_lock);

	sl_ctrl_link_cause_counter_inc(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
							core_link->core_lgrp->num, core_link->num), down_cause_map);

}

int sl_core_data_link_last_down_cause_map_info_get(struct sl_core_link *core_link,
						    u8                   entry_num,
						    u64                 *down_cause_map,
						    time64_t            *down_time)
{
	u8 actual_entry_num;

	spin_lock(&core_link->link.data_lock);

	if (entry_num > core_link->link.last_down_entry_num)
		actual_entry_num = SL_CTRL_LAST_DOWN_NUM_ENTRIES - (entry_num - core_link->link.last_down_entry_num);
	else
		actual_entry_num = core_link->link.last_down_entry_num - entry_num;

	sl_core_log_dbg(core_link, LOG_NAME,
			"last down cause map info get (entry_num = %u, last_down_num = %u, actual_num = %u",
			entry_num, core_link->link.last_down_entry_num, actual_entry_num);

	*down_cause_map = core_link->link.last_down_cause_map[actual_entry_num];
	*down_time      = core_link->link.last_down_time[actual_entry_num];

	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"last down cause map info get (down_cause_map = 0x%llX, down_time = %lld %ptTd %ptTt)",
			*down_cause_map, *down_time, down_time, down_time);

	return 0;
}

u64 sl_core_data_link_last_down_cause_map_get(struct sl_core_link *core_link)
{
	u64 down_cause_map;

	spin_lock(&core_link->link.data_lock);
	down_cause_map = core_link->link.last_down_cause_map[core_link->link.last_down_entry_num];
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"last down cause map get (down_cause_map = 0x%llX)", down_cause_map);

	return down_cause_map;
}

void sl_core_data_link_is_last_up_fail_new_set(struct sl_core_link *core_link, bool is_last_up_fail_new)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.is_last_up_fail_new = is_last_up_fail_new;
	spin_unlock(&core_link->link.data_lock);
}

void sl_core_data_link_last_up_fail_cause_map_set(struct sl_core_link *core_link, u64 up_fail_cause_map)
{
	spin_lock(&core_link->link.data_lock);

	if (core_link->link.is_last_up_fail_new) {
		core_link->link.last_up_fail_entry_num++;
		if (core_link->link.last_up_fail_entry_num >= SL_CTRL_LAST_UP_FAIL_NUM_ENTRIES)
			core_link->link.last_up_fail_entry_num = 0;

		core_link->link.last_up_fail_cause_map[core_link->link.last_up_fail_entry_num] = up_fail_cause_map;
		core_link->link.last_up_fail_time[core_link->link.last_up_fail_entry_num]      = ktime_get_real_seconds();

		core_link->link.is_last_up_fail_new = false;
	} else {
		core_link->link.last_up_fail_cause_map[core_link->link.last_up_fail_entry_num] |= up_fail_cause_map;
	}

	spin_unlock(&core_link->link.data_lock);

	sl_ctrl_link_cause_counter_inc(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
							core_link->core_lgrp->num, core_link->num), up_fail_cause_map);

	sl_core_log_dbg(core_link, LOG_NAME,
			"last up_fail cause map set (num = %u, up_fail_cause_map = 0x%llX)",
			core_link->link.last_up_fail_entry_num, up_fail_cause_map);
}

int sl_core_data_link_last_up_fail_cause_map_info_get(struct sl_core_link *core_link,
						       u8                   entry_num,
						       u64                 *up_fail_cause_map,
						       time64_t            *up_fail_time)
{
	u8 actual_entry_num;

	spin_lock(&core_link->link.data_lock);

	if (entry_num > core_link->link.last_up_fail_entry_num)
		actual_entry_num = SL_CTRL_LAST_UP_FAIL_NUM_ENTRIES - (entry_num - core_link->link.last_up_fail_entry_num);
	else
		actual_entry_num = core_link->link.last_up_fail_entry_num - entry_num;

	sl_core_log_dbg(core_link, LOG_NAME,
			"last up_fail cause map info get (entry_num = %u, last_up_fail_num = %u, actual_num = %u",
			entry_num, core_link->link.last_up_fail_entry_num, actual_entry_num);

	*up_fail_cause_map = core_link->link.last_up_fail_cause_map[actual_entry_num];
	*up_fail_time      = core_link->link.last_up_fail_time[actual_entry_num];

	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"last up_fail cause map info get (up_fail_cause_map = 0x%llX, up_fail_time = %lld %ptTd %ptTt)",
			*up_fail_cause_map, *up_fail_time, up_fail_time, up_fail_time);

	return 0;
}

u64 sl_core_data_link_last_up_fail_cause_map_get(struct sl_core_link *core_link)
{
	u64 up_fail_cause_map;

	spin_lock(&core_link->link.data_lock);
	up_fail_cause_map = core_link->link.last_up_fail_cause_map[core_link->link.last_up_fail_entry_num];
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"last up_fail cause map get (up_fail_cause_map = 0x%llX)", up_fail_cause_map);

	return up_fail_cause_map;
}

void sl_core_data_link_ccw_warn_limit_crossed_set(struct sl_core_link *core_link, bool is_limit_crossed)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.is_ccw_warn_limit_crossed = is_limit_crossed;
	core_link->link.last_ccw_warn_limit_crossed_time  = ktime_get_real_seconds();
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
		"ccw warn limit crossed set (is_limit_crossed = %d %s)", core_link->link.is_ccw_warn_limit_crossed,
		core_link->link.is_ccw_warn_limit_crossed ? "yes":"no");
}

int sl_core_data_link_ccw_warn_limit_crossed_get(struct sl_core_link *core_link, bool *is_limit_crossed,
						 time64_t *limit_crossed_time)
{
	spin_lock(&core_link->link.data_lock);
	*is_limit_crossed = core_link->link.is_ccw_warn_limit_crossed;
	*limit_crossed_time = core_link->link.last_ccw_warn_limit_crossed_time;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"ccw warn limit crossed get (is_limit_crossed = %d %s)", *is_limit_crossed,
			*is_limit_crossed ? "yes":"no");

	return 0;
}

void sl_core_data_link_ucw_warn_limit_crossed_set(struct sl_core_link *core_link, bool is_limit_crossed)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.is_ucw_warn_limit_crossed = is_limit_crossed;
	core_link->link.last_ucw_warn_limit_crossed_time  = ktime_get_real_seconds();
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
		"ucw warn limit crossed set (is_limit_crossed = %d %s)", core_link->link.is_ucw_warn_limit_crossed,
		core_link->link.is_ucw_warn_limit_crossed ? "yes":"no");
}

int sl_core_data_link_ucw_warn_limit_crossed_get(struct sl_core_link *core_link, bool *is_limit_crossed,
						 time64_t *limit_crossed_time)
{
	spin_lock(&core_link->link.data_lock);
	*is_limit_crossed = core_link->link.is_ucw_warn_limit_crossed;
	*limit_crossed_time = core_link->link.last_ucw_warn_limit_crossed_time;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
			"ucw warn limit crossed get (is_limit_crossed = %d %s)", *is_limit_crossed,
			*is_limit_crossed ? "yes":"no");

	return 0;
}

u32 sl_core_data_link_fec_mode_get(struct sl_core_link *core_link)
{
	u32 fec_mode;

	spin_lock(&core_link->link.data_lock);
	fec_mode = core_link->fec.settings.mode;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
		"fec_mode get = %u %s", fec_mode, sl_lgrp_fec_mode_str(fec_mode));

	return fec_mode;
}

u32 sl_core_data_link_fec_type_get(struct sl_core_link *core_link)
{
	u32 fec_type;

	spin_lock(&core_link->link.data_lock);
	fec_type = core_link->fec.settings.type;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME,
		"fec_type get = %u %s", fec_type, sl_lgrp_config_fec_str(fec_type));

	return fec_type;
}

u32 sl_core_data_link_an_lp_caps_state_get(struct sl_core_link *core_link)
{
	u32 lp_caps_state;

	spin_lock(&core_link->an.data_lock);
	lp_caps_state = core_link->an.lp_caps_state;
	spin_unlock(&core_link->an.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "lp caps state get (lp_caps_state = %u %s)",
		lp_caps_state, sl_link_an_lp_caps_state_str(lp_caps_state));

	return lp_caps_state;
}

void sl_core_data_link_an_lp_caps_state_set(struct sl_core_link *core_link, u32 lp_caps_state)
{
	spin_lock(&core_link->an.data_lock);
	core_link->an.lp_caps_state = lp_caps_state;
	spin_unlock(&core_link->an.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "lp caps state set (lp_caps_state = %u %s)",
		lp_caps_state, sl_link_an_lp_caps_state_str(lp_caps_state));
}

int sl_core_data_link_an_fail_cause_get(struct sl_core_link *core_link, u32 *fail_cause, time64_t *fail_time)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	*fail_cause = core_link->an.fail_cause;
	*fail_time  = core_link->an.fail_time;
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_core_log_dbg(core_link, LOG_NAME, "an fail cause get (fail_cause = %u %s)",
			*fail_cause, sl_core_link_an_fail_cause_str(*fail_cause));

	return 0;
}

void sl_core_data_link_an_fail_cause_set(struct sl_core_link *core_link, u32 fail_cause)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	core_link->an.fail_cause = fail_cause;
	core_link->an.fail_time  = ktime_get_real_seconds();
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_ctrl_link_an_cause_counter_inc(sl_ctrl_link_get(core_link->core_lgrp->core_ldev->num,
							   core_link->core_lgrp->num, core_link->num),
					  fail_cause);

	sl_core_log_dbg(core_link, LOG_NAME, "an fail cause set (fail_cause = %u %s)",
		fail_cause, sl_core_link_an_fail_cause_str(fail_cause));
}

u32 sl_core_data_link_an_retry_count_get(struct sl_core_link *core_link)
{
	u32 retry_count;

	retry_count = atomic_read(&core_link->an.retry_count);

	sl_core_log_dbg(core_link, LOG_NAME, "an retry count get (retry_count = %u)", retry_count);

	return retry_count;
}

u32 sl_core_data_link_config_flags_get(struct sl_core_link *core_link)
{
	u32 flags;

	spin_lock(&core_link->data_lock);
	flags = core_link->config.flags;
	spin_unlock(&core_link->data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "config flags get (flags = 0x%X)", flags);

	return flags;
}

int sl_core_data_link_ald_is_degraded(struct sl_core_link *core_link, u8 state, bool *is_degraded)
{
	*is_degraded = false;

	switch (state) {
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_400G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_800G:
		goto out;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_100G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_50G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_100G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_400G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_200G:
		*is_degraded = true;
		goto out;
	default:
		sl_core_log_err(core_link, LOG_NAME, "ald is degraded state invalid (state = %u %s, is_degraded = %s)",
				state, sl_core_link_ald_degrade_state_str(state), *is_degraded ? "true" : "false");
		return -EINVAL;
	}

out:
	sl_core_log_dbg(core_link, LOG_NAME, "ald is degraded (state = %u %s, is_degraded = %s)",
			state, sl_core_link_ald_degrade_state_str(state), *is_degraded ? "true" : "false");

	return 0;
}

int sl_core_data_link_ald_is_tx_degraded(struct sl_core_link *core_link, bool *is_tx_degraded)
{
	u8 tx_state;

	sl_core_hw_link_ald_tx_state_get(core_link, &tx_state);

	return sl_core_data_link_ald_is_degraded(core_link, tx_state, is_tx_degraded);
}

int sl_core_data_link_ald_is_rx_degraded(struct sl_core_link *core_link, bool *is_rx_degraded)
{
	u8 rx_state;

	sl_core_hw_link_ald_rx_state_get(core_link, &rx_state);

	return sl_core_data_link_ald_is_degraded(core_link, rx_state, is_rx_degraded);
}

int sl_core_data_link_ald_speed_decode(struct sl_core_link *core_link, u8 state, u16 *speed_gbps)
{
	*speed_gbps = 0;

	switch (state) {
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_200G:
		*speed_gbps = 200;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_100G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_100G:
		*speed_gbps = 100;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_50G:
		*speed_gbps = 50;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_400G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_400G:
		*speed_gbps = 400;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_800G:
		*speed_gbps = 800;
		break;
	default:
		sl_core_log_err(core_link, LOG_NAME, "ald speed decode invalid (state = %u %s)",
				state, sl_core_link_ald_degrade_state_str(state));
		return -EINVAL;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "ald speed decode (speed_gbps = %u)", *speed_gbps);

	return 0;
}

int sl_core_data_link_ald_tx_link_speed_get(struct sl_core_link *core_link, u16 *tx_link_speed_gbps)
{
	int rtn;
	u8  tx_state;

	sl_core_hw_link_ald_tx_state_get(core_link, &tx_state);

	sl_core_log_dbg(core_link, LOG_NAME, "ald tx link speed get (tx_state = %u %s)", tx_state,
			sl_core_link_ald_degrade_state_str(tx_state));

	rtn = sl_core_data_link_ald_speed_decode(core_link, tx_state, tx_link_speed_gbps);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "ald tx link speed get decode failed (tx_link_speed_gbps = %u) [%d]",
				      *tx_link_speed_gbps, rtn);
		return rtn;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "ald tx link speed get (tx_link_speed_gbps = %u)", *tx_link_speed_gbps);

	return 0;
}

int sl_core_data_link_ald_rx_link_speed_get(struct sl_core_link *core_link, u16 *rx_link_speed_gbps)
{
	int rtn;
	u8  rx_state;

	sl_core_hw_link_ald_rx_state_get(core_link, &rx_state);

	sl_core_log_dbg(core_link, LOG_NAME, "ald rx link speed get (rx_state = %u %s)",
			rx_state, sl_core_link_ald_degrade_state_str(rx_state));

	rtn = sl_core_data_link_ald_speed_decode(core_link, rx_state, rx_link_speed_gbps);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "ald rx link speed get decode failed (rx_link_speed_gbps = %u) [%d]",
				      *rx_link_speed_gbps, rtn);
		return rtn;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "ald rx link speed get (rx_link_speed_gbps = %u)", *rx_link_speed_gbps);

	return 0;
}

int sl_core_data_link_pml_rec_attempts_get(struct sl_core_link *core_link, int *attempts)
{
	*attempts = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_ATTEMPTS]);

	return 0;
}

int sl_core_data_link_pml_rec_successes_get(struct sl_core_link *core_link, int *successes)
{
	*successes = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_SUCCESSES]);

	return 0;
}

int sl_core_data_link_pml_rec_link_fault_cause_get(struct sl_core_link *core_link, int *fault_cause)
{
	*fault_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_LOCAL_FAULT_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_link_down_cause_get(struct sl_core_link *core_link, int *down_cause)
{
	*down_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_DOWN_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_link_remote_fault_cause_get(struct sl_core_link *core_link, int *remote_fault_cause)
{
	*remote_fault_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_REMOTE_FAULT_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_link_fault_failed_cause_get(struct sl_core_link *core_link, int *fault_failed_cause)
{
	*fault_failed_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_LOCAL_FAULT_FAILED_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_link_down_failed_cause_get(struct sl_core_link *core_link, int *down_failed_cause)
{
	*down_failed_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_DOWN_FAILED_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_link_remote_fault_failed_cause_get(struct sl_core_link *core_link, int *remote_fault_failed_cause)
{
	*remote_fault_failed_cause = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_LINK_REMOTE_FAULT_FAILED_CAUSE]);

	return 0;
}

int sl_core_data_link_pml_rec_rate_limit_exceeded_get(struct sl_core_link *core_link, int *rate_limit_exceeded)
{
	*rate_limit_exceeded = atomic_read(&core_link->pml_rec.pml_rec_info.pml_rec_counters[SL_LINK_PML_REC_RATE_LIMIT_EXCEEDED]);

	return 0;
}

int sl_core_data_link_fec_up_settle_wait_ms_get(struct sl_core_link *core_link, u32 *fec_settle_wait_ms)
{
	spin_lock(&core_link->link.data_lock);
	*fec_settle_wait_ms = core_link->fec.settings.up_settle_wait_ms;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "get (fec_settle_wait_ms = %u)", *fec_settle_wait_ms);

	return 0;
}

int sl_core_data_link_fec_up_check_wait_ms_get(struct sl_core_link *core_link, u32 *fec_check_wait_ms)
{
	spin_lock(&core_link->link.data_lock);
	*fec_check_wait_ms = core_link->fec.settings.up_check_wait_ms;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "get (fec_check_wait_ms = %u)", *fec_check_wait_ms);

	return 0;
}

int sl_core_data_link_fec_up_ucw_limit_get(struct sl_core_link *core_link, s32 *fec_up_ucw_limit)
{
	spin_lock(&core_link->link.data_lock);
	*fec_up_ucw_limit = core_link->fec.settings.up_ucw_limit;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "get (fec_up_ucw_limit = %d)", *fec_up_ucw_limit);

	return 0;
}

int sl_core_data_link_fec_up_ccw_limit_get(struct sl_core_link *core_link, s32 *fec_up_ccw_limit)
{
	spin_lock(&core_link->link.data_lock);
	*fec_up_ccw_limit = core_link->fec.settings.up_ccw_limit;
	spin_unlock(&core_link->link.data_lock);

	sl_core_log_dbg(core_link, LOG_NAME, "get (fec_up_ccw_limit = %d)", *fec_up_ccw_limit);

	return 0;
}

void sl_core_data_link_pml_rec_last_down_cause_map_set(struct sl_core_link *core_link, u64 cause)
{
	unsigned long irq_flags;
	u64           cause_map;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	core_link->pml_rec.pml_rec_last_down_cause_map |= cause;
	cause_map = core_link->pml_rec.pml_rec_last_down_cause_map;
	core_link->pml_rec.pml_rec_last_down_time = ktime_get_real_seconds();
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_core_log_dbg(core_link, LOG_NAME, "pml rec last down cause map set (cause_map = 0x%016llX)", cause_map);
}

int sl_core_data_link_pml_rec_last_down_cause_map_get(struct sl_core_link *core_link, u64 *pml_rec_last_down_cause_map)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	*pml_rec_last_down_cause_map = core_link->pml_rec.pml_rec_last_down_cause_map;
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_core_log_dbg(core_link, LOG_NAME,
			"pml rec last down cause map get (cause_map = 0x%016llX)", *pml_rec_last_down_cause_map);

	return 0;
}

int sl_core_data_link_pml_rec_last_down_cause_map_info_get(struct sl_core_link *core_link,
							   u64 *pml_rec_last_down_cause_map,
							   time64_t *pml_rec_last_down_time)
{
	unsigned long irq_flags;

	spin_lock_irqsave(&core_link->irq_data_lock, irq_flags);
	*pml_rec_last_down_cause_map = core_link->pml_rec.pml_rec_last_down_cause_map;
	*pml_rec_last_down_time = core_link->pml_rec.pml_rec_last_down_time;
	spin_unlock_irqrestore(&core_link->irq_data_lock, irq_flags);

	sl_core_log_dbg(core_link, LOG_NAME,
			"pml rec last down cause map get (cause_map = 0x%016llX)", *pml_rec_last_down_cause_map);

	return 0;
}

void sl_core_data_link_pml_rec_last_down_cause_cntr_inc(struct sl_core_link *core_link)
{
	u64 pml_rec_last_down_cause_map;

	sl_core_log_dbg(core_link, LOG_NAME, "pml rec last down cause cntr inc");

	sl_core_data_link_pml_rec_last_down_cause_map_get(core_link, &pml_rec_last_down_cause_map);

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_LOCAL_FAULT)
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters
			   [SL_LINK_PML_REC_LINK_LOCAL_FAULT_FAILED_CAUSE]);

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_LINK_DOWN)
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters
			   [SL_LINK_PML_REC_LINK_DOWN_FAILED_CAUSE]);

	if (pml_rec_last_down_cause_map & PML_REC_DOWN_CAUSE_REMOTE_FAULT)
		atomic_inc(&core_link->pml_rec.pml_rec_info.pml_rec_counters
			   [SL_LINK_PML_REC_LINK_REMOTE_FAULT_FAILED_CAUSE]);
}

static const char * const sl_core_data_link_pml_rec_down_cause_strings[] = {
	[PML_REC_DOWN_CAUSE_LINK_DOWN]    = "link-down",
	[PML_REC_DOWN_CAUSE_LOCAL_FAULT]  = "lcl-fault",
	[PML_REC_DOWN_CAUSE_REMOTE_FAULT] = "rmt-fault",
};

static const struct sl_str_map sl_core_data_link_pml_rec_down_cause_str_map = {
	.strings     = sl_core_data_link_pml_rec_down_cause_strings,
	.num_strings = ARRAY_SIZE(sl_core_data_link_pml_rec_down_cause_strings),
};

int sl_core_data_link_pml_rec_down_cause_map_str(unsigned long cause_map, char *cause_str, unsigned int cause_str_size)
{
	return sl_str_map_create(cause_map,
				 &sl_core_data_link_pml_rec_down_cause_str_map,
				 cause_str, cause_str_size);
}

void sl_core_data_link_high_ser_time_set(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.high_ser_time = ktime_get_real_seconds();
	sl_core_log_dbg(core_link, LOG_NAME, "high ser time set (time = %lld %ptTd %ptTt)",
			core_link->link.high_ser_time, &core_link->link.high_ser_time, &core_link->link.high_ser_time);
	spin_unlock(&core_link->link.data_lock);
}

void sl_core_data_link_high_ser_time_clr(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.high_ser_time = 0;
	sl_core_log_dbg(core_link, LOG_NAME, "high ser time clr (time = %lld %ptTd %ptTt)",
			core_link->link.high_ser_time, &core_link->link.high_ser_time, &core_link->link.high_ser_time);
	spin_unlock(&core_link->link.data_lock);
}

int sl_core_data_link_high_ser_time_get(struct sl_core_link *core_link, time64_t *high_ser_time)
{
	spin_lock(&core_link->link.data_lock);
	*high_ser_time = core_link->link.high_ser_time;
	sl_core_log_dbg(core_link, LOG_NAME, "high ser time get (time = %lld %ptTd %ptTt)",
			core_link->link.high_ser_time, &core_link->link.high_ser_time, &core_link->link.high_ser_time);
	spin_unlock(&core_link->link.data_lock);

	return 0;
}

void sl_core_data_link_llr_max_starvation_time_set(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.llr_max_starvation_time = ktime_get_real_seconds();
	sl_core_log_dbg(core_link, LOG_NAME, "llr max starvation time set (time = %lld %ptTd %ptTt)",
			core_link->link.llr_max_starvation_time, &core_link->link.llr_max_starvation_time,
			&core_link->link.llr_max_starvation_time);
	spin_unlock(&core_link->link.data_lock);
}

void sl_core_data_link_llr_max_starvation_time_clr(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.llr_max_starvation_time = 0;
	sl_core_log_dbg(core_link, LOG_NAME, "llr max starvation time clr (time = %lld %ptTd %ptTt)",
			core_link->link.llr_max_starvation_time, &core_link->link.llr_max_starvation_time,
			&core_link->link.llr_max_starvation_time);
	spin_unlock(&core_link->link.data_lock);
}

int sl_core_data_link_llr_max_starvation_time_get(struct sl_core_link *core_link, time64_t *llr_max_starvation_time)
{
	spin_lock(&core_link->link.data_lock);
	*llr_max_starvation_time = core_link->link.llr_max_starvation_time;
	sl_core_log_dbg(core_link, LOG_NAME, "llr max starvation time get (time = %lld %ptTd %ptTt)",
			core_link->link.llr_max_starvation_time, &core_link->link.llr_max_starvation_time,
			&core_link->link.llr_max_starvation_time);
	spin_unlock(&core_link->link.data_lock);

	return 0;
}

void sl_core_data_link_llr_starved_time_set(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.llr_starved_time = ktime_get_real_seconds();
	sl_core_log_dbg(core_link, LOG_NAME, "llr starve time set (time = %lld %ptTd %ptTt)",
			core_link->link.llr_starved_time, &core_link->link.llr_starved_time,
			&core_link->link.llr_starved_time);
	spin_unlock(&core_link->link.data_lock);
}

void sl_core_data_link_llr_starved_time_clr(struct sl_core_link *core_link)
{
	spin_lock(&core_link->link.data_lock);
	core_link->link.llr_starved_time = 0;
	sl_core_log_dbg(core_link, LOG_NAME, "llr starve time clr (time = %lld %ptTd %ptTt)",
			core_link->link.llr_starved_time, &core_link->link.llr_starved_time,
			&core_link->link.llr_starved_time);
	spin_unlock(&core_link->link.data_lock);
}

int sl_core_data_link_llr_starved_time_get(struct sl_core_link *core_link, time64_t *llr_starved_time)
{
	spin_lock(&core_link->link.data_lock);
	*llr_starved_time = core_link->link.llr_starved_time;
	sl_core_log_dbg(core_link, LOG_NAME, "llr starve time get (time = %lld %ptTd %ptTt)",
			core_link->link.llr_starved_time, &core_link->link.llr_starved_time,
			&core_link->link.llr_starved_time);
	spin_unlock(&core_link->link.data_lock);

	return 0;
}

int sl_core_data_link_ald_tx_available_map_decode(struct sl_core_link *core_link,
						  u8 tx_state, u8 tx_lane, u8 *available_map)
{
	/* Initialize as all lanes available so consumers don't falsely detect a degrade. */
	*available_map = 0xF;

	switch (tx_state) {
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_400G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_800G:
		*available_map = 0xF;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_100G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_200G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_400G:
		if (tx_lane != 0 && tx_lane != 2) {
			sl_core_log_err(core_link, LOG_NAME,
					"ald available map decode invalid (tx_state = %u %s, tx_lane = %u)",
					tx_state, sl_core_link_ald_degrade_state_str(tx_state), tx_lane);
			return -EINVAL;
		}

		*available_map = 0x3 << tx_lane;
		break;
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_50G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_100G:
	case SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_200G:
		if (tx_lane >= 4) {
			sl_core_log_err(core_link, LOG_NAME,
					"ald available map decode invalid (tx_state = %u %s, tx_lane = %u)",
					tx_state, sl_core_link_ald_degrade_state_str(tx_state), tx_lane);
			return -EINVAL;
		}

		*available_map = BIT(tx_lane);
		break;
	default:
		sl_core_log_err(core_link, LOG_NAME,
				"ald available map decode invalid (tx_state = %u %s, tx_lane = %u, available_map = 0x%02X)",
				tx_state, sl_core_link_ald_degrade_state_str(tx_state), tx_lane, *available_map);
		return -EINVAL;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "ald available map decode (available_map = 0x%02X)", *available_map);

	return 0;
}

int sl_core_data_link_ald_tx_available_map_get(struct sl_core_link *core_link, u8 *tx_available_map)
{
	int                               rtn;
	struct sl_core_hw_link_ald_status status;

	sl_core_hw_link_ald_status_get(core_link, &status);

	sl_core_log_dbg(core_link, LOG_NAME,
			"ald tx available map get (state = %u %s, tx_lane = %u)",
			status.tx_state, sl_core_link_ald_degrade_state_str(status.tx_state), status.tx_lane);

	rtn = sl_core_data_link_ald_tx_available_map_decode(core_link, status.tx_state, status.tx_lane,
							    tx_available_map);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME,
				      "ald tx available map get decode failed [%d]", rtn);
		return rtn;
	}

	sl_core_log_dbg(core_link, LOG_NAME, "ald tx available map get (tx_available_map = 0x%02X)", *tx_available_map);

	return 0;
}

void sl_core_data_link_ald_rx_available_map_get(struct sl_core_link *core_link, u8 *rx_available_map)
{
	sl_core_hw_link_ald_rx_pls_available_get(core_link, rx_available_map);

	sl_core_log_dbg(core_link, LOG_NAME, "ald rx available map get (rx_available_map = 0x%02X)", *rx_available_map);
}
