// SPDX-License-Identifier: GPL-2.0
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifdef LINKTOOL
#include "linktool.h"
#include "sl_platform.h"
#else
#include <linux/types.h>
#include <linux/delay.h>

#include "sl_module.h"
#include "sl_asic.h"
#include "sl_platform.h"
#include "sl_core_ldev.h"
#include "sl_platform.h"
#include "sl_core_lgrp.h"
#include "base/sl_core_log.h"
#include "data/sl_core_data_lgrp.h"
#include "hw/sl_core_hw_pmi.h"
#include "hw/sl_core_hw_sbus.h"
#include "hw/sl_core_hw_serdes.h"
#include "hw/sl_core_hw_serdes_lane.h"
#include "hw/sl_core_hw_serdes_core.h"
#endif /* LINKTOOL */
#include "hw/sl_core_hw_serdes_fw.h"
#include "hw/sl_core_hw_serdes_addrs.h"

#define LOG_NAME SL_CORE_SERDES_LOG_NAME

#define SL_HW_SERDES_WAIT_UC_ACTIVE_TRIES 10
static int sl_core_hw_serdes_core_proc_reset_osprey(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16  data16;
	u8   x;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "proc reset osprey");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	/* toggle reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], 0x0000, 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], 0x0001, 0x0001); /* micro_micro_s_rstb */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0000, 0x0001); /* micro_cr_crc_calc_en */

	/* set the stack */
	if (SL_PLATFORM_IS_R2(core_lgrp->core_ldev))
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2],
				  (SL_HW_SERDES_FW_STACK_SIZE_R2 << 2), 0x7FFC); /* micro_core_stack_size */
	else if (SL_PLATFORM_IS_C2(core_lgrp->core_ldev))
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2],
				  (SL_HW_SERDES_FW_STACK_SIZE_C2 << 2), 0x7FFC); /* micro_core_stack_size */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2], 0x8000, 0x8000); /* micro_core_stack_en */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_COMMON_CLOCK], 0x0040, 0x0040); /* micro_clk_s_comclk_sel */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MDIO_MMDSEL_AER_COM_MDIO_BRCST_PORT_ADDR], 0x001F, 0x001F); /* mdio_brcst_port_addr */

	/* lanes in reset */
	for (x = 0; x < SL_SERDES_NUM_LANES; ++x)
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, x, 0,
				  addrs[SERDES_RXTXCOM_CKRST_CTRL_RXTXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
				  0x0000, 0x0001); /* ln_dp_en */

	usleep_range(10, 20);

	/* PLLs in reset */
	for (x = 0; x < SL_SERDES_NUM_PLLS; ++x)
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, x,
				  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], 0x0000, 0x2000); /* core_dp_s_rstb */

	usleep_range(10, 20);

	/* toggle reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], 0x0000, 0x0001); /* core_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], 0x0001, 0x0001); /* core_s_rstb */

	if (SL_PLATFORM_IS_SS2(core_lgrp->core_ldev)) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_CORE_PLL_COM_RESET_CONTROL_PLL_DP], 0x0002, 0x0002); /* core_dp_h_rstb_pkill */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 1,
				  addrs[SERDES_CORE_PLL_COM_RESET_CONTROL_PLL_DP], 0x0002, 0x0002); /* core_dp_h_rstb_pkill */
	}

	/* toggle reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], 0x0000, 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], 0x0001, 0x0001); /* micro_micro_s_rstb */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0000, 0x0001); /* micro_cr_crc_calc_en */

	/* set the stack */
	if (SL_PLATFORM_IS_R2(core_lgrp->core_ldev))
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2],
				  (SL_HW_SERDES_FW_STACK_SIZE_R2 << 2), 0x7FFC); /* micro_core_stack_size */
	else if (SL_PLATFORM_IS_C2(core_lgrp->core_ldev))
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2],
				  (SL_HW_SERDES_FW_STACK_SIZE_C2 << 2), 0x7FFC); /* micro_core_stack_size */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2], 0x8000, 0x8000); /* micro_core_stack_en */

	/* start the micro */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], 0x0001, 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_CLOCK_CONTROL0], 0x0001, 0x0001); /* micro_master_clk_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_RESET_CONTROL0], 0x0001, 0x0001); /* micro_master_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL0], 0x0001, 0x0001); /* micro_cr_access_en */
	/* NOTE:  ram init done during fw load */
	for (x = 0; x < SL_SERDES_NUM_MICROS; ++x) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_CLOCK_CONTROL0], 0x0001, 0x0001); /* micro_core_clk_en */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_RESET_CONTROL0], 0x0001, 0x0001); /* micro_core_rstb */
	}

	/* check the micro */
	for (x = 0; x < SL_HW_SERDES_WAIT_UC_ACTIVE_TRIES; ++x) {
		usleep_range(1000, 2000);
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], &data16); /* uc_active */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "micro init 0x%04X = 0x%04X",
				addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], data16);
		if ((data16 & 0x0002) == 0)
			continue;
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0], &data16); /* all uc_active */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "micro status 0x%04X = 0x%04X",
				addrs[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0], data16);
		if ((data16 & 0x000F) != SL_SERDES_ACTIVE_MICROS)
			continue;
		break;
	}
	if (x >= SL_HW_SERDES_WAIT_UC_ACTIVE_TRIES) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "uc active failed");
		rtn = -EIO;
		goto out;
	}
	sl_core_log_dbg(core_lgrp, LOG_NAME, "uc active");

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
			  addrs[SERDES_DIG_COM_TOP_USER_CONTROL_0], 0x04E2, 0xFFF); /* heartbeat_count */

	rtn = 0;
