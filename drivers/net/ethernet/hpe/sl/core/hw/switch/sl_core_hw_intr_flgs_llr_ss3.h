/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_INTR_FLGS_LLR_SS3_H_
#define _SL_CORE_HW_INTR_FLGS_LLR_SS3_H_

#include <linux/types.h>

#include "sl_asic.h"
#include "sl_csr.h"

#define SL_CORE_HW_INTR_FLGS_LLR_SETUP_UNEXP_LOOP_TIME_SS3(_llr_num)                                                 \
	static u64 sl_core_hw_intr_flgs_llr_setup_unexp_loop_time_ss3_##_llr_num[SL_CORE_HW_INTR_LLR_FLGS_COUNT] = { \
		0ULL,                                                                                                \
		0ULL,                                                                                                \
		0ULL,                                                                                                \
		SS3_PORT_PML_ERR_FLG_WORD3_LLR_UNEXP_LOOP_TIME_##_llr_num##_SET(1),                                  \
	}
SL_CORE_HW_INTR_FLGS_LLR_SETUP_UNEXP_LOOP_TIME_SS3(0);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_UNEXP_LOOP_TIME_SS3(1);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_UNEXP_LOOP_TIME_SS3(2);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_UNEXP_LOOP_TIME_SS3(3);

#define SL_CORE_HW_INTR_FLGS_LLR_SETUP_LOOP_TIME_SS3(_llr_num)                                                 \
	static u64 sl_core_hw_intr_flgs_llr_setup_loop_time_ss3_##_llr_num[SL_CORE_HW_INTR_LLR_FLGS_COUNT] = { \
		0ULL,                                                                                          \
		0ULL,                                                                                          \
		0ULL,                                                                                          \
		SS3_PORT_PML_ERR_FLG_WORD3_LLR_LOOP_TIME_##_llr_num##_SET(1),                                  \
	}
SL_CORE_HW_INTR_FLGS_LLR_SETUP_LOOP_TIME_SS3(0);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_LOOP_TIME_SS3(1);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_LOOP_TIME_SS3(2);
SL_CORE_HW_INTR_FLGS_LLR_SETUP_LOOP_TIME_SS3(3);

#define SL_CORE_HW_INTR_FLGS_LLR_START_INIT_COMPLETE_SS3(_llr_num)                                                 \
	static u64 sl_core_hw_intr_flgs_llr_start_init_complete_ss3_##_llr_num[SL_CORE_HW_INTR_LLR_FLGS_COUNT] = { \
		0ULL,                                                                                              \
		0ULL,                                                                                              \
		0ULL,                                                                                              \
		SS3_PORT_PML_ERR_FLG_WORD3_LLR_INIT_COMPLETE_##_llr_num##_SET(1),                                  \
	}
SL_CORE_HW_INTR_FLGS_LLR_START_INIT_COMPLETE_SS3(0);
SL_CORE_HW_INTR_FLGS_LLR_START_INIT_COMPLETE_SS3(1);
SL_CORE_HW_INTR_FLGS_LLR_START_INIT_COMPLETE_SS3(2);
SL_CORE_HW_INTR_FLGS_LLR_START_INIT_COMPLETE_SS3(3);

#define SL_CORE_HW_INTR_FLGS_LLR_ITEM_SS3(_num, _which)    \
	[_num] = {                                         \
		sl_core_hw_intr_flgs_llr_##_which##_ss3_0, \
		sl_core_hw_intr_flgs_llr_##_which##_ss3_1, \
		sl_core_hw_intr_flgs_llr_##_which##_ss3_2, \
		sl_core_hw_intr_flgs_llr_##_which##_ss3_3, \
	}

static u64 *sl_core_hw_intr_flgs_llr_ss3[SL_CORE_HW_INTR_LLR_COUNT][SL_ASIC_MAX_LINKS] = {
	SL_CORE_HW_INTR_FLGS_LLR_ITEM_SS3(SL_CORE_HW_INTR_LLR_SETUP_UNEXP_LOOP_TIME, setup_unexp_loop_time),
	SL_CORE_HW_INTR_FLGS_LLR_ITEM_SS3(SL_CORE_HW_INTR_LLR_SETUP_LOOP_TIME,       setup_loop_time),
	SL_CORE_HW_INTR_FLGS_LLR_ITEM_SS3(SL_CORE_HW_INTR_LLR_START_INIT_COMPLETE,   start_init_complete),
};

#endif /* _SL_CORE_HW_INTR_FLGS_LLR_SS3_H_ */
