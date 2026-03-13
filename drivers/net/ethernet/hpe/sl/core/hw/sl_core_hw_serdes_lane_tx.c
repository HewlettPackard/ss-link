// SPDX-License-Identifier: GPL-2.0
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/delay.h>

#include "sl_asic.h"
#include "sl_common.h"
#include "sl_csr.h"
#include "sl_asic.h"
#include "sl_platform.h"
#include "sl_core_lgrp.h"
#include "sl_core_link.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_lgrp.h"
#include "hw/sl_core_hw_serdes_lane.h"
#include "hw/sl_core_hw_io.h"
#include "hw/sl_core_hw_pmi.h"
#include "hw/sl_core_hw_sbus.h"
#include "hw/sl_core_hw_uc_ram.h"
#include "hw/sl_core_hw_serdes_addrs.h"

#define LOG_NAME SL_CORE_SERDES_LOG_NAME

int sl_core_hw_serdes_lane_up_tx_setup(struct sl_core_link *core_link, u8 serdes_lane_num, bool is_autoneg)
{
	int                  rtn;
	u64                  data64;
	u32                  port;
	u8                   asic_lane_num;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;

	core_lgrp     = core_link->core_lgrp;
	core_ldev     = core_link->core_lgrp->core_ldev;
	port          = core_lgrp->num;
	asic_lane_num = sl_core_hw_serdes_tx_asic_lane_num_get(core_link, serdes_lane_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"lane up tx setup (port = %u, serdes_lane_num = %u, asic_lane_num = %u, is_autoneg = %d)",
			port, serdes_lane_num, asic_lane_num, is_autoneg);

	sl_core_hw_serdes_tx_lane_state_set(core_lgrp,
					    asic_lane_num, SL_CORE_HW_SERDES_LANE_STATE_SETUP);

	/* clock gate */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_CKRST_CTRL_TX_CLOCK_N_RESET_DEBUG_CONTROL],
			  0x0000, 0x0010); /* tx_clk_vld_frc_val */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_CKRST_CTRL_TX_CLOCK_N_RESET_DEBUG_CONTROL],
			  0x0000, 0x0008); /* tx_clk_vld_frc */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_CKRST_CTRL_TX_CLOCK_N_RESET_DEBUG_CONTROL],
			  0x0000, 0x0001); /* tx_s_clkgate_frc_on */

	/* power on */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_CKRST_CTRL_TX_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
			  0x0000, 0x0001); /* ln_tx_s_pwrdn */

	usleep_range(10000, 20000); /* avoid power surge */

	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_H_PWRDN, 0); /* ln_tx_h_pwrdn */
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);
	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	if (is_autoneg)
		SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_TX_DISABLE, 0); /* tx_disable */
	else
		SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_TX_DISABLE, 1); /* tx_disable */
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);

	/* disable TX */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_FED_TXFIR_MISC_CONTROL0],
			  0x0001, 0x0001); /* sdk_tx_disable */

	/* disable DP */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
			  0x0000, 0x0001); /* tx_ln_dp_en */

	/* assert DP reset */
	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_DP_H_RSTB, 0); /* ln_tx_dp_h_rstb */
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);

	if (SL_PLATFORM_IS_SS2(core_lgrp->core_ldev)) {
		/* toggle reset */
		SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_H_RSTB, 0); /* ln_tx_h_rstb */
		SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
		SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);
		usleep_range(10, 20);
		SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
		SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_H_RSTB, 1); /* ln_tx_h_rstb */
		SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
		SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);
	} else if (SL_PLATFORM_IS_SS3(core_lgrp->core_ldev)) {
		// FIXME: toggle power down here?
	}

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_up_tx_config(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	u64                  data64;
	u32                  port;
	u8                   asic_lane_num;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;
	u16                 *addrs;

	core_lgrp     = core_link->core_lgrp;
	core_ldev     = core_link->core_lgrp->core_ldev;
	port          = core_lgrp->num;
	asic_lane_num = sl_core_hw_serdes_tx_asic_lane_num_get(core_link, serdes_lane_num);
	addrs         = core_lgrp->core_ldev->serdes.addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"lane up tx config (port = %u, serdes_lane_num = %u, asic_lane_num = %u, hpe_map = 0x%X)",
			port, serdes_lane_num, asic_lane_num,
			core_link->core_lgrp->link_caps[core_link->num].hpe_map);

	sl_core_hw_serdes_tx_lane_state_set(core_lgrp,
					    asic_lane_num, SL_CORE_HW_SERDES_LANE_STATE_CONFIG);

	/* OSR */
	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_TX_OSR_MODE,
		      sl_core_hw_serdes_mode(core_lgrp, &core_link->serdes.core_serdes_settings));
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"lane up tx config (pre3 = %d, pre2 = %d, pre1 = %d, cursor = %d, post1 = %d, post2 = %d)",
			core_link->serdes.media_serdes_settings.pre3, core_link->serdes.media_serdes_settings.pre2,
			core_link->serdes.media_serdes_settings.pre1, core_link->serdes.media_serdes_settings.cursor,
			core_link->serdes.media_serdes_settings.post1, core_link->serdes.media_serdes_settings.post2);

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_TX_TLB_TX_PAM4_CONFIG_0],
			  0x0000, 0x0002); /* pam4_precoder_en */

	/* pre3 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL0],
		core_link->serdes.media_serdes_settings.pre3, 0x01FF);
	/* pre2 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL1],
		core_link->serdes.media_serdes_settings.pre2, 0x01FF);
	/* pre1 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL2],
		core_link->serdes.media_serdes_settings.pre1, 0x01FF);
	/* cursor */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL3],
		core_link->serdes.media_serdes_settings.cursor, 0x01FF);
	/* post 1 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL4],
		core_link->serdes.media_serdes_settings.post1, 0x01FF);
	/* post 2 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
		addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL5],
		core_link->serdes.media_serdes_settings.post2, 0x01FF);
	if (SL_PLATFORM_IS_SS2(core_link->core_lgrp->core_ldev)) {
		/* tap enable */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
				  addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL0], 0x1000, 0x7000);
		/* load coefficients */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
				  addrs[SERDES_TX_FED_TXFIR_TAP_CONTROL0], 0x0800, 0x0800);
	} else if (SL_PLATFORM_IS_SS3(core_link->core_lgrp->core_ldev)) {
		/* load coefficients */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
				  addrs[SERDES_TX_FED_TXFIR_TAP_LOAD], 0x0001, 0x0001);
	}

	/* invert */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_TX_TXMISC_CONFIG],
			  core_lgrp->serdes.dt.lane_info[asic_lane_num].tx_invert, 0x0001); /* tx_pmd_dp_invert */

	/* link training */
	if (is_flag_set(core_link->core_lgrp->link_caps[core_link->num].hpe_map, SL_LINK_CONFIG_HPE_LINKTRAIN)) {
		sl_core_log_dbg(core_lgrp, LOG_NAME,
				"lane up tx config link train on (serdes = %u)", serdes_lane_num);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
				  addrs[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_CONTROL],
				  0x0002, 0x0002); /* linktrn_ieee_training_enable */
	} else {
		sl_core_log_dbg(core_lgrp, LOG_NAME,
				"lane up tx config link train off (serdes = %u)", serdes_lane_num);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
				  addrs[SERDES_LINKTRN_IEEE_TX_LINKTRNIT_BASE_R_PMD_CONTROL],
				  0x0000, 0x0002) /* linktrn_ieee_training_enable */;
	}

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_TX_RMT_LPBK_CONFIG], 0x0000, 0x0001); /* rmt_lpbk_en */

	/* set core mode */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_TX_PRBS_GEN_CONFIG], 0x0000, 0x0001); /* prbs_gen_en */

	/* patern generator disable */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_TX_PATT_GEN_CONFIG], 0x0000, 0x0001); /* patt_gen_en */

	/* PRBS check enable */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_RX_PRBS_CHK_CONFIG], 0x0000, 0x0001); /* prbs_chk_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  addrs[SERDES_TLB_RX_PRBS_CHK_CONFIG], 0x0001, 0x0001); /* prbs_chk_en */

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_up_tx_start(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	u64                  data64;
	u32                  port;
	u8                   asic_lane_num;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;

	core_lgrp     = core_link->core_lgrp;
	core_ldev     = core_link->core_lgrp->core_ldev;
	port          = core_lgrp->num;
	asic_lane_num = sl_core_hw_serdes_tx_asic_lane_num_get(core_link, serdes_lane_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"lane up tx start (port = %u, serdes_lane_num = %u, asic_lane_num = %u)",
			port, serdes_lane_num, asic_lane_num);

	sl_core_hw_serdes_tx_lane_state_set(core_lgrp,
					    asic_lane_num, SL_CORE_HW_SERDES_LANE_STATE_START);

	/* enable DP */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
			  0x0001, 0x0001); /* tx_ln_dp_en */

	/* release DP reset */
	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_DP_H_RSTB, 1); /* ln_tx_dp_h_rstb */
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);

	/* enable TX */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_FED_TXFIR_MISC_CONTROL0],
			  0x0000, 0x0001); /* sdk_tx_disable */

	rtn = 0;
