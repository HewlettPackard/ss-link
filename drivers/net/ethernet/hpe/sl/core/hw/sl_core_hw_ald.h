/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_ALD_H_
#define _SL_CORE_HW_ALD_H_

#include <linux/types.h>

struct sl_core_link;

struct sl_core_hw_link_ald_status {
	u32 rx_fecl_health_good;
	u8  lp_pls_available;
	u8  rx_state;
	u8  rx_pls_available;
	u8  tx_state;
	u8  tx_lane;
	u8  degrade_failure;
	u8  degrading;
};

void sl_core_hw_link_ald_state_get(struct sl_core_link *core_link, u8 *ald_state);
void sl_core_hw_link_ald_state_is_active(struct sl_core_link *core_link, u8 *is_active);
void sl_core_hw_link_ald_status_get(struct sl_core_link *core_link, struct sl_core_hw_link_ald_status *status);
void sl_core_hw_link_ald_rx_fecl_health_good_get(struct sl_core_link *core_link, u32 *rx_fecl_health_good);
void sl_core_hw_link_ald_lp_pls_available_get(struct sl_core_link *core_link, u8 *lp_pls_available);
void sl_core_hw_link_ald_rx_state_get(struct sl_core_link *core_link, u8 *rx_state);
void sl_core_hw_link_ald_rx_pls_available_get(struct sl_core_link *core_link, u8 *rx_pls_available);
void sl_core_hw_link_ald_tx_state_get(struct sl_core_link *core_link, u8 *tx_state);
void sl_core_hw_link_ald_tx_lane_get(struct sl_core_link *core_link, u8 *tx_lane);
void sl_core_hw_link_ald_degrade_failure_get(struct sl_core_link *core_link, u8 *degrade_failure);
void sl_core_hw_link_ald_degrading_get(struct sl_core_link *core_link, u8 *degrading);

int  sl_core_hw_ald_setup(struct sl_core_link *core_link);
void sl_core_hw_ald_disable(struct sl_core_link *core_link);
void sl_core_hw_ald_intr_degrade_process(struct sl_core_link *core_link);

#endif /* _SL_CORE_HW_ALD_H_ */
