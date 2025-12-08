// SPDX-License-Identifier: GPL-2.0
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_csr.h"
#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "sl_core_link_fec.h"
#include "base/sl_core_log.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_fec.h"
#include "sl_test_funcs.h"

#define LOG_NAME SL_CORE_HW_FEC_LOG_NAME

// FIXME: these will be different for cassini
#define SL_CSR_PML_BASE_SS2(_lgrp_num) R2_PF_PML_BASE(_lgrp_num)
#define SL_CSR_PML_BASE_SS3(_lgrp_num) R3_PF_PML_BASE(_lgrp_num)

/* FEC Cntrs */
#define SL_CORE_UCW_ADDR_SS2(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS2(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_UNCORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_CCW_ADDR_SS2(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS2(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_CORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_GCW_ADDR_SS2(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS2(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_GOOD_CW_00_INDEX + (_link_num)))

#define SL_CORE_UCW_ADDR_SS3(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_UNCORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_CCW_ADDR_SS3(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_CORRECTED_CW_00_INDEX + (_link_num)))
#define SL_CORE_GCW_ADDR_SS3(_lgrp_num, _link_num)                                 \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_GOOD_CW_00_INDEX + (_link_num)))

#define SL_CORE_UCW(_ldev, _link, _val)                                                                   \
	do {                                                                                              \
		typeof(_ldev) ldev = _ldev;                                                               \
		typeof(_link) link = _link;                                                               \
		typeof(_val)  val  = _val;                                                                \
													  \
		if (SL_PLATFORM_IS_SS2(ldev))                                                             \
			sl_core_read64(link, SL_CORE_UCW_ADDR_SS2(link->core_lgrp->num, link->num), val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                        \
			sl_core_read64(link, SL_CORE_UCW_ADDR_SS3(link->core_lgrp->num, link->num), val); \
	} while (0)
#define SL_CORE_CCW(_ldev, _link, _val)                                                                   \
	do {                                                                                              \
		typeof(_ldev) ldev = _ldev;                                                               \
		typeof(_link) link = _link;                                                               \
		typeof(_val)  val  = _val;                                                                \
													  \
		if (SL_PLATFORM_IS_SS2(ldev))                                                             \
			sl_core_read64(link, SL_CORE_CCW_ADDR_SS2(link->core_lgrp->num, link->num), val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                        \
			sl_core_read64(link, SL_CORE_CCW_ADDR_SS3(link->core_lgrp->num, link->num), val); \
	} while (0)
#define SL_CORE_GCW(_ldev, _link, _val)                                                                   \
	do {                                                                                              \
		typeof(_ldev) ldev = _ldev;                                                               \
		typeof(_link) link = _link;                                                               \
		typeof(_val)  val  = _val;                                                                \
													  \
		if (SL_PLATFORM_IS_SS2(ldev))                                                             \
			sl_core_read64(link, SL_CORE_GCW_ADDR_SS2(link->core_lgrp->num, link->num), val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                        \
			sl_core_read64(link, SL_CORE_GCW_ADDR_SS3(link->core_lgrp->num, link->num), val); \
	} while (0)


/* FEC LANE Cntrs */
#define SL_CORE_LANE_ADDR_SS2(_lgrp_num, _link_num, _lane_num)                     \
	(SL_CSR_PML_BASE_SS2(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_FECL_ERRORS_00_INDEX +                     \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_LANES) + (_lane_num))))

#define SL_CORE_LANE_ADDR_SS3(_lgrp_num, _link_num, _lane_num)                     \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_FECL_ERRORS_00_INDEX +                     \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_LANES) + (_lane_num))))

#define SL_CORE_LANE(_ldev, _link, _lane_num, _val)                                                                  \
	do {                                                                                                         \
		typeof(_ldev)     ldev     = _ldev;                                                                  \
		typeof(_link)     link     = _link;                                                                  \
		typeof(_lane_num) lane_num = _lane_num;                                                              \
		typeof(_val)      val      = _val;                                                                   \
														     \
		if (SL_PLATFORM_IS_SS2(ldev))                                                                        \
			sl_core_read64(link, SL_CORE_LANE_ADDR_SS2(link->core_lgrp->num, link->num, lane_num), val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                                   \
			sl_core_read64(link, SL_CORE_LANE_ADDR_SS3(link->core_lgrp->num, link->num, lane_num), val); \
	} while (0)

/* CCW BIN */
#define SL_CORE_CCW_BIN_ADDR_SS2(_lgrp_num, _link_num, _bin_num)                   \
	(SL_CSR_PML_BASE_SS2(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_CORRECTED_CW_BIN_00_INDEX +                \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_CCW_BINS) + (_bin_num))))

