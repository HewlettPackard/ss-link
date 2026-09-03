// SPDX-License-Identifier: GPL-2.0
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifdef LINKTOOL
#include "linktool.h"
#else
#include <linux/types.h>
#include <linux/umh.h>
#include <linux/delay.h>
#include <linux/firmware.h>

#include "sl_platform.h"
#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "base/sl_core_log.h"
#include "hw/sl_core_hw_pmi.h"
#include "hw/sl_core_hw_sbus.h"
#include "hw/sl_core_hw_sbus_pmi.h"
#endif /* LINKTOOL */
#include "hw/sl_core_hw_serdes_fw.h"
#include "hw/sl_core_hw_serdes_addrs.h"

#define LOG_NAME SL_CORE_SERDES_LOG_NAME

#define SL_HW_SERDES_INIT_CHECK_TRIES 50
int sl_core_hw_serdes_fw_setup(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	int  x;
	u16  data16;
	u16 *addrs;

	if (!SL_PLATFORM_IS_HARDWARE(core_lgrp->core_ldev))
		return 0;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "fw setup");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	SL_CORE_HW_SBUS_FIELD_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 48, 0x0, 1, 0x1); /* POR_H_RSTB_SBUS */
	SL_CORE_HW_SBUS_FIELD_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 48, 0x1, 2, 0x1); /* POR_H_RSTB_GATE */
	usleep_range(1000, 2000);
	SL_CORE_HW_SBUS_FIELD_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 48, 0x1, 1, 0x1); /* POR_H_RSTB_SBUS */

	for (x = 0; x < SL_SERDES_NUM_MICROS; ++x) {
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_CLOCK_CONTROL0], 0x0000, 0x0001); /* micro_core_clk_en */
		SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, x,
				  addrs[SERDES_MICRO_E_COM_MICRO_CORE_RESET_CONTROL0], 0x0000, 0x0001); /* micro_core_rstb */
	}

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_C_COM_RAM_CONTROL0], 0x0001, 0x0001); /* micro_cr_access_en */

	SL_CORE_HW_SBUS_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 0, 0x80000000); /* enable access to PRAM */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_A_COM_CLOCK_CONTROL0], 0x0001, 0x0001); /* micro_master_clk_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_A_COM_RESET_CONTROL0], 0x0000, 0x0001); /* micro_master_rstb */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_A_COM_RESET_CONTROL0], 0x0001, 0x0001); /* micro_master_rstb */

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_C_COM_RAM_CONTROL0], 0x0000, 0x0002); /* micro_cr_access_en */

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], 0x0100, 0x0300); /* micro_ra_init */
	for (x = 0; x < SL_HW_SERDES_INIT_CHECK_TRIES; ++x) {
		usleep_range(1000, 2000);
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
				  addrs[SERDES_MICRO_A_COM_AHB_STATUS0], &data16); /* micro_ra_initdone */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "fw setup code RAM init 0x%X = 0x%X",
				addrs[SERDES_MICRO_A_COM_AHB_STATUS0], data16);
		if ((data16 & 0x0001) != 0)
			break;
	}
	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], 0x0000, 0x0300); /* micro_ra_init */
	if (x >= SL_HW_SERDES_INIT_CHECK_TRIES) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "fw setup RAM init timeout");
		rtn = -EIO;
		goto out;
	}

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], 0x0200, 0x0300); /* micro_ra_init */
	for (x = 0; x < SL_HW_SERDES_INIT_CHECK_TRIES; ++x) {
		usleep_range(1000, 2000);
		SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0xFF, 0,
				  addrs[SERDES_MICRO_A_COM_AHB_STATUS0], &data16); /* micro_ra_initdone */
		sl_core_log_dbg(core_lgrp, LOG_NAME, "fw setup code RAM init 0x%X = 0x%X",
				addrs[SERDES_MICRO_A_COM_AHB_STATUS0], data16);
		if ((data16 & 0x0001) != 0)
			break;
	}
	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_AHB_CONTROL0], 0x0000, 0x0300); /* micro_ra_init */
	if (x >= SL_HW_SERDES_INIT_CHECK_TRIES) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME, "fw setup code RAM init timeout");
		rtn = -EIO;
		goto out;
	}

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0004, 0x0004); /* micro_cr_crc_prtsel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0000, 0x0004); /* micro_cr_crc_prtsel */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0002, 0x0002); /* micro_cr_crc_init */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0000, 0x0002); /* micro_cr_crc_init */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0001, 0x0001); /* micro_cr_crc_calc_en */

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_LSW], 0x0000, 0xFFFC); /* micro_pramif_ahb_wraddr_lsw */
	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_PRAMIF_AHB_WRADDR_MSW], 0x0000, 0xFFFF); /* micro_pramif_ahb_wraddr_msw */

	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_A_COM_RESET_CONTROL0], 0x8000, 0x8000); /* micro_pram_if_rstb */
	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_PRAMIF_CONTROL0], 0x0001, 0x0001); /* micro_pramif_en */

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_fw_write(struct sl_core_lgrp *core_lgrp)
{
	int                    rtn;
	u32                    x;
	u32                    data32;
	const struct firmware *fw;

	fw = core_lgrp->core_ldev->serdes.fw;

	if (!SL_PLATFORM_IS_HARDWARE(core_lgrp->core_ldev))
		return 0;

	if (fw->size % sizeof(data32)) {
		sl_core_log_err_trace(core_lgrp, LOG_NAME,
				      "fw write not 32-bit aligned (size = %lu bytes)", fw->size);
		return -EINVAL;
	}

	sl_core_log_dbg(core_lgrp, LOG_NAME, "fw write (size = %lu bytes)", fw->size);

	for (x = 0; x < fw->size; x += 4) {
		data32 = ((u32)fw->data[x] |
			((u32)fw->data[x + 1] << 8) |
			((u32)fw->data[x + 2] << 16) |
			((u32)fw->data[x + 3] << 24));
		SL_CORE_HW_SBUS_WR(core_lgrp, 0xFA, 10, data32);
	}

	rtn = 0;
out:
	return rtn;
}