out:
	return rtn;
}

static int sl_core_hw_serdes_core_proc_reset_condor(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16  data16;
	u8   x;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "proc reset condor");

	addrs = core_lgrp->core_ldev->serdes.addrs;

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_micro_micro_s_rstb(0x0));			condor3_tc_acc_mwr_reg_u8(sa__, 0xdb0e,0x0001,0,wr_val)
EFUN(wrc_micro_micro_s_rstb(0x1));			condor3_tc_acc_mwr_reg_u8(sa__, 0xdb0e,0x0001,0,wr_val)
EFUN(wrc_micro_cr_crc_calc_en(0x0));			condor3_tc_acc_mwr_reg_u8(sa__, 0xd907,0x0001,0,wr_val)
EFUN(wrc_micro_core_stack_size(stack_size));		condor3_pc_acc_mwr_reg(sa__, 0xda0e,0x3fff,0,wr_val)
EFUN(wrc_micro_core_stack_en(1));			condor3_tc_acc_mwr_reg_u8(sa__, 0xda0e,0x8000,15,wr_val)
EFUN(wrc_uc_active(0));					condor3_tc_acc_mwr_reg_u8(sa__, 0xd101,0x0002,1,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], (0x0 << 0), 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], (0x1 << 0), 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], (0x0 << 0), 0x0001); /* micro_cr_crc_calc_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2], (SL_HW_SERDES_FW_STACK_SIZE_SS3 << 0), 0x3FFF); /* micro_core_stack_size */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL2], (0x1 << 15), 0x8000); /* micro_core_stack_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], (0x0 << 1), 0x0002); /* uc_active */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_bcm_serdes_ams_pll_i_en_ext_cmos_refclk_in(sa__, core_config->pll0_en_ext_cmos_refclk_in));	bcm_serdes_acc_mwr_reg_u8_pll(sa__,0xc004,0x0001,0,wr_val)
EFUN(wrc_bcm_serdes_heartbeat_count_1us(sa__, ((core_config->comclk/1000)*4)/1000));			bcm_serdes_acc_mwr_reg(sa__,0xd104,0x0fff,0,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_4], (0x0 << 0), 0x0001); /* pll_i_en_ext_cmos_refclk_in */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_DIG_COM_TOP_USER_CONTROL_0], (0x04E2 << 0), 0x0FFF); /* heartbeat_count_1us */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_micro_micro_s_rstb(0x1));		condor3_tc_acc_mwr_reg_u8(sa__, 0xdb0e,0x0001,0,wr_val)
EFUN(wrc_micro_master_clk_en (0x1));		condor3_tc_acc_mwr_reg_u8(sa__, 0xd800,0x0001,0,wr_val)
EFUN(wrc_micro_master_rstb   (0x1));		condor3_tc_acc_mwr_reg_u8(sa__, 0xd801,0x0001,0,wr_val)
EFUN(wrc_micro_cr_access_en  (0x1));		condor3_tc_acc_mwr_reg_u8(sa__, 0xda07,0x0001,0,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_D_COM_RMI_MICRO_CONTROL0], (0x1 << 0), 0x0001); /* micro_micro_s_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_CLOCK_CONTROL0], (0x1 << 0), 0x0001); /* micro_master_clk_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_RESET_CONTROL0], (0x1 << 0), 0x0001); /* micro_master_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_C_COM_RAM_CONTROL0], (0x1 << 0), 0x0001); /* micro_cr_access_en */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_micro_ra_init(0x2));			condor3_tc_acc_mwr_reg_u8(sa__, 0xd802,0x0300,8,wr_val)
EFUN(wrc_micro_ra_init(0x0));			condor3_tc_acc_mwr_reg_u8(sa__, 0xd802,0x0300,8,wr_val)
for each micro...
	CFUN(wrc_micro_core_clk_en(0x1));	condor3_tc_acc_mwr_reg_u8_micro(sa__, 0xdc00,0x0001,0,wr_val)
	CFUN(wrc_micro_m0p_gclk_frc(0));	condor3_tc_acc_mwr_reg_u8_micro(sa__, 0xdc05,0x0008,3,wr_val)
	CFUN(wrc_micro_core_rstb(0x1));		condor3_tc_acc_mwr_reg_u8_micro(sa__, 0xdc01,0x0001,0,wr_val)
rdc_uc_active());				condor3_tc_acc_rde_field_u8(sa__, 0xd101,14,15,__ERR)
reg_rdc_MICRO_B_COM_RMI_MICRO_SDK_STATUS0()	condor3_tc_acc_rde_reg(sa__, 0xd90a,__ERR)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], (0x2 << 8), 0x0300); /* micro_cr_access_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], (0x0 << 8), 0x0300); /* micro_cr_access_en */
	for (x = 0; x < SL_SERDES_NUM_MICROS; ++x) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_CLOCK_CONTROL0], (0x1 << 0), 0x0001); /* wrc_micro_core_clk_en */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_LOW_POWER_CONTROL0], (0x0 << 3), 0x0008); /* wrc_micro_m0p_gclk_frc */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_RESET_CONTROL0], (0x1 << 0), 0x0001); /* wrc_micro_core_rstb */
	}
	for (x = 0; x < SL_HW_SERDES_WAIT_UC_ACTIVE_TRIES; ++x) {
		usleep_range(1000, 2000);
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], &data16); /* uc_active */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "micro init 0x%04X = 0x%04X",
				addrs[SERDES_DIG_COM_RESET_CONTROL_PMD], data16);
		if ((data16 & 0x0003) == 0)
			continue;
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0], &data16); /* all uc_active */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "micro status 0x%04X = 0x%04X",
				addrs[SERDES_MICRO_B_COM_RMI_MICRO_SDK_STATUS0], data16);
		if ((data16 & 0x000F) != SL_SERDES_ACTIVE_MICROS)
			continue;
		break;
	}
	if (x >= SL_HW_SERDES_WAIT_UC_ACTIVE_TRIES) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "uc active failed");
		rtn = -EIO;
		goto out;
	}
	sl_core_log_dbg(core_lgrp, LOG_NAME, "uc active");

	rtn = 0;
