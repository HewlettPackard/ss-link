/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _LINUX_SL_TEST_H_
#define _LINUX_SL_TEST_H_

#include <linux/bitops.h>
#include <linux/hpe/sl/sl_link.h>
#include <linux/hpe/sl/sl_lgrp.h>
#include <linux/hpe/sl/sl_ldev.h>

struct sl_media_jack;

/* Link Device Features */
enum sl_test_ldev_feature {
	SL_TEST_LDEV_FEATURE_COUNT,
};

//TODO: define bits here.

/* Link Group Features */
enum sl_test_lgrp_feature {
	SL_TEST_LGRP_FEATURE_COUNT,
};

//TODO: define bits here.

/* Link Features */
enum sl_test_link_feature {
	SL_TEST_LINK_FEC_CNTR,
	SL_TEST_LINK_FEATURE_COUNT,
};

#define SL_TEST_LINK_OPT_FEC_CNTR_BIT BIT(SL_TEST_LINK_FEC_CNTR)

/* Media Features */
enum sl_test_media_feature {
	SL_TEST_MEDIA_CABLE_STATE,
	SL_TEST_MEDIA_FEATURE_COUNT,
};

#define SL_TEST_MEDIA_OPT_CABLE_STATE_BIT BIT(SL_TEST_MEDIA_CABLE_STATE)

/* Test Feature Setters */
int sl_test_ldev_feature_set(struct sl_ldev *ldev, const unsigned long *options);
int sl_test_lgrp_feature_set(struct sl_lgrp *lgrp, const unsigned long *options);
int sl_test_link_feature_set(struct sl_link *link, const unsigned long *options);
int sl_test_media_feature_set(struct sl_media_jack *media_jack, const unsigned long *options);

/* Test Link Device Data Setters */

//TODO: Add setters here.

/* Test Link Group Data Setters */

//TODO: Add setters here.

/* Test Link Data Setters */
int sl_test_an_fake_caps_set(struct sl_link *link, struct sl_link_caps *caps);
int sl_test_link_fec_cntrs_set(struct sl_link *link, u64 ucw, u64 ccw, u64 good_cw);

/* Test Media Data Setters */
int sl_test_media_cable_state_set(struct sl_media_jack *media_jack, u8 state);


#endif /* _LINUX_SL_TEST_H_ */
