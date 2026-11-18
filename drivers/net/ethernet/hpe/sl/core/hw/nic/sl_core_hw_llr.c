// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025,2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "base/sl_core_log.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_llr.h"

#define LOG_NAME SL_CORE_HW_LLR_LOG_NAME

void sl_core_hw_llr_config_timeouts(struct sl_core_llr *core_llr)
{
	u32                  port;
	u64                  data64;
	struct sl_core_link *core_link;
	bool                 is_pml_rec_enabled;
	struct sl_core_ldev *core_ldev;

	port = core_llr->core_lgrp->num;
	core_ldev = core_llr->core_lgrp->core_ldev;

	sl_core_log_dbg(core_llr, LOG_NAME, "config timeouts (port = %d)", port);

	core_link = sl_core_link_get(core_llr->core_lgrp->core_ldev->num, core_llr->core_lgrp->num, core_llr->num);

	is_pml_rec_enabled = sl_core_link_config_is_enable_pml_recovery_set(core_link);

#ifdef SL_SS2
	SL_CSR_READ_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS, &data64);
	if (is_pml_rec_enabled) {
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_DATA_AGE_TIMER_MAX,
			      (core_link->config.pml_rec_timeout_ms + 8) * 1000000);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_PCS_LINK_DN_TIMER_MAX,
			      (core_link->config.pml_rec_timeout_ms + 8) * 1000000);
	} else {
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_DATA_AGE_TIMER_MAX, 0x389ACA00);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_PCS_LINK_DN_TIMER_MAX, 0xEE6B2800);
	}
	SL_CSR_WRITE_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS, data64);
	SL_CSR_FLUSH_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS);
#endif /* SL_SS2 */

#ifdef SL_SS3
	if (is_pml_rec_enabled) {
		SL_CSR_READ_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_0, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_0_PCS_LINK_DN_TIMER_MAX,
			      (core_link->config.pml_rec_timeout_ms + 8) * 1000000);
		SL_CSR_WRITE_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_0, data64);
		SL_CSR_READ_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_1, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_1_DATA_AGE_TIMER_MAX,
			      (core_link->config.pml_rec_timeout_ms + 8) * 1000000);
		SL_CSR_WRITE_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_1, data64);
	} else {
		SL_CSR_READ_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_0, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_0_PCS_LINK_DN_TIMER_MAX, 0x389ACA00);
		SL_CSR_WRITE_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_0, data64);
		SL_CSR_READ_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_1, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_LLR_TIMEOUTS_1_DATA_AGE_TIMER_MAX, 0xEE6B2800);
		SL_CSR_WRITE_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_1, data64);
	}
	SL_CSR_FLUSH_LLR_NUM(core_ldev, core_llr, CFG_LLR_TIMEOUTS_0);
#endif /* SL_SS3 */
}
