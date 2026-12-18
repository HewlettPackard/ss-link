/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_LFR_H_
#define _SL_CORE_HW_LFR_H_

#include <linux/types.h>

struct sl_core_link;
struct work_struct;

#define SL_CORE_HW_LFR_HW_POLL_MS  10
#define SL_CORE_HW_LFR_EMU_POLL_MS 30

#define SL_LINK_CONFIG_LFR_TIMEOUT_HW_MIN_MS      SL_CORE_HW_LFR_HW_POLL_MS
#define SL_LINK_CONFIG_LFR_TIMEOUT_HW_DEFAULT_MS  60
#define SL_LINK_CONFIG_LFR_TIMEOUT_HW_MAX_MS      100

//TODO: I chose 3 times the HW values. Need to test
#define SL_LINK_CONFIG_LFR_TIMEOUT_EMU_MIN_MS     SL_CORE_HW_LFR_EMU_POLL_MS
#define SL_LINK_CONFIG_LFR_TIMEOUT_EMU_DEFAULT_MS 180 
#define SL_LINK_CONFIG_LFR_TIMEOUT_EMU_MAX_MS     300

void sl_core_hw_lfr_init(struct sl_core_link *core_link);
bool sl_core_hw_lfr_is_eligible(struct sl_core_link *core_link);
void sl_core_hw_lfr_start(struct sl_core_link *core_link);
void sl_core_hw_lfr_check_work(struct work_struct *work);

#endif /* _SL_CORE_HW_LFR_H_ */