out:
	return rtn;
}

void sl_core_hw_serdes_lane_down_tx_stop(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	u64                  data64;
	u32                  port;
	u8                   asic_lane_num;
	struct sl_core_lgrp *core_lgrp;
	struct sl_core_ldev *core_ldev;

	core_lgrp     = core_link->core_lgrp;
	core_ldev     = core_link->core_lgrp->core_ldev;
	port          = core_lgrp->num;
	asic_lane_num = sl_core_hw_serdes_tx_asic_lane_num_get(core_link, serdes_lane_num);

	sl_core_log_dbg(core_lgrp, LOG_NAME,
			"lane down tx stop (port = %u, serdes_lane_num = %u, asic_lane_num = %u)",
			port, serdes_lane_num, asic_lane_num);

	sl_core_hw_serdes_tx_lane_state_set(core_lgrp,
					    asic_lane_num, SL_CORE_HW_SERDES_LANE_STATE_STOP);

	/* disable TX */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_FED_TXFIR_MISC_CONTROL0],
			  0x0001, 0x0001); /* sdk_tx_disable */

	/* disable DP */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
			  0x0000, 0x0001); /* tx_ln_dp_en */

	/* assert DP reset */
	SL_CSR_READ_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, &data64);
	SL_CSR_UPDATE(core_ldev, &data64, CFG_SERDES_TX_PMD_LN_TX_DP_H_RSTB, 0); /* ln_tx_dp_h_rstb */
	SL_CSR_WRITE_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX, data64);
	SL_CSR_FLUSH_LGRP_LANE_NUM(core_ldev, core_lgrp, asic_lane_num, CFG_SERDES_TX);

	/* power down */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  core_lgrp->core_ldev->serdes.addrs[SERDES_TX_CKRST_CTRL_TX_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
			  0x0001, 0x0001); /* tx_s_pwrdn */

	usleep_range(10000, 20000);  /* avoid power surge */

