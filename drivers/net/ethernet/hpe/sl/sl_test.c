// SPDX-License-Identifier: GPL-2.0
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#include <linux/module.h>

#include <linux/hpe/sl/sl_test.h>

#include "sl_ldev.h"
#include "sl_lgrp.h"
#include "sl_link.h"
#include "sl_log.h"

#include "sl_ctrl_ldev.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_link.h"

#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "media/sl_media_jack.h"

#include "test/sl_core_test_an.h"
#include "test/sl_test_data.h"
#include "test/sl_test_data_fec.h"
#include "test/sl_test_data_media.h"
#include "test/sl_media_test_str.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_TEST_LOG_NAME

int sl_test_an_fake_caps_set(struct sl_link *link, struct sl_link_caps *caps)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "an fake caps set");

	rtn = sl_link_check(link);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "an fake caps set link check failed [%d]", rtn);
		return rtn;
	}

	if (!caps) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "an fake caps set invalid caps pointer");
		return -EINVAL;
	}

	rtn = sl_core_test_an_caps_set(link, caps);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "an fake caps set failed [%d]", rtn);
		return rtn;
	}

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "an fake caps set");

	return 0;
}
EXPORT_SYMBOL(sl_test_an_fake_caps_set);

int sl_test_ldev_feature_set(struct sl_ldev *ldev, const unsigned long *options)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "ldev feature set");

	if (!options) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "ldev feature set invalid options pointer");
		return -EINVAL;
	}

	rtn = sl_ldev_check(ldev);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "ldev feature set ldev check failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_test_data_ldev_feature_set(ldev->num, options);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "ldev feature set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
EXPORT_SYMBOL(sl_test_ldev_feature_set);

int sl_test_lgrp_feature_set(struct sl_lgrp *lgrp, const unsigned long *options)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "lgrp feature set");

	if (!options) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "lgrp feature set invalid options pointer");
		return -EINVAL;
	}

	rtn = sl_lgrp_check(lgrp);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "lgrp feature set lgrp check failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_test_data_lgrp_feature_set(lgrp->ldev_num, lgrp->num, options);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "lgrp feature set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
EXPORT_SYMBOL(sl_test_lgrp_feature_set);

int sl_test_media_feature_set(struct sl_media_jack *media_jack, const unsigned long *options)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media feature set");

	if (!options) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME,
			   "media feature set invalid options pointer");
		return -EINVAL;
	}

	rtn = sl_test_data_media_jack_check(media_jack);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME,
			   "media feature set jack check failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_test_data_media_feature_set(media_jack->media_ldev->num, media_jack->num, options);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media feature set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
EXPORT_SYMBOL(sl_test_media_feature_set);

int sl_test_link_feature_set(struct sl_link *link, const unsigned long *options)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "link feature set");

	if (!options) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "link feature set invalid options pointer");
		return -EINVAL;
	}

	rtn = sl_link_check(link);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "link feature set link check failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_test_data_link_feature_set(link->ldev_num, link->lgrp_num, link->num, options);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "link feature set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
EXPORT_SYMBOL(sl_test_link_feature_set);

int sl_test_media_cable_state_set(struct sl_media_jack *media_jack, u8 state)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media cable state set (state = %u %s)", state,
		   sl_media_jack_cable_state_str(state));

	rtn = sl_test_data_media_cable_state_set(media_jack, state);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME,
			   "media cable state set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
EXPORT_SYMBOL(sl_test_media_cable_state_set);

int sl_test_link_fec_cntrs_set(struct sl_link *link, u64 ucw, u64 ccw, u64 gcw)
{
	int                              rtn;
	struct sl_core_link_fec_cw_cntrs cw_cntrs;

	sl_log_dbg(link, LOG_BLOCK, LOG_NAME, "link fec cntrs set");

	rtn = sl_link_check(link);
	if (rtn) {
		sl_log_err(link, LOG_BLOCK, LOG_NAME, "link fec cntrs set link check failed [%d]", rtn);
		return rtn;
	}

	cw_cntrs.ucw = ucw;
	cw_cntrs.ccw = ccw;
	cw_cntrs.gcw = gcw;

	rtn = sl_test_data_fec_cntrs_set(link->ldev_num, link->lgrp_num, link->num, &cw_cntrs);
	if (rtn) {
		sl_log_err(link, LOG_BLOCK, LOG_NAME, "link fec cntrs set failed [%d]", rtn);
		return rtn;
	}

	sl_log_dbg(link, LOG_BLOCK, LOG_NAME, "link fec cntrs set (ucw = %llu, ccw = %llu, gcw = %llu)",
		   ucw, ccw, gcw);

	return 0;
}
EXPORT_SYMBOL(sl_test_link_fec_cntrs_set);