int sl_core_hw_serdes_fw_finish(struct sl_core_lgrp *core_lgrp)
{
	int  rtn;
	u16  data16;
	u16 *addrs;

	if (!SL_PLATFORM_IS_HARDWARE(core_lgrp->core_ldev))
		return 0;

	sl_core_log_dbg(core_lgrp, LOG_NAME, "fw finish");

	addrs = core_lgrp->core_ldev->serdes.addrs;

	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_C_COM_RAM_CONTROL0], 0x0002, 0x0002); /* micro_cr_access_en */
	SL_CORE_HW_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCCONTROL0], 0x0000, 0x0001); /* micro_cr_crc_calc_en */
	SL_CORE_HW_SBUS_PMI_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, core_lgrp->serdes.dt.dev_id, 0, 0,
			       addrs[SERDES_MICRO_A_COM_PRAMIF_CONTROL0], 0x0000, 0x0001); /* micro_pramif_en */

	SL_CORE_HW_SBUS_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 0, 0x00000000); /* disable access to PRAM */

	SL_CORE_HW_PMI_RD(core_lgrp, core_lgrp->serdes.dt.dev_id, 0, 0,
			  addrs[SERDES_MICRO_B_COM_RMI_RAM_CR_CRCSTATUS0], &data16); /* micro_cr_crc_checksum */

	if (SL_PLATFORM_IS_R2(core_lgrp->core_ldev)) {
		if (data16 != SL_HW_SERDES_FW_IMAGE_CRC_R2) {
			sl_core_log_err(core_lgrp, LOG_NAME,
					"fw finish crc check failure (crc = 0x%04X, expected = 0x%04X)",
					data16, SL_HW_SERDES_FW_IMAGE_CRC_R2);
			rtn = -EIO;
			goto out;
		}
	} else if (SL_PLATFORM_IS_C2(core_lgrp->core_ldev)) {
		if (data16 != SL_HW_SERDES_FW_IMAGE_CRC_C2) {
			sl_core_log_err(core_lgrp, LOG_NAME,
					"fw finish crc check failure (crc = 0x%04X, expected = 0x%04X)",
					data16, SL_HW_SERDES_FW_IMAGE_CRC_C2);
			rtn = -EIO;
			goto out;
		}
	} else if (SL_PLATFORM_IS_R3(core_lgrp->core_ldev)) {
		if (data16 != SL_HW_SERDES_FW_IMAGE_CRC_R3) {
			sl_core_log_err(core_lgrp, LOG_NAME,
					"fw finish crc check failure (crc = 0x%04X, expected = 0x%04X)",
					data16, SL_HW_SERDES_FW_IMAGE_CRC_R3);
			rtn = -EIO;
			goto out;
		}
	} else if (SL_PLATFORM_IS_C3(core_lgrp->core_ldev)) {
		if (data16 != SL_HW_SERDES_FW_IMAGE_CRC_C3) {
			sl_core_log_err(core_lgrp, LOG_NAME,
					"fw finish crc check failure (crc = 0x%04X, expected = 0x%04X)",
					data16, SL_HW_SERDES_FW_IMAGE_CRC_C3);
			rtn = -EIO;
			goto out;
		}
	} else {
		sl_core_log_err(core_lgrp, LOG_NAME, "fw finish unknown platform");
		rtn = -EIO;
		goto out;
	}

	rtn = 0;
out:
	return rtn;
}