out:
	return;
}

int sl_core_hw_serdes_lane_tx_prbs_config(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = core_link->core_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME, "tx prbs config (serdes_lane_num = %u)", serdes_lane_num);

	/* PRBS Gen Mode Select */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD171, 0x000A, 0x000E);

	/* Set MSB for PRBS Mode Selection */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD171, 0x0000, 0x1000);

	/* PRBS Invert Disable*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD171, 0x0000, 0x0010);

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_tx_prbs_enable(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = core_link->core_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME, "tx prbs enable (serdes_lane_num = %u)", serdes_lane_num);

	/* Enable PRBS Generator */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD171, 0x0001, 0x0001);

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_tx_prbs_shrd_patt_gen_disable(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = core_link->core_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME,
			"tx prbs shared pattern gen disable (serdes_lane_num = %u)", serdes_lane_num);

	/* Disable Fixed Pattern Generation */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD170, 0x0000, 0x0001);

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_tx_prbs_remote_loopback_disable(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = core_link->core_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME,
			"tx prbs remote loopback disable (serdes_lane_num = %u)", serdes_lane_num);

	/* Disable Loopback */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD172, 0x0000, 0x0001);

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_lane_tx_prbs_checker_enable(struct sl_core_link *core_link, u8 serdes_lane_num)
{
	int                  rtn;
	struct sl_core_lgrp *core_lgrp;

	core_lgrp = core_link->core_lgrp;

	sl_core_log_dbg(core_link, LOG_NAME, "tx prbs checker enable (serdes_lane_num = %u)", serdes_lane_num);

	/* Disable PRBS checker */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD161, 0x0000, 0x0001);

	/* Enable PRBS checker */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, serdes_lane_num, 0,
			  0xD161, 0x0001, 0x0001);

	rtn = 0;
out:
	return rtn;
}
