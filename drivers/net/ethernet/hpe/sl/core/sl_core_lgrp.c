// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/spinlock.h>

#include <linux/hpe/sl/sl_lgrp.h>

#include "sl_platform.h"
#include "sl_core_lgrp.h"
#include "sl_media_jack.h"
#include "data/sl_core_data_lgrp.h"
#include "hw/sl_core_hw_serdes_lane.h"

#define LOG_NAME SL_CORE_LGRP_LOG_NAME

int sl_core_lgrp_new(u8 ldev_num, u8 lgrp_num)
{
	return sl_core_data_lgrp_new(ldev_num, lgrp_num);
}

void sl_core_lgrp_connect_id_set(u8 ldev_num, u8 lgrp_num, const char *connect_id)
{
	sl_core_data_lgrp_connect_id_set(ldev_num, lgrp_num, connect_id);
}

void sl_core_lgrp_del(u8 ldev_num, u8 lgrp_num)
{
	sl_core_data_lgrp_del(ldev_num, lgrp_num);
}

struct sl_core_lgrp *sl_core_lgrp_get(u8 ldev_num, u8 lgrp_num)
{
	return sl_core_data_lgrp_get(ldev_num, lgrp_num);
}

int sl_core_lgrp_hw_attr_set(u8 ldev_num, u8 lgrp_num, struct sl_hw_attr *hw_attr)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME, "hw attr set");

	spin_lock(&(core_lgrp->data_lock));
	if (core_lgrp->is_configuring) {
		sl_core_log_err(core_lgrp, LOG_NAME, "hw attr set - lgrp is configuring");
		spin_unlock(&(core_lgrp->data_lock));
		return -EBADRQC;
	}
	core_lgrp->is_configuring = 1;
	spin_unlock(&(core_lgrp->data_lock));

	rtn = sl_core_data_lgrp_link_config_check(core_lgrp);
	if (rtn != 0) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME,
			"hw attr set - core_data_lgrp_link_config_check failed [%d]", rtn);
		rtn = -EBADRQC;
		goto out;
	}

	sl_core_data_lgrp_hw_attr_set(core_lgrp, hw_attr);

	rtn = 0;

out:
	spin_lock(&(core_lgrp->data_lock));
	core_lgrp->is_configuring = 0;
	spin_unlock(&(core_lgrp->data_lock));

	return rtn;
}

int sl_core_lgrp_config_set(u8 ldev_num, u8 lgrp_num, struct sl_lgrp_config *lgrp_config)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME, "config set");

	spin_lock(&(core_lgrp->data_lock));
	if (core_lgrp->is_configuring) {
		sl_core_log_err(core_lgrp, LOG_NAME, "config set - lgrp is configuring");
		spin_unlock(&(core_lgrp->data_lock));
		return -EBADRQC;
	}
	core_lgrp->is_configuring = 1;
	spin_unlock(&(core_lgrp->data_lock));

	rtn = sl_core_data_lgrp_link_config_check(core_lgrp);
	if (rtn != 0) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME,
			"config set - core_data_lgrp_link_config_check failed [%d]", rtn);
		rtn = -EBADRQC;
		goto out;
	}

	sl_core_data_lgrp_config_set(core_lgrp, lgrp_config);

	rtn = 0;

out:
	spin_lock(&(core_lgrp->data_lock));
	core_lgrp->is_configuring = 0;
	spin_unlock(&(core_lgrp->data_lock));

	return rtn;
}

int sl_core_lgrp_pre1_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *pre1)
{
	return sl_core_hw_serdes_lane_pre1_get(core_lgrp, asic_lane_num, pre1);
}

int sl_core_lgrp_pre2_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *pre2)
{
	return sl_core_hw_serdes_lane_pre2_get(core_lgrp, asic_lane_num, pre2);
}

int sl_core_lgrp_pre3_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *pre3)
{
	return sl_core_hw_serdes_lane_pre3_get(core_lgrp, asic_lane_num, pre3);
}

int sl_core_lgrp_cursor_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *cursor)
{
	return sl_core_hw_serdes_lane_cursor_get(core_lgrp, asic_lane_num, cursor);
}