out:
	return rtn;
}

static int sl_core_hw_serdes_core_clock_init_osprey(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "clock init osprey");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_2], 0x0000, 0x0060); /* pll_rtl_div_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_4], 0x0000, 0x0400); /* pll_i_en_ext_cml_refclk_in */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_4], 0x0000, 0x0200); /* pll_i_en_ext_cml_refclk_out */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_4], 0x0000, 0x0100); /* pll_i_en_ext_cmos_refclk_in */

	/* PLL in reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], 0x0000, 0x2000); /* core_dp_s_rstb */

	/* defaults set */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], 0x003B, 0x03FF); /* pll_fracn_ndiv_int */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11], 0x0000, 0xFFFF); /* fracn_ndiv_frac_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], 0x0000, 0x0003); /* pll_fracn_ndiv_frac_h */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], 0x0000, 0x0080); /* pll_refclk_freq2x_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], 0x0000, 0x0020); /* pll_refdiv2 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], 0x0000, 0x0040); /* pll_refdiv4 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_POWER_DOWN], 0x0000, 0x0002); /* pll_div4_2_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x1000, 0x3000); /* pll_pll_frac_mode */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0800, 0x0800); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], 0x0000, 0x0008); /* pll_en_lb_res */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], 0x0000, 0x0010); /* pll_en_lb_ind */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x0400); /* pll_lb_sel_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x0040, 0x0070); /* pll_rz_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x3800, 0x7800); /* pll_cp_calib_adj */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x03C0); /* pll_cap_l_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_3], 0x0000, 0x000F); /* pll_cap_r_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_3], 0x0002, 0x0007); /* pll_ictrl_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0000, 0x0010); /* pll_fracn_enable */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], 0x0030, 0x003C); /* pll_icp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x0000, 0x0180); /* pll_cp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], 0x1800, 0x1800); /* pll_fp3_r_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x0000, 0x000F); /* pll_fp3_c_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x0020); /* pll_en_offset_fbck */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x0010); /* pll_en_offset_refclk */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x000C); /* pll_fracn_offset_ctrl */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x0000, 0x0003); /* pll_pfd_pulse_adj */

	/* config set */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_POWER_DOWN], 0x0000, 0x0004); /* pll_pwrdn */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], 0x0010, 0x0010); /* pll_pwrdn_hbvco */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], 0x0008, 0x0008); /* pll_pwrdn_lbvco */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], 0x0008, 0x0008); /* pll_en_lb_res */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], 0x0010, 0x0010); /* pll_i_en_kvh */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], 0x0000, 0x0008); /* pll_pwrdn_lbvco */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x3000, 0x7800); /* pll_cp_calib_adj */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], 0x00C0, 0x03C0); /* pll_cap_l_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_3], 0x0003, 0x000F); /* pll_cap_r_pll0 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_3], 0x0002, 0x0007); /* pll_i_clkchnl */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_1], 0x0010, 0x0070); /* pll_rz_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CORE_CONFIG], 0x00C1, 0xFFFF); /* pll_uc_core_config */

	/* PLL out of reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], 0x2000, 0x2000); /* core_dp_s_rstb */

	usleep_range(5000, 10000);

	rtn = 0;
out:
	return rtn;
}

