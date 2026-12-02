/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_TEST_DATA_H_
#define _SL_TEST_DATA_H_

#include <linux/types.h>
#include <linux/hpe/sl/sl_test.h>

struct sl_media_jack;

int sl_test_data_ldev_feature_set(u8 ldev_num, const unsigned long *options);
int sl_test_data_lgrp_feature_set(u8 ldev_num, u8 lgrp_num, const unsigned long *options);
int sl_test_data_media_feature_set(u8 ldev_num, u8 jack_num, const unsigned long *options);
int sl_test_data_link_feature_set(u8 ldev_num, u8 lgrp_num, u8 link_num,
				  const unsigned long *options);

bool sl_test_data_ldev_is_feature_enabled(u8 ldev_num, unsigned int feature);
bool sl_test_data_lgrp_is_feature_enabled(u8 ldev_num, u8 lgrp_num, unsigned int feature);
bool sl_test_data_media_is_feature_enabled(u8 ldev_num, u8 jack_num, unsigned int feature);
bool sl_test_data_link_is_feature_enabled(u8 ldev_num, u8 lgrp_num, u8 link_num, unsigned int feature);

void sl_test_data_ldev_reset(u8 ldev_num);
void sl_test_data_lgrp_reset(u8 ldev_num, u8 lgrp_num);
void sl_test_data_media_reset(u8 ldev_num, u8 jack_num);
void sl_test_data_link_reset(u8 ldev_num, u8 lgrp_num, u8 link_num);

void sl_test_data_init(void);
void sl_test_data_exit(void);

#endif /* _SL_TEST_DATA_H_ */