int sl_core_lgrp_post1_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *post1)
{
	return sl_core_hw_serdes_lane_post1_get(core_lgrp, asic_lane_num, post1);
}

int sl_core_lgrp_post2_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, s16 *post2)
{
	return sl_core_hw_serdes_lane_post2_get(core_lgrp, asic_lane_num, post2);
}

int sl_core_lgrp_osr_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *osr)
{
	return sl_core_hw_serdes_lane_osr_get(core_lgrp, asic_lane_num, osr);
}

int sl_core_lgrp_encoding_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *encoding)
{
	return sl_core_hw_serdes_lane_encoding_get(core_lgrp, asic_lane_num, encoding);
}

int sl_core_lgrp_width_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *width)
{
	return sl_core_hw_serdes_lane_width_get(core_lgrp, asic_lane_num, width);
}

int sl_core_lgrp_dfe_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *dfe)
{
	return sl_core_hw_serdes_lane_dfe_get(core_lgrp, asic_lane_num, dfe);
}

int sl_core_lgrp_scramble_dis_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *scramble_dis)
{
	return sl_core_hw_serdes_lane_scramble_dis_get(core_lgrp, asic_lane_num, scramble_dis);
}

int sl_core_lgrp_eye_upper_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *eye_upper)
{
	return sl_core_hw_serdes_eye_upper_get(core_lgrp, asic_lane_num, eye_upper);
}

int sl_core_lgrp_eye_lower_get(struct sl_core_lgrp *core_lgrp, u8 asic_lane_num, u8 *eye_lower)
{
	return sl_core_hw_serdes_eye_lower_get(core_lgrp, asic_lane_num, eye_lower);
}

/* Shift media lane data based on the table below,
 *
 * | pgrp num | jack type | Swap Nibble |
 * | -------- | --------- | ----------- |
 * | even     | legacy    | no          |
 * | even     | DD        | yes         |
 * | odd      | legacy    | yes         |
 * | odd      | DD        | no          |
 */
bool sl_core_lgrp_media_lane_data_swap(u8 ldev_num, u8 lgrp_num)
{
	u32                  jack_type;
	bool                 swap;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME, "media lane data swap");

	if (SL_PLATFORM_IS_C2(core_lgrp->core_ldev) || SL_PLATFORM_IS_C3(core_lgrp->core_ldev)) {
		sl_core_log_dbg(core_lgrp, LOG_NAME,
				"media lane data swap - NIC platform, no swap");
		return false;
	}

	jack_type = core_lgrp->serdes.dt.jack_type;

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"media lane data swap (jack_type = %u)", jack_type);

	if (jack_type == SL_DT_JACK_TYPE_EXAMAX_LEFT || jack_type == SL_DT_JACK_TYPE_EXAMAX_RIGHT ||
	    jack_type == SL_DT_JACK_TYPE_LOW || jack_type == SL_DT_JACK_TYPE_HIGH) {
		sl_core_log_dbg(core_lgrp, LOG_NAME, "media lane data swap (Examax jack - no shift)");
		return false;
	}

	swap = (((core_lgrp->num & 1) && jack_type == SL_DT_JACK_TYPE_LEGACY) ||
		(!(core_lgrp->num & 1) && jack_type == SL_DT_JACK_TYPE_DD));

	sl_core_log_dbg(core_lgrp, LOG_NAME, "media lane data swap (swap = %s)", swap ? "yes" : "no");

	return swap;
}

u32 sl_core_lgrp_jack_part_get(u8 ldev_num, u8 lgrp_num)
{
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = sl_core_lgrp_get(ldev_num, lgrp_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME, "jack part get");

	return core_lgrp->serdes.dt.jack_type;
}

int sl_core_lgrp_tx_lane_is_lol(u8 ldev_num, u8 lgrp_num, u8 asic_lane_num, bool *is_tx_lol)
{
	return sl_core_hw_serdes_tx_lane_is_lol(sl_core_lgrp_get(ldev_num, lgrp_num), asic_lane_num, is_tx_lol);
}