static int sl_core_hw_serdes_core_clock_init_condor_defaults_set(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "clock init condor defaults set");

	addrs = core_lgrp->core_ldev->serdes.addrs;

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_fracn_ndiv_int(0x3B));		condor3_pc_acc_mwr_reg_pll(sa__, 0xc00a,0xffc0,6,wr_val)
EFUN(wrc_ams_pll_fracn_ndiv_frac_l(0x0));	condor3_pc_acc_mwr_reg_pll(sa__, 0xc00b,0xfffe,1,wr_val)
EFUN(wrc_ams_pll_fracn_ndiv_frac_h(0x0));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0007,0,wr_val)
EFUN(wrc_ams_pll_refdiv2(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc001,0x0020,5,wr_val)
EFUN(wrc_ams_pll_refdiv4(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc001,0x0040,6,wr_val)
EFUN(wrc_ams_pll_div4_2_sel(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc307,0x1000,12,wr_val)
EFUN(wrc_ams_pll_pll_frac_mode(0x1));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00a,0x0018,3,wr_val)
EFUN(wrc_ams_pll_resetb_mmd(0x1));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00a,0x0004,2,wr_val)
EFUN(wrc_ams_pll_en_lb_res(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0002,1,wr_val)
EFUN(wrc_ams_pll_en_lb_ind(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0004,2,wr_val)
EFUN(wrc_ams_pll_lb_sel_pll(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x0010,4,wr_val)
EFUN(wrc_ams_pll_rz_sel(0x1));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0700,8,wr_val)
EFUN(wrc_ams_pll_cap_l_pll(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x000f,0,wr_val)
EFUN(wrc_ams_pll_cap_r_pll(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc002,0xf000,12,wr_val)
EFUN(wrc_ams_pll_ictrl_drv_l_pll(0x4));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc003,0x0038,3,wr_val)
EFUN(wrc_ams_pll_ictrl_drv_r_pll(0x4));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x0700,8,wr_val)
EFUN(wrc_ams_pll_ictrl_buf_pll(0x5));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc012,0xe000,13,wr_val)
EFUN(wrc_ams_pll_cm_ctrl_buf_pll(0x5));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc012,0x1c00,10,wr_val)
EFUN(wrc_ams_pll_div2_itail_ctrl(0x3));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc008,0xc000,14,wr_val)
EFUN(wrc_ams_pll_bmax(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc005,0x0001,0,wr_val)
EFUN(wrc_ams_pll_imode(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc006,0x07e0,5,wr_val)
EFUN(wrc_ams_pll_imax(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc005,0x007e,1,wr_val)
EFUN(wrc_ams_pll_fracn_enable(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc009,0x0001,0,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], (0x3B << 6), 0xFFC0); /* pll_franc_ndiv_int */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11], (0x0 << 1), 0xFFFE); /* pll_fracn_ndiv_frac_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], (0x0 << 0), 0x0007); /* pll_fracn_ndiv_frac_h */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], (0x0 << 5), 0x0020); /* pll_refdiv2 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], (0x0 << 6), 0x0040); /* pll_refdiv4 */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_POWER_DOWN_SELECT], (0x0 << 12), 0x1000); /* pll_div4_2_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], (0x1 << 3), 0x0018); /* pll_pll_frac_mode */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], (0x1 << 2), 0x0004); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 1), 0x0002); /* pll_en_lb_res */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 2), 0x0004); /* pll_en_lb_ind */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x0 << 4), 0x0010); /* pll_lb_sel_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x1 << 8), 0x0700); /* pll_rz_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x0 << 0), 0x000F); /* pll_cap_l_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_2], (0x0 << 12), 0xF000); /* pll_cap_r_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_3], (0x4 << 3), 0x0038); /* pll_ictrl_drv_l_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x4 << 8), 0x0700); /* pll_ictrl_drv_r_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_12], (0x5 << 13), 0xE000); /* pll_ictrl_buf_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_12], (0x5 << 10), 0x1C00); /* pll_cm_ctrl_buf_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_8], (0x3 << 14), 0xC000); /* pll_div2_itail_ctrl */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_5], (0x0 << 0), 0x0001); /* pll_bmax */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_6], (0x0 << 5), 0x07E0); /* pll_imode */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_5], (0x0 << 1), 0x007E); /* pll_imax */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_ENABLE], (0x0 << 0), 0x0001); /* pll_fracn_enable */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_icp_sel(0xd));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00d,0x003c,2,wr_val)
EFUN(wrc_ams_pll_rz_sel_high(0x2));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc013,0x3000,12,wr_val)
EFUN(wrc_ams_pll_cp_sel(0x2));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc001,0x0380,7,wr_val)
EFUN(wrc_ams_pll_cp_sel_extra(0x0));		condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x0800,11,wr_val)
EFUN(wrc_ams_pll_fp3_r_sel(0x3));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00f,0x0003,0,wr_val)
EFUN(wrc_ams_pll_fp3_c_sel(0x0));		condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x7800,11,wr_val)
EFUN(wrc_ams_pll_fracn_enable(0x0));		condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc009,0x0001,0,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], (0xD << 2), 0x003C); /* pll_icp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_13], (0x2 << 12), 0x3000); /* pll_rz_sel_high */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], (0x2 << 7), 0x0380); /* pll_cp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x0 << 11), 0x0800); /* pll_cp_sel_extra */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_4], (0x3 << 0), 0x0003); /* pll_fp3_r_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 11), 0x7800); /* pll_fp3_c_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_ENABLE], (0x0 << 0), 0x0001); /* pll_fracn_enable */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_iqbuf_bias_rx_r(0x4));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x0700,8,wr_val)
EFUN(wrc_ams_pll_iqbuf_bias_rx_l(0x4));;	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x0700,8,wr_val)
EFUN(wrc_ams_pll_iqbuf_en_lb_rx_r(0x0));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x4000,14,wr_val)
EFUN(wrc_ams_pll_iqbuf_en_lb_rx_l(0x0));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x4000,14,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_rx_r(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0007,0,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_rx_l(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0007,0,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_rx_r(0x2));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x01c0,6,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_rx_l(0x2));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x01c0,6,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x4 << 8), 0x0700); /* pll_iqbuf_bias_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x4 << 8), 0x0700); /* pll_iqbuf_bias_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x0 << 14), 0x4000); /* pll_iqbuf_en_lb_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x0 << 14), 0x4000); /* pll_iqbuf_en_lb_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x0 << 0), 0x0007); /* pll_iqbuf_band_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x0 << 0), 0x0007); /* pll_iqbuf_band_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x2 << 6), 0x01C0); /* pll_iqbuf_cm_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x2 << 6), 0x01C0); /* pll_iqbuf_cm_rx_l */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_iqbuf_bias_tx_r(0x6));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x3800,11,wr_val)
EFUN(wrc_ams_pll_iqbuf_bias_tx_l(0x6)); 	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x3800,11,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_tx_r(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0038,3,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_tx_l(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0038,3,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_tx_r(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0e00,9,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_tx_l(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0e00,9,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x6 << 11), 0x3800); /* pll_iqbuf_bias_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x6 << 11), 0x3800); /* pll_iqbuf_bias_tx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x0 << 3), 0x0038); /* pll_iqbuf_band_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x0 << 3), 0x0038); /* pll_iqbuf_band_tx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x0 << 9), 0x0E00); /* pll_iqbuf_cm_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x0 << 9), 0x0E00); /* pll_iqbuf_cm_tx_l */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_sdm_np5_en(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0100,8,wr_val)
EFUN(wrc_ams_pll_sdm_np75_en(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00d,0x4000,14,wr_val)
EFUN(wrc_ams_pll_sdm_np375_en(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00d,0x2000,13,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], (0x0 << 8), 0x0100); /* pll_sdm_np5_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], (0x0 << 14), 0x4000); /* pll_sdm_np75_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], (0x0 << 13), 0x2000); /* pll_sdm_np375_en */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_cp_calib_adj(0xA));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00f,0x03c0,6,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_4], (0xA << 6), 0x03C0); /* pll_cp_calib_adj */

