/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_INTR_FLGS_SS3_H_
#define _SL_CORE_HW_INTR_FLGS_SS3_H_

// FIXME: need to add ss3 types

#include "sl_asic.h"

#define SL_CORE_HW_INTR_FLGS_LINK_UP_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_link_up_ss3_##_link_num = { \
		.pcs_link_up_##_link_num = 1,                                              \
	}
SL_CORE_HW_INTR_FLGS_LINK_UP_SS3(0);

#define SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_link_high_ser_ss3_##_link_num = { \
		.pcs_hi_ser_##_link_num               = 1,                                       \
	}
SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS3(0);

#define SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_link_llr_max_starvation_ss3_##_link_num = { \
		.llr_max_starvation_limit_##_link_num = 1,                                                 \
	}
SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS3(0);

#define SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_link_llr_starved_ss3_##_link_num = { \
		.llr_starved_##_link_num              = 1,                                          \
	}
SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS3(0);

#define SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_link_fault_ss3_##_link_num = { \
		.llr_replay_at_max_##_link_num = 1,                                           \
		.pcs_link_down_##_link_num     = 1,                                           \
		.pcs_link_down_lf_##_link_num  = 1,                                           \
		.pcs_link_down_rf_##_link_num  = 1,                                           \
	}
SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS3(0);

#define SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_an_page_recv_ss3_##_link_num = { \
		.autoneg_page_received_##_link_num = 1,                                         \
	}
SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS3(0);

#define SL_CORE_HW_INTR_FLGS_LANE_DEGRADE_SS3(_link_num)                                        \
	static union ss2_port_pml_err_flg sl_core_hw_intr_flgs_lane_degrade_ss3_##_link_num = { \
		.pcs_tx_degrade = 1,                                                            \
		.pcs_rx_degrade = 1,                                                            \
	}
SL_CORE_HW_INTR_FLGS_LANE_DEGRADE_SS3(0);

#define SL_CORE_HW_INTR_FLGS_ITEM_SS3(_num, _which)       \
	[_num] = {                                        \
		sl_core_hw_intr_flgs_##_which##_ss3_0.qw, \
	}

static u64 *sl_core_hw_intr_flgs_ss3[SL_CORE_HW_INTR_COUNT][SL_ASIC_MAX_LINKS] = {
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LINK_UP,                 link_up),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LINK_HIGH_SER,           link_high_ser),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION, link_llr_max_starvation),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LINK_LLR_STARVED,        link_llr_starved),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LINK_FAULT,              link_fault),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_AN_PAGE_RECV,            an_page_recv),
	SL_CORE_HW_INTR_FLGS_ITEM_SS3(SL_CORE_HW_INTR_LANE_DEGRADE,            lane_degrade),
};

#endif /* _SL_CORE_HW_INTR_FLGS_SS3_H_ */
