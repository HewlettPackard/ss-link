// SPDX-License-Identifier: GPL-2.0
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/string.h>
#include <linux/workqueue.h>

#include "sl_csr.h"
#include "sl_core_llr.h"
#include "base/sl_core_log.h"
#include "base/sl_core_work_llr.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_intr_llr.h"

#define LOG_NAME SL_CORE_HW_INTR_LLR_LOG_NAME

/**
 * sl_core_hw_intr_llr_hdlr - Interrupt handler for LLR error flags.
 * @intr_num: The interrupt number.
 * @err_flgs: Pointer to an array of set error flags.
 * @num_err_flgs: Number of error flags in the array.
 * @data: Pointer context for handling the interrupt.
 *
 * Context: Interrupt context.
 */
void sl_core_hw_intr_llr_hdlr(u16 intr_num, u64 *err_flgs, int num_err_flgs, void *data)
{
	int                              rtn;
	struct sl_core_hw_intr_llr_data *info;
	struct sl_core_llr              *core_llr;

	if (!err_flgs) {
		sl_core_log_warn(NULL, LOG_NAME, "err_flgs NULL");
		return;
	}
	if (!data) {
		sl_core_log_warn(NULL, LOG_NAME, "data NULL");
		return;
	}

	info     = data;
	core_llr = info->core_llr;

	if (!core_llr) {
		sl_core_log_warn(NULL, LOG_NAME, "llr NULL");
		return;
	}

	sl_core_log_dbg(core_llr, LOG_NAME,
			"hdlr %s (num = %u, llr = 0x%p, intr = %d, work = %d)",
			info->log, intr_num, core_llr, info->intr_num, info->work_num);

	rtn = sl_core_hw_intr_llr_flgs_disable(core_llr, info->intr_num);
	if (rtn != 0)
		sl_core_log_warn_trace(core_llr, LOG_NAME,
				       "hdlr %s flgs_disable failed [%d]",
				       info->log, rtn);

	memcpy(&(core_llr->intrs[info->intr_num].source), err_flgs,
		sizeof(core_llr->intrs[info->intr_num].source));

	queue_work(core_llr->core_lgrp->core_ldev->workqueue, &core_llr->work[info->work_num]);
}

int sl_core_hw_intr_llr_hdlr_register(struct sl_core_llr *core_llr)
{
	int rtn;
	u8  x;

	sl_core_log_dbg(core_llr, LOG_NAME, "register");

	for (x = 0; x < SL_CORE_HW_INTR_LLR_COUNT; ++x) {
		rtn = sl_core_hw_intr_llr_register(core_llr, core_llr->intrs[x].flgs,
			sl_core_hw_intr_llr_hdlr, &(core_llr->intrs[x].data));
		if (rtn != 0) {
			sl_core_log_err_trace(core_llr, LOG_NAME, "register - %d failed [%d]", x, rtn);
			goto unwind;
		}
	}

	return 0;

unwind:
	while (x-- > 0)
		sl_core_hw_intr_llr_unregister(core_llr, core_llr->intrs[x].flgs, sl_core_hw_intr_llr_hdlr);

	return rtn;
}

void sl_core_hw_intr_llr_hdlr_unregister(struct sl_core_llr *core_llr)
{
	int rtn;
	int x;

	sl_core_log_dbg(core_llr, LOG_NAME, "unregister");

	for (x = 0; x < SL_CORE_HW_INTR_LLR_COUNT; ++x) {
		rtn = sl_core_hw_intr_llr_unregister(core_llr, core_llr->intrs[x].flgs,
			sl_core_hw_intr_llr_hdlr);
		if (rtn != 0)
			sl_core_log_warn_trace(core_llr, LOG_NAME,
				"unregister - %d failed [%d]", x, rtn);
	}
}