out:
	return rtn;
}

static int sl_core_hw_serdes_core_clock_init_condor_config_set(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "clock init condor config set");

	addrs = core_lgrp->core_ldev->serdes.addrs;

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_pwrdn(0x0));			condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc204,0x0001,0,wr_val)
EFUN(wrc_ams_pll_pwrdn_hbvco(0x1));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc000,0x0010,4,wr_val)
EFUN(wrc_ams_pll_pwrdn_lbvco(0x1));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc000,0x0008,3,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], (0x0 << 0), 0x0001); /* pll_pwrdn */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], (0x1 << 4), 0x0010); /* pll_pwrdn_hbvco */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], (0x1 << 3), 0x0008); /* pll_pwrdn_lbvco */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_pwrdn_hbvco(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc000,0x0010,4,wr_val)
EFUN(wrc_ams_pll_en_lb_res(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0002,1,wr_val)
EFUN(wrc_ams_pll_en_lb_ind(0x0));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0004,2,wr_val)
EFUN(wrc_ams_pll_vcobuf_bandcntrl(0x4));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc011,0x0070,4,wr_val)
EFUN(wrc_ams_pll_ictrl_buf_pll(0x5));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc012,0xe000,13,wr_val)
EFUN(wrc_ams_pll_cm_ctrl_buf_pll(0x5));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc012,0x1c00,10,wr_val)
EFUN(wrc_ams_pll_div2_itail_ctrl(0x3));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc008,0xc000,14,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL], (0x0 << 4), 0x0010); /* pll_pwrdn_hbvco */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 1), 0x0002); /* pll_en_lb_res */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 2), 0x0004); /* pll_en_lb_ind */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_11], (0x4 << 4), 0x0070); /* pll_vcobuf_bandcntrl */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_12], (0x5 << 13), 0xE000); /* pll_ictrl_buf_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_12], (0x5 << 10), 0x1C00); /* pll_cm_ctrl_buf_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_8], (0x3 << 14), 0xC000); /* pll_div2_itail_ctrl */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_bmax(0x0));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc005,0x0001,0,wr_val)
EFUN(wrc_ams_pll_imode(0x3));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc006,0x07e0,5,wr_val)
EFUN(wrc_ams_pll_imax(0x3));			condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc005,0x007e,1,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_5], (0x0 << 0), 0x0001); /* pll_bmax */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_6], (0x3 << 5), 0x07E0); /* pll_imode */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_5], (0x3 << 1), 0x007E); /* pll_imax */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_cap_l_pll(cap_pll));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x000f,0,wr_val)
EFUN(wrc_ams_pll_cap_r_pll(cap_pll));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc002,0xf000,12,wr_val)
cap_pll = 0x4
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x4 << 0), 0x000F); /* pll_cap_l_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_2], (0x4 << 12), 0xF000); /* pll_cap_r_pll */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_ictrl_drv_l_pll(drv_pll));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc003,0x0038,3,wr_val)
EFUN(wrc_ams_pll_ictrl_drv_r_pll(drv_pll));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x0700,8,wr_val)
drv_pll = 0x5
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_3], (0x5 << 3), 0x0038); /* pll_ictrl_drv_l_pll */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x5 << 8), 0x0700); /* pll_ictrl_drv_r_pll */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_iqbuf_bias_rx_r(iqbuf_bias_rx_r));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x0700,8,wr_val)
EFUN(wrc_ams_pll_iqbuf_bias_rx_l(iqbuf_bias_rx_l));;	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x0700,8,wr_val)
EFUN(wrc_ams_pll_iqbuf_en_lb_rx_r(iqbuf_en_lb_rx_r));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x4000,14,wr_val)
EFUN(wrc_ams_pll_iqbuf_en_lb_rx_l(iqbuf_en_lb_rx_l));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x4000,14,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_rx_r(iqbuf_band_rx_r));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0007,0,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_rx_l(iqbuf_band_rx_l));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0007,0,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_rx_r(iqbuf_cm_rx_r));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x01c0,6,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_rx_l(iqbuf_cm_rx_l));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x01c0,6,wr_val)
iqbuf_bias_rx_r = 2;
iqbuf_bias_rx_l = 2;
iqbuf_en_lb_rx_r = 0;
iqbuf_en_lb_rx_l = 0;
iqbuf_band_rx_r = 2;
iqbuf_band_rx_l = 2;
iqbuf_cm_rx_r = 4;
iqbuf_cm_rx_l = 4;
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x2 << 8), 0x0700); /* pll_iqbuf_bias_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x2 << 8), 0x0700); /* pll_iqbuf_bias_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x0 << 14), 0x4000); /* pll_iqbuf_en_lb_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x0 << 14), 0x4000); /* pll_iqbuf_en_lb_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x2 << 0), 0x0007); /* pll_iqbuf_band_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x2 << 0), 0x0007); /* pll_iqbuf_band_rx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x4 << 6), 0x01C0); /* pll_iqbuf_cm_rx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x4 << 6), 0x01C0); /* pll_iqbuf_cm_rx_l */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_iqbuf_bias_tx_r(iqbuf_bias_tx_r));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc015,0x3800,11,wr_val)
EFUN(wrc_ams_pll_iqbuf_bias_tx_l(iqbuf_bias_tx_l));;	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc018,0x3800,11,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_tx_r(iqbuf_band_tx_r));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0038,3,wr_val)
EFUN(wrc_ams_pll_iqbuf_band_tx_l(iqbuf_band_tx_l));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0038,3,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_tx_r(iqbuf_cm_tx_r));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc016,0x0e00,9,wr_val)
EFUN(wrc_ams_pll_iqbuf_cm_tx_l(iqbuf_cm_tx_l));		condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc019,0x0e00,9,wr_val)
iqbuf_bias_tx_r = 6;
iqbuf_bias_tx_l = 6;
iqbuf_band_tx_r = 0;
iqbuf_band_tx_l = 0;
iqbuf_cm_tx_r = 0;
iqbuf_cm_tx_l = 0;
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_15], (0x6 << 11), 0x3800); /* pll_iqbuf_bias_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_18], (0x6 << 11), 0x3800); /* pll_iqbuf_bias_tx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x0 << 3), 0x0038); /* pll_iqbuf_band_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x0 << 3), 0x0038); /* pll_iqbuf_band_tx_l */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_16], (0x0 << 9), 0x0E00); /* pll_iqbuf_cm_tx_r */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_19], (0x0 << 9), 0x0E00); /* pll_iqbuf_cm_tx_l */

