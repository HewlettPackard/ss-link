// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/spinlock.h>
#include <linux/errno.h>
#include <linux/string.h>

#include "sl_asic.h"
#include "sl_log.h"
#include "core/sl_core_link.h"
#include "core/sl_core_link_fec.h"
#include "sl_test_data_fec.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_TEST_LOG_NAME

struct sl_test_data_fec {
	spinlock_t lock;
	struct sl_core_link_fec_cw_cntrs increments;
	struct sl_core_link_fec_cw_cntrs counters;
};

static struct sl_test_data_fec
	sl_test_data_fec_links[SL_ASIC_MAX_LDEVS][SL_ASIC_MAX_LGRPS][SL_ASIC_MAX_LINKS];

static int sl_test_data_fec_get(u8 ldev_num, u8 lgrp_num, u8 link_num,
				struct sl_test_data_fec **data)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "fec data get (ldev_num = %u, lgrp_num = %u, link_num = %u)",
		   ldev_num, lgrp_num, link_num);

	*data = &sl_test_data_fec_links[ldev_num][lgrp_num][link_num];

	return 0;
}

int sl_test_data_fec_cntrs_set(u8 ldev_num, u8 lgrp_num, u8 link_num,
			       const struct sl_core_link_fec_cw_cntrs *increments)
{
	int                      rtn;
	struct sl_test_data_fec *data;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "fec cntrs set (ldev_num = %u, lgrp_num = %u, link_num = %u)",
		   ldev_num, lgrp_num, link_num);

	if (!increments) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "fec cntrs set invalid increments pointer");
		return -EINVAL;
	}

	rtn = sl_test_data_fec_get(ldev_num, lgrp_num, link_num, &data);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "fec cntrs set data get failed [%d]", rtn);
		return rtn;
	}

	spin_lock(&data->lock);
	data->increments = *increments;
	spin_unlock(&data->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "fec cntrs set");
	return 0;
}

int sl_test_data_fec_cw_cntrs_get(struct sl_core_link *core_link,
				  struct sl_core_link_fec_cw_cntrs *cntrs)
{
	unsigned long            flags;
	struct sl_test_data_fec *data;
	int                      rtn;

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "fec cw cntrs get");

	if (!core_link || !cntrs) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME, "fec cw cntrs get invalid argument");
		return -EINVAL;
	}

	rtn = sl_test_data_fec_get(core_link->core_lgrp->core_ldev->num,
				   core_link->core_lgrp->num, core_link->num, &data);
	if (rtn) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME,
			   "fec cw cntrs get data get failed [%d]", rtn);
		return rtn;
	}

	spin_lock_irqsave(&data->lock, flags);
	data->counters.ucw += data->increments.ucw;
	data->counters.ccw += data->increments.ccw;
	data->counters.gcw += data->increments.gcw;
	*cntrs = data->counters;
	spin_unlock_irqrestore(&data->lock, flags);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "fec cw cntrs get (ucw = %llu, ccw = %llu, gcw = %llu)",
		   cntrs->ucw, cntrs->ccw, cntrs->gcw);

	return 0;
}

void sl_test_data_fec_link_reset(u8 ldev_num, u8 lgrp_num, u8 link_num)
{
	unsigned long            flags;
	struct sl_test_data_fec *data;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "fec link reset (ldev_num = %u, lgrp_num = %u, link_num = %u)",
		   ldev_num, lgrp_num, link_num);

	if (ldev_num >= SL_ASIC_MAX_LDEVS || lgrp_num >= SL_ASIC_MAX_LGRPS ||
	    link_num >= SL_ASIC_MAX_LINKS) {
		sl_log_warn(NULL, LOG_BLOCK, LOG_NAME,
			    "fec link reset invalid location "
			    "(ldev_num = %u, lgrp_num = %u, link_num = %u)",
			    ldev_num, lgrp_num, link_num);
		return;
	}

	data = &sl_test_data_fec_links[ldev_num][lgrp_num][link_num];
	spin_lock_irqsave(&data->lock, flags);
	memset(&data->increments, 0, sizeof(data->increments));
	memset(&data->counters, 0, sizeof(data->counters));
	spin_unlock_irqrestore(&data->lock, flags);
}

void sl_test_data_fec_init(void)
{
	int ldev_num;
	int lgrp_num;
	int link_num;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "fec init");

	memset(sl_test_data_fec_links, 0, sizeof(sl_test_data_fec_links));

	for (ldev_num = 0; ldev_num < SL_ASIC_MAX_LDEVS; ldev_num++) {
		for (lgrp_num = 0; lgrp_num < SL_ASIC_MAX_LGRPS; lgrp_num++) {
			for (link_num = 0; link_num < SL_ASIC_MAX_LINKS; link_num++)
				spin_lock_init(&sl_test_data_fec_links[ldev_num][lgrp_num][link_num].lock);
		}
	}
}

void sl_test_data_fec_exit(void)
{
	int ldev_num;
	int lgrp_num;
	int link_num;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "fec exit");

	for (ldev_num = 0; ldev_num < SL_ASIC_MAX_LDEVS; ldev_num++) {
		for (lgrp_num = 0; lgrp_num < SL_ASIC_MAX_LGRPS; lgrp_num++) {
			for (link_num = 0; link_num < SL_ASIC_MAX_LINKS; link_num++)
				sl_test_data_fec_link_reset(ldev_num, lgrp_num, link_num);
		}
	}
}
