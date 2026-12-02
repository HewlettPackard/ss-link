/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_TEST_DATA_MEDIA_H_
#define _SL_TEST_DATA_MEDIA_H_

#include <linux/types.h>

struct sl_media_jack;

int sl_test_data_media_jack_check(struct sl_media_jack *media_jack);

void sl_test_data_media_jack_reset(u8 ldev_num, u8 jack_num);
void sl_test_data_media_init(void);

int sl_test_data_media_cable_state_set(struct sl_media_jack *media_jack, u8 state);
int sl_test_data_media_cable_state_get(struct sl_media_jack *media_jack, u8 *state);

#endif /* _SL_TEST_DATA_MEDIA_H_ */
