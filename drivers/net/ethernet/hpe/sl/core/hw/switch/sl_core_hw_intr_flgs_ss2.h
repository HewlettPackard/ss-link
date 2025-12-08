/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023,2024,2025 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_INTR_FLGS_SS2_H_
#define _SL_CORE_HW_INTR_FLGS_SS2_H_

#include <linux/types.h>

#include "sl_asic.h"
#include "sl_csr.h"

#define SL_CORE_HW_INTR_FLGS_LINK_UP_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_link_up_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                           \
		0ULL,                                                                           \
		0ULL,                                                                           \
		SS2_PORT_PML_ERR_FLG_WORD3_PCS_LINK_UP_##_link_num##_SET(1),                    \
	}
SL_CORE_HW_INTR_FLGS_LINK_UP_SS2(0);
SL_CORE_HW_INTR_FLGS_LINK_UP_SS2(1);
SL_CORE_HW_INTR_FLGS_LINK_UP_SS2(2);
SL_CORE_HW_INTR_FLGS_LINK_UP_SS2(3);

#define SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_link_high_ser_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                                 \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_HI_SER_##_link_num##_SET(1),                           \
		0ULL,                                                                                 \
		0ULL,                                                                                 \
	}
SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS2(0);
SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS2(1);
SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS2(2);
SL_CORE_HW_INTR_FLGS_LINK_HIGH_SER_SS2(3);

#define SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_link_llr_max_starvation_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                                           \
		0ULL,                                                                                           \
		SS2_PORT_PML_ERR_FLG_WORD2_LLR_MAX_STARVATION_LIMIT_##_link_num##_SET(1),                       \
		0ULL,                                                                                           \
	}
SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS2(0);
SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS2(1);
SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS2(2);
SL_CORE_HW_INTR_FLGS_LINK_LLR_MAX_STARVATION_SS2(3);

#define SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_link_llr_starved_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                                    \
		0ULL,                                                                                    \
		SS2_PORT_PML_ERR_FLG_WORD2_LLR_STARVED_##_link_num##_SET(1),                             \
		0ULL,                                                                                    \
	}
SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS2(0);
SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS2(1);
SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS2(2);
SL_CORE_HW_INTR_FLGS_LINK_LLR_STARVED_SS2(3);

#define SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_link_fault_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                              \
		SS2_PORT_PML_ERR_FLG_WORD1_LLR_REPLAY_AT_MAX_##_link_num##_SET(1)    |             \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_LINK_DOWN_##_link_num##_SET(1)        |             \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_LINK_DOWN_RF_##_link_num##_SET(1)     |             \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_LINK_DOWN_LF_##_link_num##_SET(1),                  \
		0ULL,                                                                              \
		0ULL,                                                                              \
	}
SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS2(0);
SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS2(1);
SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS2(2);
SL_CORE_HW_INTR_FLGS_LINK_FAULT_SS2(3);

#define SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_an_page_recv_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                                \
		0ULL,                                                                                \
		0ULL,                                                                                \
		SS2_PORT_PML_ERR_FLG_WORD3_AUTONEG_PAGE_RECEIVED_##_link_num##_SET(1),               \
	}
SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS2(0);
SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS2(1);
SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS2(2);
SL_CORE_HW_INTR_FLGS_AN_PAGE_RECV_SS2(3);

#define SL_CORE_HW_INTR_FLGS_ITEM_SS2(_num, _which)    \
	[_num] = {                                     \
		sl_core_hw_intr_flgs_##_which##_ss2_0, \
		sl_core_hw_intr_flgs_##_which##_ss2_1, \
		sl_core_hw_intr_flgs_##_which##_ss2_2, \
		sl_core_hw_intr_flgs_##_which##_ss2_3, \
	}

#define SL_CORE_HW_INTR_FLGS_LANE_DEGRADE_SS2(_link_num)                                             \
	static u64 sl_core_hw_intr_flgs_lane_degrade_ss2_##_link_num[SL_CORE_HW_INTR_FLGS_COUNT] = { \
		0ULL,                                                                                \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_TX_DEGRADE_SET(1) |                                   \
		SS2_PORT_PML_ERR_FLG_WORD1_PCS_RX_DEGRADE_SET(1),				     \
		0ULL,                                                                                \
		0ULL,                                                                                \
	}
SL_CORE_HW_INTR_FLGS_LANE_DEGRADE_SS2(0);

#define SL_CORE_HW_INTR_FLGS_ALD_ITEM_SS2(_num, _which) \
	[_num] = {                                      \
		sl_core_hw_intr_flgs_##_which##_ss2_0,  \
	}

static u64 *sl_core_hw_intr_flgs_ss2[SL_CORE_HW_INTR_COUNT][SL_ASIC_MAX_LINKS] = {
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_LINK_UP,                 link_up),
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_LINK_HIGH_SER,           link_high_ser),
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_LINK_LLR_MAX_STARVATION, link_llr_max_starvation),
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_LINK_LLR_STARVED,        link_llr_starved),
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_LINK_FAULT,              link_fault),
	SL_CORE_HW_INTR_FLGS_ITEM_SS2(SL_CORE_HW_INTR_AN_PAGE_RECV,            an_page_recv),
	SL_CORE_HW_INTR_FLGS_ALD_ITEM_SS2(SL_CORE_HW_INTR_LANE_DEGRADE,        lane_degrade),
};

#endif /* _SL_CORE_HW_INTR_FLGS_SS2_H_ */