out:
	return rtn;
}

static int sl_core_hw_serdes_core_clock_init_condor(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "clock init condor");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	/* PLL in reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], (0x0 << 13), 0x2000); /* core_dp_s_rstb */

	rtn = sl_core_hw_serdes_core_clock_init_condor_defaults_set(core_lgrp);
	if (rtn) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_clock_init_condor_defaults_set failed [%d]", rtn);
		goto out;
	}

	rtn = sl_core_hw_serdes_core_clock_init_condor_config_set(core_lgrp);
	if (rtn) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_clock_init_condor_config_set failed [%d]", rtn);
		goto out;
	}

	/* PLL out of reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL], (0x1 << 13), 0x2000); /* core_dp_s_rstb */

	usleep_range(5000, 10000);

	rtn = 0;
out:
	return rtn;
}

#ifdef LINKTOOL
static int sl_core_hw_serdes_core_lgrp_reset(struct sl_core_lgrp *core_lgrp)
{
	(void)core_lgrp;

	/* empty */
	return 0;
}
#else
static int sl_core_hw_serdes_core_lgrp_reset(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u8   lane_num;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "reset");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	for (lane_num = 0; lane_num < SL_SERDES_NUM_LANES; ++lane_num) {
		/* TX */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_TXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
				  0x0000, 0x0001); /* tx_ln_dp_s_rstb */
		usleep_range(10, 20);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_TXCOM_CKRST_CTRL_TXCOM_LN_S_RSTB_CONTROL],
				  0x0000, 0x0001); /* tx_ln_s_rstb */
		usleep_range(10, 20);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_TXCOM_CKRST_CTRL_TXCOM_LN_S_RSTB_CONTROL],
				  0x0001, 0x0001); /* tx_ln_s_rstb */
		/* RX */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_RXCOM_LANE_CLK_RESET_N_POWERDOWN_CONTROL],
				  0x0000, 0x0001); /* rx_ln_dp_s_rstb */
		usleep_range(10, 20);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_RXCOM_CKRST_CTRL_RXCOM_LN_S_RSTB_CONTROL],
				  0x0000, 0x0001); /* rx_ln_s_rstb */
		usleep_range(10, 20);
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, lane_num, 0,
				  addrs[SERDES_RXCOM_CKRST_CTRL_RXCOM_LN_S_RSTB_CONTROL],
				  0x0001, 0x0001); /* rx_ln_s_rstb */
	}

	rtn = 0;
out:
	return rtn;
}
#endif

int sl_core_hw_serdes_core_init(struct sl_core_lgrp *core_lgrp)
{
	int rtn;
	u64 trace_map;

	if (!SL_PLATFORM_IS_HARDWARE(core_lgrp->core_ldev))
		return 0;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "core init");

	trace_map = sl_serdes_core_io_trace_lgrp_map_get();
	sl_core_data_lgrp_io_trace_set(core_lgrp, test_bit(core_lgrp->num, (unsigned long *)&trace_map));

	if (SL_PLATFORM_IS_SS2(core_lgrp->core_ldev)) {
		rtn = sl_core_hw_serdes_core_proc_reset_osprey(core_lgrp);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_proc_reset_osprey failed [%d]", rtn);
			goto out;
		}
		rtn = sl_core_hw_serdes_core_clock_init_osprey(core_lgrp);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_clock_init_osprey failed [%d]", rtn);
			goto out;
		}
	} else if (SL_PLATFORM_IS_SS3(core_lgrp->core_ldev)) {
		rtn = sl_core_hw_serdes_core_proc_reset_condor(core_lgrp);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_proc_reset_condor failed [%d]", rtn);
			goto out;
		}
		rtn = sl_core_hw_serdes_core_clock_init_condor(core_lgrp);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_clock_init_condor failed [%d]", rtn);
			goto out;
		}
	}
	rtn = sl_core_hw_serdes_core_lgrp_reset(core_lgrp);
	if (rtn) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_lgrp_reset failed [%d]", rtn);
		goto out;
	}

	rtn = 0;
