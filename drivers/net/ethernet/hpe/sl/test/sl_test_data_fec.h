/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_TEST_DATA_FEC_H_
#define _SL_TEST_DATA_FEC_H_

#include <linux/types.h>

struct sl_core_link;
struct sl_core_link_fec_cw_cntrs;

int sl_test_data_fec_cntrs_set(u8 ldev_num, u8 lgrp_num, u8 link_num,
			       const struct sl_core_link_fec_cw_cntrs *increments);
int sl_test_data_fec_cw_cntrs_get(struct sl_core_link *core_link,
				  struct sl_core_link_fec_cw_cntrs *cntrs);
void sl_test_data_fec_link_reset(u8 ldev_num, u8 lgrp_num, u8 link_num);

void sl_test_data_fec_init(void);
void sl_test_data_fec_exit(void);

#endif /* _SL_TEST_DATA_FEC_H_ */
