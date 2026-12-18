/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_PCS_H_
#define _SL_CORE_HW_PCS_H_

#include <linux/types.h>

struct sl_core_link;

struct sl_core_hw_pcs_status {
	bool aligned;
	bool fault;
	bool local_fault;
	bool hi_ser;
};

void sl_core_hw_pcs_config(struct sl_core_link *link);
void sl_core_hw_pcs_config_swizzles(struct sl_core_link *core_link);

void sl_core_hw_pcs_tx_start(struct sl_core_link *link);
void sl_core_hw_pcs_rx_start(struct sl_core_link *link);
void sl_core_hw_pcs_stop(struct sl_core_link *link);

bool sl_core_hw_pcs_is_ok(struct sl_core_link *link);
bool sl_core_hw_pcs_check(struct sl_core_link *link, struct sl_core_hw_pcs_status *pcs_status);

void sl_core_hw_pcs_keep_all_lanes_active_set(struct sl_core_link *core_link, u64 value);

#endif /* _SL_CORE_HW_PCS_H_ */