#define SL_CORE_CCW_BIN_ADDR_SS3(_lgrp_num, _link_num, _bin_num)                   \
	(SL_CSR_PML_BASE_SS3(_lgrp_num) + SL_CSR_PREFIX_SS2(STS_EVENT_CNTS_OFFSET) \
	(BASE_CNTR_IDX_PCS + ROSEVC_PCS_CORRECTED_CW_BIN_00_INDEX +                \
	(((_link_num) * SL_CORE_LINK_FEC_NUM_CCW_BINS) + (_bin_num))))

#define SL_CORE_CCW_BIN(_ldev, _link, _bin_num, _val)                                                                  \
	do {                                                                                                           \
		typeof(_ldev)    ldev     = _ldev;                                                                     \
		typeof(_link)    link     = _link;                                                                     \
		typeof(_bin_num) bin_num  = _bin_num;                                                                  \
		typeof(_val)     val      = _val;                                                                      \
														       \
		if (SL_PLATFORM_IS_SS2(ldev))                                                                          \
			sl_core_read64(link, SL_CORE_CCW_BIN_ADDR_SS2(link->core_lgrp->num, link->num, bin_num), val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                                     \
			sl_core_read64(link, SL_CORE_CCW_BIN_ADDR_SS3(link->core_lgrp->num, link->num, bin_num), val); \
	} while (0)

int sl_core_hw_fec_cw_cntrs_get(struct sl_core_link *core_link, struct sl_core_link_fec_cw_cntrs *cw_cntrs)
{
	sl_core_log_dbg(core_link, LOG_NAME, "cw_cntrs_get");

	SL_CORE_UCW(core_link->core_lgrp->core_ldev, core_link, &cw_cntrs->ucw);
	SL_CORE_CCW(core_link->core_lgrp->core_ldev, core_link, &cw_cntrs->ccw);
	SL_CORE_GCW(core_link->core_lgrp->core_ldev, core_link, &cw_cntrs->gcw);

	sl_core_log_dbg(core_link, LOG_NAME,
			"cw_cntrs_get (ucw = %llu, ccw = %llu, gcw = %llu)",
			cw_cntrs->ucw, cw_cntrs->ccw, cw_cntrs->gcw);
	return 0;
}

int sl_core_hw_fec_lane_cntrs_get(struct sl_core_link *core_link, struct sl_core_link_fec_lane_cntrs *lane_cntrs)
{
	int i;

	sl_core_log_dbg(core_link, LOG_NAME, "lane_cntrs_get");

	for (i = 0; i < SL_CORE_LINK_FEC_NUM_LANES; ++i)
		SL_CORE_LANE(core_link->core_lgrp->core_ldev, core_link, i, &lane_cntrs->lanes[i]);

	return 0;
}

int sl_core_hw_fec_tail_cntrs_get(struct sl_core_link *core_link,
				  struct sl_core_link_fec_tail_cntrs *tail_cntr)
{
	int i;

	sl_core_log_dbg(core_link, LOG_NAME, "tail_cntrs_get");

	for (i = 0; i < SL_CORE_LINK_FEC_NUM_CCW_BINS; ++i)
		SL_CORE_CCW_BIN(core_link->core_lgrp->core_ldev, core_link, i, &tail_cntr->ccw_bins[i]);

	return 0;
}

int sl_core_hw_fec_data_get(struct sl_core_link *core_link,
			    struct sl_core_link_fec_cw_cntrs *cw_cntrs,
			    struct sl_core_link_fec_lane_cntrs *lane_cntrs,
			    struct sl_core_link_fec_tail_cntrs *tail_cntrs)
{
	int                         rtn;
	sl_core_fec_cw_cntrs_get_fn cw_cntrs_get;

	sl_core_log_dbg(core_link, LOG_NAME, "fec_data_get");

	cw_cntrs_get = SL_LINK_FUNC_SELECT(core_link->core_lgrp->core_ldev->num, core_link->core_lgrp->num,
					   core_link->num, SL_TEST_LINK_FEC_CNTR,
					   sl_core_hw_fec_cw_cntrs_get, sl_test_data_fec_cw_cntrs_get);

	rtn = cw_cntrs_get(core_link, cw_cntrs);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "fec_cw_cntrs_get failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_core_hw_fec_lane_cntrs_get(core_link, lane_cntrs);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "fec_lane_cntrs_get failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_core_hw_fec_tail_cntrs_get(core_link, tail_cntrs);
	if (rtn) {
		sl_core_log_err_trace(core_link, LOG_NAME, "fec_tail_cntrs_get failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