void sl_core_hw_intr_llr_flgs_check(struct sl_core_llr *core_llr, u32 intr_num)
{
	int                  x;
	u64                  data64;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_llr->core_lgrp->num;
	core_ldev = core_llr->core_lgrp->core_ldev;

	sl_core_log_dbg(core_llr, LOG_NAME, "flgs check (port = %d)", port);

	for (x = 0; x < SL_CORE_HW_INTR_LLR_FLGS_COUNT; ++x) {
		SL_CSR_READ_LLR_OFFSET(core_ldev, core_llr, ERR_FLG, (x * 8), &data64);
		if ((data64 & core_llr->intrs[intr_num].flgs[x]) != 0) {
			sl_core_log_dbg(core_llr, LOG_NAME,
				"flgs check (intr = %d, 0x%X = 0x%016llX)",
				intr_num, (x * 8), data64);
		}
	}
}

void sl_core_hw_intr_llr_flgs_clr(struct sl_core_llr *core_llr, u32 intr_num)
{
	int                  x;
	u32                  port;
	struct sl_core_ldev *core_ldev;

	port = core_llr->core_lgrp->num;
	core_ldev = core_llr->core_lgrp->core_ldev;

	sl_core_log_dbg(core_llr, LOG_NAME,
		"flgs clr (port = %d, intr = %d, "
		"flgs = 0x%016llX, 0x%016llX, 0x%016llX, 0x%016llX)",
		port, intr_num,
		core_llr->intrs[intr_num].flgs[0],
		core_llr->intrs[intr_num].flgs[1],
		core_llr->intrs[intr_num].flgs[2],
		core_llr->intrs[intr_num].flgs[3]);

	for (x = 0; x < SL_CORE_HW_INTR_LLR_FLGS_COUNT; ++x)
		SL_CSR_WRITE_LLR_OFFSET(core_ldev, core_llr, ERR_CLR, (x * 8), core_llr->intrs[intr_num].source[x]);
	SL_CSR_FLUSH_LLR(core_ldev, core_llr, ERR_CLR);
}

int sl_core_hw_intr_llr_flgs_enable(struct sl_core_llr *core_llr, u32 intr_num)
{
	int rtn;
	u32 port;

	port = core_llr->core_lgrp->num;

	sl_core_log_dbg(core_llr, LOG_NAME,
		"flgs enable (port = %d, intr = %d, "
		"flgs = 0x%016llX, 0x%016llX, 0x%016llX, 0x%016llX)",
		port, intr_num,
		core_llr->intrs[intr_num].flgs[0],
		core_llr->intrs[intr_num].flgs[1],
		core_llr->intrs[intr_num].flgs[2],
		core_llr->intrs[intr_num].flgs[3]);

	rtn = sl_core_hw_intr_llr_enable(core_llr,
		core_llr->intrs[intr_num].flgs, sl_core_hw_intr_llr_hdlr);
	if (rtn != 0) {
		if (rtn != -EALREADY)
			sl_core_log_err_trace(core_llr, LOG_NAME,
				"flgs enable failed [%d]", rtn);
		return rtn;
	}

	return 0;
}

int sl_core_hw_intr_llr_flgs_disable(struct sl_core_llr *core_llr, u32 intr_num)
{
	int rtn;
	u32 port;

	port = core_llr->core_lgrp->num;

	sl_core_log_dbg(core_llr, LOG_NAME,
		"flgs disable (port = %d, intr = %d, "
		"flgs = 0x%016llX, 0x%016llX, 0x%016llX, 0x%016llX)",
		port, intr_num,
		core_llr->intrs[intr_num].flgs[0],
		core_llr->intrs[intr_num].flgs[1],
		core_llr->intrs[intr_num].flgs[2],
		core_llr->intrs[intr_num].flgs[3]);

	rtn = sl_core_hw_intr_llr_disable(core_llr,
		core_llr->intrs[intr_num].flgs, sl_core_hw_intr_llr_hdlr);
	if (rtn != 0) {
		sl_core_log_err_trace(core_llr, LOG_NAME,
			"flgs disable failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