out:
	sl_core_data_lgrp_io_trace_set(core_lgrp, false);
	return rtn;
}

static int sl_core_hw_serdes_core_pll_set_osprey(struct sl_core_lgrp *core_lgrp, u16 clocking, u16 tx_pll_bw)
{
	int  rtn;
	u16 *addrs;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "pll set osprey");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0000, 0x0800); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0800, 0x0800); /* pll_resetb_mmd */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12],
			  0x0000, 0x0008); /* pll_i_ndiv_valid */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x1000, 0x3000); /* pll_pll_frac_mode */

	if (clocking == SL_CORE_HW_SERDES_CLOCKING_82P5) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10],
				  0x0052, 0x03FF); /* pll_fracn_ndiv_int */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11],
				  0x0000, 0xFFFF); /* fracn_ndiv_frac_l */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12],
				  0x0002, 0x0003); /* pll_fracn_ndiv_frac_h */
	} else {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10],
				  0x0055, 0x03FF); /* pll_fracn_ndiv_int */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11],
				  0x0000, 0xFFFF); /* fracn_ndiv_frac_l */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12],
				  0x0000, 0x0003); /* pll_fracn_ndiv_frac_h */
	}

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12],
			  0x0008, 0x0008); /* pll_i_ndiv_valid */
	usleep_range(10, 20);
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12],
			  0x0000, 0x0008); /* pll_i_ndiv_valid */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], tx_pll_bw, 0x003C); /* pll_icp_sel */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0000, 0x0800); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_RESET2], 0x0800, 0x0800); /* pll_resetb_mmd */

	rtn = 0;
out:
	return rtn;
}

static int sl_core_hw_serdes_core_pll_set_condor(struct sl_core_lgrp *core_lgrp, u16 clocking, u16 tx_pll_bw)
{
	int  rtn;
	u16 *addrs;

	(void)tx_pll_bw; /* FIXME: how to set this? */

	sl_core_log_dbg(core_lgrp, LOG_NAME, "pll set condor");

	addrs = core_lgrp->core_ldev->serdes.addrs;

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_icp_sel(icp_sel));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00d,0x003c,2,wr_val)
EFUN(wrc_ams_pll_rz_sel_high(rz_sel_high));					condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc013,0x3000,12,wr_val)
EFUN(wrc_ams_pll_rz_sel(rz_sel));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x0700,8,wr_val)
EFUN(wrc_ams_pll_cp_sel(cp_sel));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc001,0x0380,7,wr_val)
EFUN(wrc_ams_pll_fp3_r_sel(fp3_r_sel));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00f,0x0003,0,wr_val)
EFUN(wrc_ams_pll_fp3_c_sel(fp3_c_sel));						condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc00e,0x7800,11,wr_val)
EFUN(wrc_ams_pll_fracn_enable(fracn_enable));					condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc009,0x0001,0,wr_val)
EFUN(wrc_ams_pll_cp_sel_extra(cp_sel_extra));					condor3_tc_acc_mwr_reg_u8_pll(sa__, 0xc010,0x0800,11,wr_val)
icp_sel = 0xD,
rz_sel_high = 0x2
rz_sel = 0x5
cp_sel = 0x0
fp3_r_sel = 0x3
fp3_c_sel = 0x0
fracn_enable = 0
cp_sel_extra = 0
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_SELECT], (0xD << 2), 0x003C); /* pll_icp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_13], (0x2 << 12), 0x3000); /* pll_rz_sel_high */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x5 << 8), 0x0700); /* pll_rz_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_PLL_CONTROL_1], (0x0 << 7), 0x0380); /* pll_cp_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_4], (0x3 << 0), 0x0003); /* pll_fp3_r_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_0], (0x0 << 11), 0x7800); /* pll_fp3_c_sel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_ENABLE], (0x0 << 0), 0x0001); /* pll_fracn_enable */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_COM_B_PLL_CTRL_2], (0x0 << 11), 0x0800); /* pll_cp_sel_extra */

