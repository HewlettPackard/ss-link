/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_FEC_SS3_H_
#define _SL_CORE_HW_FEC_SS3_H_

// FIXME: these will be different for cassini
#define SL_CSR_PML_BASE_SS3(_lgrp_num) R3_PF_PML_BASE(_lgrp_num)

#define SL_CORE_UCW_ADDR(_lgrp_num, _link_num)                                          \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX(STS_EVENT_CNTS_OFFSET)          \
	(SS3_BASE_CNTR_IDX_PCS + SS3_ROSEVC_PCS_UNCORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_CCW_ADDR(_lgrp_num, _link_num)                                          \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX(STS_EVENT_CNTS_OFFSET)          \
	(SS3_BASE_CNTR_IDX_PCS + SS3_ROSEVC_PCS_CORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_GCW_ADDR(_lgrp_num, _link_num)                                          \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX(STS_EVENT_CNTS_OFFSET)          \
	(SS3_BASE_CNTR_IDX_PCS + SS3_ROSEVC_PCS_GOOD_CW_00_INDEX + (_link_num)))

#define SL_CORE_LANE_ADDR(_lgrp_num, _link_num, _lane_num)                     \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX(STS_EVENT_CNTS_OFFSET) \
	(SS3_BASE_CNTR_IDX_PCS + SS3_ROSEVC_PCS_FECL_ERRORS_00_INDEX +         \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_LANES) + (_lane_num))))

#define SL_CORE_CCW_BIN_ADDR(_lgrp_num, _link_num, _bin_num)                   \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX(STS_EVENT_CNTS_OFFSET) \
	(SS3_BASE_CNTR_IDX_PCS + SS3_ROSEVC_PCS_CORRECTED_CW_BIN_00_INDEX +    \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_CCW_BINS) + (_bin_num))))

#endif /* _SL_CORE_HW_FEC_SS3_H_ */