int sl_core_lgrp_rx_lane_is_lol(u8 ldev_num, u8 lgrp_num, u8 asic_lane_num, bool *is_rx_lol)
{
	return sl_core_hw_serdes_rx_lane_is_lol(sl_core_lgrp_get(ldev_num, lgrp_num), asic_lane_num, is_rx_lol);
}

int sl_core_lgrp_tx_lane_is_los(u8 ldev_num, u8 lgrp_num, u8 asic_lane_num, bool *is_tx_los)
{
	return sl_core_hw_serdes_tx_lane_is_los(sl_core_lgrp_get(ldev_num, lgrp_num), asic_lane_num, is_tx_los);
}

int sl_core_lgrp_rx_lane_is_los(u8 ldev_num, u8 lgrp_num, u8 asic_lane_num, bool *is_rx_los)
{
	return sl_core_hw_serdes_rx_lane_is_los(sl_core_lgrp_get(ldev_num, lgrp_num), asic_lane_num, is_rx_los);
}

int sl_core_lgrp_pmi_rd_addr_get(struct sl_core_lgrp *core_lgrp, u16 *addr)
{
	spin_lock(&core_lgrp->data_lock);
	*addr = core_lgrp->pmi.rd.addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_rd_data_get(struct sl_core_lgrp *core_lgrp, u16 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->pmi.rd.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_rd_dev_id_get(struct sl_core_lgrp *core_lgrp, u8 *dev_id)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_id = core_lgrp->pmi.rd.dev_id;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_rd_lane_get(struct sl_core_lgrp *core_lgrp, u8 *lane)
{
	spin_lock(&core_lgrp->data_lock);
	*lane = core_lgrp->pmi.rd.lane;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_rd_pll_get(struct sl_core_lgrp *core_lgrp, u8 *pll)
{
	spin_lock(&core_lgrp->data_lock);
	*pll = core_lgrp->pmi.rd.pll;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_rd_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->pmi.rd.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_addr_get(struct sl_core_lgrp *core_lgrp, u16 *addr)
{
	spin_lock(&core_lgrp->data_lock);
	*addr = core_lgrp->pmi.wr.addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_data_get(struct sl_core_lgrp *core_lgrp, u16 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->pmi.wr.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_mask_get(struct sl_core_lgrp *core_lgrp, u16 *mask)
{
	spin_lock(&core_lgrp->data_lock);
	*mask = core_lgrp->pmi.wr.mask;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_dev_id_get(struct sl_core_lgrp *core_lgrp, u8 *dev_id)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_id = core_lgrp->pmi.wr.dev_id;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_lane_get(struct sl_core_lgrp *core_lgrp, u8 *lane)
{
	spin_lock(&core_lgrp->data_lock);
	*lane = core_lgrp->pmi.wr.lane;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_pll_get(struct sl_core_lgrp *core_lgrp, u8 *pll)
{
	spin_lock(&core_lgrp->data_lock);
	*pll = core_lgrp->pmi.wr.pll;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_pmi_wr_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->pmi.wr.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_dev_addr_get(struct sl_core_lgrp *core_lgrp, u8 *dev_addr)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_addr = core_lgrp->sbus.rd.dev_addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_data_get(struct sl_core_lgrp *core_lgrp, u32 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->sbus.rd.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_mask_get(struct sl_core_lgrp *core_lgrp, u32 *mask)
{
	spin_lock(&core_lgrp->data_lock);
	*mask = core_lgrp->sbus.rd.mask;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_reg_get(struct sl_core_lgrp *core_lgrp, u8 *reg)
{
	spin_lock(&core_lgrp->data_lock);
	*reg = core_lgrp->sbus.rd.reg;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_lsb_get(struct sl_core_lgrp *core_lgrp, u8 *lsb)
{
	spin_lock(&core_lgrp->data_lock);
	*lsb = core_lgrp->sbus.rd.lsb;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rd_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->sbus.rd.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_dev_addr_get(struct sl_core_lgrp *core_lgrp, u8 *dev_addr)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_addr = core_lgrp->sbus.wr.dev_addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_data_get(struct sl_core_lgrp *core_lgrp, u32 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->sbus.wr.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_mask_get(struct sl_core_lgrp *core_lgrp, u32 *mask)
{
	spin_lock(&core_lgrp->data_lock);
	*mask = core_lgrp->sbus.wr.mask;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_reg_get(struct sl_core_lgrp *core_lgrp, u8 *reg)
{
	spin_lock(&core_lgrp->data_lock);
	*reg = core_lgrp->sbus.wr.reg;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_lsb_get(struct sl_core_lgrp *core_lgrp, u8 *lsb)
{
	spin_lock(&core_lgrp->data_lock);
	*lsb = core_lgrp->sbus.wr.lsb;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_wr_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->sbus.wr.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rst_dev_addr_get(struct sl_core_lgrp *core_lgrp, u8 *dev_addr)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_addr = core_lgrp->sbus.rst.dev_addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_rst_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->sbus.rst.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_dev_addr_get(struct sl_core_lgrp *core_lgrp, u8 *dev_addr)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_addr = core_lgrp->sbus_pmi.rd.dev_addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_addr_get(struct sl_core_lgrp *core_lgrp, u16 *addr)
{
	spin_lock(&core_lgrp->data_lock);
	*addr = core_lgrp->sbus_pmi.rd.addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_data_get(struct sl_core_lgrp *core_lgrp, u16 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->sbus_pmi.rd.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_mask_get(struct sl_core_lgrp *core_lgrp, u16 *mask)
{
	spin_lock(&core_lgrp->data_lock);
	*mask = core_lgrp->sbus_pmi.rd.mask;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_dev_id_get(struct sl_core_lgrp *core_lgrp, u8 *dev_id)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_id = core_lgrp->sbus_pmi.rd.dev_id;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_lane_get(struct sl_core_lgrp *core_lgrp, u8 *lane)
{
	spin_lock(&core_lgrp->data_lock);
	*lane = core_lgrp->sbus_pmi.rd.lane;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_pll_get(struct sl_core_lgrp *core_lgrp, u8 *pll)
{
	spin_lock(&core_lgrp->data_lock);
	*pll = core_lgrp->sbus_pmi.rd.pll;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_rd_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->sbus_pmi.rd.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_dev_addr_get(struct sl_core_lgrp *core_lgrp, u8 *dev_addr)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_addr = core_lgrp->sbus_pmi.wr.dev_addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_addr_get(struct sl_core_lgrp *core_lgrp, u16 *addr)
{
	spin_lock(&core_lgrp->data_lock);
	*addr = core_lgrp->sbus_pmi.wr.addr;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_data_get(struct sl_core_lgrp *core_lgrp, u16 *data)
{
	spin_lock(&core_lgrp->data_lock);
	*data = core_lgrp->sbus_pmi.wr.data;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_mask_get(struct sl_core_lgrp *core_lgrp, u16 *mask)
{
	spin_lock(&core_lgrp->data_lock);
	*mask = core_lgrp->sbus_pmi.wr.mask;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_dev_id_get(struct sl_core_lgrp *core_lgrp, u8 *dev_id)
{
	spin_lock(&core_lgrp->data_lock);
	*dev_id = core_lgrp->sbus_pmi.wr.dev_id;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_lane_get(struct sl_core_lgrp *core_lgrp, u8 *lane)
{
	spin_lock(&core_lgrp->data_lock);
	*lane = core_lgrp->sbus_pmi.wr.lane;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_pll_get(struct sl_core_lgrp *core_lgrp, u8 *pll)
{
	spin_lock(&core_lgrp->data_lock);
	*pll = core_lgrp->sbus_pmi.wr.pll;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_sbus_pmi_wr_result_get(struct sl_core_lgrp *core_lgrp, int *result)
{
	spin_lock(&core_lgrp->data_lock);
	*result = core_lgrp->sbus_pmi.wr.result;
	spin_unlock(&core_lgrp->data_lock);

	return 0;
}

int sl_core_lgrp_config_options_get(u8 ldev_num, u8 lgrp_num, u32 *lgrp_options)
{
	*lgrp_options = sl_core_data_lgrp_config_flags_get(sl_core_lgrp_get(ldev_num, lgrp_num));

	return 0;
}