/* FIXME: temporarily leave in place for reference.
EFUN(wrc_ams_pll_resetb_mmd(0x0));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00a,0x0004,2,wr_val)
EFUN(wrc_ams_pll_resetb_mmd(0x1));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00a,0x0004,2,wr_val)
EFUN(wrc_ams_pll_i_ndiv_valid(0x0));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0010,4,wr_val)
EFUN(wrc_ams_pll_pll_frac_mode(0x1));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00a,0x0018,3,wr_val)
EFUN(wrc_ams_pll_fracn_ndiv_int   (pll_fracn_ndiv_int));			condor3_pc_acc_mwr_reg_pll(sa__, 0xc00a,0xffc0,6,wr_val)
EFUN(wrc_ams_pll_fracn_ndiv_frac_l(_ndiv_frac_l(pll_fracn_div)));		condor3_pc_acc_mwr_reg_pll(sa__, 0xc00b,0xfffe,1,wr_val)
EFUN(wrc_ams_pll_fracn_ndiv_frac_h((uint8_t)(_ndiv_frac_h(pll_fracn_div))));	condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0007,0,wr_val)
EFUN(wrc_ams_pll_rstb_rtl_div(0));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc007,0x0002,1,wr_val)
EFUN(wrc_ams_pll_rstb_rtl_div(1));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc007,0x0002,1,wr_val)
EFUN(wrc_ams_pll_i_ndiv_valid(0x1));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0010,4,wr_val)
EFUN(USR_DELAY_US(5));
EFUN(wrc_ams_pll_i_ndiv_valid(0x0));						condor3_pc_acc_mwr_reg_u8_pll(sa__, 0xc00c,0x0010,4,wr_val)
reg_wrc_CORE_PLL_COM_PLL_UC_CORE_CONFIG(wr_val)					condor3_pc_acc_wr_reg_pll(sa__, 0xc20d,wr_val)
*/
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], (0 << 2), 0x0004); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], (1 << 2), 0x0004); /* pll_resetb_mmd */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], (0 << 4), 0x0010); /* pll_i_ndiv_valid */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], (1 << 3), 0x0018); /* pll_pll_frac_mode */

	if (clocking == SL_CORE_HW_SERDES_CLOCKING_82P5) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], 0x1480, 0xFFC0); /* pll_fracn_ndiv_int */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11], 0x0000, 0xFFFE); /* pll_fracn_ndiv_frac_l */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], 0x0002, 0x0007); /* pll_fracn_ndiv_frac_h */
	} else {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_10], 0x1540, 0xFFC0); /* pll_fracn_ndiv_int */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_11], 0x0000, 0xFFFE); /* pll_fracn_ndiv_frac_l */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], 0x0000, 0x0007); /* pll_fracn_ndiv_frac_h */
	}

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_7], (0 << 1), 0x0002); /* pll_rstb_rtl_div */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CONTROL_7], (1 << 1), 0x0002); /* pll_rstb_rtl_div */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], (1 << 4), 0x0010); /* pll_i_ndiv_valid */
	usleep_range(10, 20);
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_AMS_PLL_COM_PLL_CONTROL_12], (0 << 4), 0x0010); /* pll_i_ndiv_valid */

// FIXME: in aapl code there is a calculation for this value
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_PLL_CORE_CONFIG], 0x00C1, 0xFFFF); /* pll_uc_core_config */

	rtn = 0;
out:
	return rtn;
}

static int sl_core_hw_serdes_core_pll_check(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16  data16;
	u16 *addrs;
	u8   x;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "pll check");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	for (x = 0; x < 3; ++x) {
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_PLL_CAL_COM_STS_0], &data16);
		sl_core_log_dbg(core_lgrp, LOG_NAME, "0x%X = 0x%X", addrs[SERDES_PLL_CAL_COM_STS_0], data16);
		if (SL_PLATFORM_IS_SS2(core_lgrp->core_ldev)) {
			if ((data16 & 0x0200) == 0x0200) {
				sl_core_log_dbg(core_lgrp, LOG_NAME, "pll locked");
				rtn = 0;
				goto out;
			}
		} else if (SL_PLATFORM_IS_SS3(core_lgrp->core_ldev)) {
			if ((data16 & 0x0001) == 0x0001) {
				sl_core_log_dbg(core_lgrp, LOG_NAME, "pll locked");
				rtn = 0;
				goto out;
			}
		}
	}
	sl_core_log_err(core_lgrp, LOG_NAME, "pll lock failed");

	rtn = -EIO;
out:
	return rtn;
}

int sl_core_hw_serdes_core_pll(struct sl_core_lgrp *core_lgrp, u16 clocking, u16 tx_pll_bw)
{
	int  rtn;
	u16 *addrs;
	u64  trace_map;

	if (!SL_PLATFORM_IS_HARDWARE(core_lgrp->core_ldev))
		return 0;

	if (core_lgrp->serdes.clocking == clocking) {
		sl_core_log_dbg(core_lgrp, LOG_NAME, "pll clocking already set");
		return 0;
	}

	sl_core_log_dbg(core_lgrp, LOG_NAME, "pll");

	trace_map = sl_serdes_core_io_trace_lgrp_map_get();
	sl_core_data_lgrp_io_trace_set(core_lgrp, test_bit(core_lgrp->num, (unsigned long *)&trace_map));

	addrs = core_lgrp->core_ldev->serdes.addrs;

	/* PLL in reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL],
			  0x0000, 0x2000); /* core_dp_s_rstb */

	if (SL_PLATFORM_IS_SS2(core_lgrp->core_ldev)) {
		rtn = sl_core_hw_serdes_core_pll_set_osprey(core_lgrp, clocking, tx_pll_bw);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_pll_set_osprey failed [%d]", rtn);
			goto out;
		}
	} else if (SL_PLATFORM_IS_SS3(core_lgrp->core_ldev)) {
		rtn = sl_core_hw_serdes_core_pll_set_condor(core_lgrp, clocking, tx_pll_bw);
		if (rtn) {
			sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_pll_set_condor failed [%d]", rtn);
			goto out;
		}
	}

	/* PLL out of reset */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
			  addrs[SERDES_CORE_PLL_COM_TOP_USER_CONTROL],
			  0x2000, 0x2000); /* core_dp_s_rstb */

	usleep_range(5000, 10000);

	rtn = sl_core_hw_serdes_core_pll_check(core_lgrp);
	if (rtn) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "core_pll_check failed [%d]", rtn);
		goto out;
	}

	core_lgrp->serdes.clocking = clocking;

	rtn = 0;
out:
	sl_core_data_lgrp_io_trace_set(core_lgrp, false);
	return rtn;
}
