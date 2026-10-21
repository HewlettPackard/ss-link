// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include "linktool.h"

static u8 log = 0;

void cmds_log_set(u8 val)
{
	log = val;
}

void lt_sbus_wr(u8 chip, u8 ring, u8 dev_addr, u8 reg_addr, u32 data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;

	(void)chip;
	(void)ring;

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	LOG_DBG(log, "sbus wr (dev_addr = 0x%02X, reg_addr = 0x%02X, data = 0x%X)\n",
		(dev_addr & 0xFF), (reg_addr & 0xFF), data32);

	rtn = sbus_wr(&core_lgrp, dev_addr, reg_addr, data32);
	if (rtn) {
		LOG_ERR("sbus wr (rtn = %d)\n", rtn);
		return;
	}

	LOG_INFO("sbus wr 0x%X to 0x%X\n", data32, reg_addr);
}

void lt_sbus_rd(u8 chip, u8 ring, u8 dev_addr, u8 reg_addr, u32 *data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;

	(void)chip;
	(void)ring;

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	LOG_DBG(log, "sbus rd\n");

	rtn = sbus_rd(&core_lgrp, dev_addr, reg_addr, data32);
	if (rtn) {
		LOG_ERR("sbus rd (rtn = %d)\n", rtn);
		return;
	}

	LOG_DBG(log, "sbus rd (dev_addr = 0x%02X, reg_addr = 0x%02X, data = 0x%X)\n",
		(dev_addr & 0xFF), (reg_addr & 0xFF), *data32);

	LOG_INFO("sbus rd 0x%X from 0x%X\n", *data32, reg_addr);
}

void lt_pmi_wr(u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	u16                 data16;

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	LOG_DBG(log, "pmi wr\n");

	data16 = data32 & 0xFFFF;

	LOG_DBG(log, "pmi wr (dev_id = %u, lane = %u, pll = %u, pmi_addr = 0x%02X, data = 0x%04X)\n",
		dev_id, lane, pll, pmi_addr, data16);

	rtn = sbus_pmi_wr(&core_lgrp, 0x0C, dev_id, lane, pll, pmi_addr, data16, 0xFFFF);
	if (rtn) {
		LOG_ERR("pmi wr (rtn = %d)\n", rtn);
		return;
	}

	LOG_INFO("pmi wr 0x%X to 0x%X\n", data16, pmi_addr);
}

void lt_pmi_rd(u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 *data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	u16                 data16;

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	LOG_DBG(log, "pmi rd\n");

	rtn = sbus_pmi_rd(&core_lgrp, 0x0C, dev_id, lane, pll, pmi_addr, 0xFFFF, &data16);
	if (rtn) {
		LOG_ERR("pmi rd (rtn = %d)\n", rtn);
		return;
	}

	*data32 = data16;

	LOG_DBG(log, "pmi rd (dev_id = %u, lane = %u, pll = %u, pmi_addr = 0x%04X, data = 0x%04X)\n",
		dev_id, lane, pll, pmi_addr, data16);

	LOG_INFO("pmi rd 0x%X from 0x%X\n", data16, pmi_addr);
}

void lt_sbus_pmi_wr(u8 dev_addr, u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	u16                 data16;

	LOG_DBG(log, "sbus pmi wr\n");

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	data16 = data32 & 0xFFFF;

	LOG_DBG(log, "sbus pmi wr (dev_id = %u, lane = %u, pll = %u, pmi_addr = 0x%04X, data = 0x%04X)\n",
		dev_id, lane, pll, pmi_addr, data16);

	rtn = sbus_pmi_wr(&core_lgrp, dev_addr, dev_id, lane, pll, pmi_addr, data16, 0xFFFF);
	if (rtn) {
		LOG_ERR("sbus pmi wr (rtn = %d)\n", rtn);
		return;
	}

	LOG_INFO("sbus pmi wr 0x%X to 0x%X\n", data16, pmi_addr);
}

void lt_sbus_pmi_rd(u8 dev_addr, u8 dev_id, u8 lane, u8 pll, u16 pmi_addr, u32 *data32)
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	u16                 data16;

	LOG_DBG(log, "sbus pmi rd\n");

	memset(&core_lgrp, 0, sizeof(struct sl_core_lgrp));

	rtn = sbus_pmi_rd(&core_lgrp, dev_addr, dev_id, lane, pll, pmi_addr, 0xFFFF, &data16);
	if (rtn) {
		LOG_ERR("sbus pmi rd (rtn = %d)\n", rtn);
		return;
	}

	*data32 = data16;

	LOG_DBG(log, "sbus pmi rd (dev_id = %u, lane = %u, pll = %u, pmi_addr = 0x%04X, data = 0x%04X)\n",
		dev_id, lane, pll, pmi_addr, data16);

	LOG_INFO("sbus pmi rd 0x%X from 0x%X\n", data16, pmi_addr);
}

void lt_info_get()
{
	u32 data32;

	LOG_DBG(log, "info get\n");

	/* hard code */
	lt_sbus_rd(0, 0, 0x0C, 0xFE, &data32);

	LOG_INFO("ip rev = 0x%X\n", ((data32 & 0xFFFF0000) >> 16));
}

static int lt_fw_write(struct sl_core_lgrp *core_lgrp)
{
	int                    rtn;
	u32                    x;
	u32                    data32;
	const struct firmware *fw;

	LOG_DBG(log, "fw write\n");

	fw = core_lgrp->core_ldev->serdes.fw;

	for (x = 0; x < fw->size; x += 4) {
		data32 = (fw->data[x] |
			(fw->data[x+1] << 8) |
			(fw->data[x+2] << 16) |
			(fw->data[x+3] << 24));
		SL_CORE_HW_SBUS_WR(core_lgrp, core_lgrp->serdes.dt.dev_addr, 10, data32);
	}

	rtn = 0;
out:
	return rtn;
}

#include "hw/sl_core_hw_serdes_condor.h"
void lt_init(struct sl_core_ldev *core_ldev, struct sl_core_lgrp *core_lgrp)
{
	memset(core_lgrp, 0, sizeof(struct sl_core_lgrp));
	memset(core_ldev, 0, sizeof(struct sl_core_ldev));

	core_ldev->platform                = PLATFORM_ASIC;
	core_ldev->device_id               = DEVICE_ID_C3;

	core_lgrp->core_ldev               = core_ldev;
// FIXME: what else is needed here?
	core_lgrp->serdes.dt.dev_addr      = lt_dev_addr_get();
	core_lgrp->serdes.dt.dev_id        = lt_dev_id_get();
// FIXME: hardcode for condor
	core_lgrp->core_ldev->serdes.addrs = serdes_addrs_condor;
}

#include "hw/sl_core_hw_serdes_fw.h"
#include "hw/ucode/ss3.h"
void lt_fw_load()
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	struct sl_core_ldev core_ldev;
	struct firmware     fw;

	LOG_DBG(log, "fw load\n");

	lt_init(&core_ldev, &core_lgrp);

	fw.size                        = CONDOR3_PC_UCODE_IMAGE_SIZE;
	fw.data                        = condor3_pc_ucode_image;
	core_lgrp.core_ldev->serdes.fw = &fw;

	LOG_DBG(log, "fw load (addr = 0x%X, id = 0x%X)\n", core_lgrp.serdes.dt.dev_addr, core_lgrp.serdes.dt.dev_id);

	rtn = sl_core_hw_serdes_fw_setup(&core_lgrp);
	if (rtn)
		return;

	rtn = lt_fw_write(&core_lgrp);
	if (rtn)
		return;

	rtn = sl_core_hw_serdes_fw_finish(&core_lgrp);
	if (rtn)
		return;
}

#include "hw/sl_core_hw_serdes_core.h"
void lt_core_init()
{
	int                 rtn;
	struct sl_core_lgrp core_lgrp;
	struct sl_core_ldev core_ldev;

	lt_init(&core_ldev, &core_lgrp);

	LOG_DBG(log, "core init\n");

	rtn = sl_core_hw_serdes_core_init(&core_lgrp);
	if (rtn)
		return;

	rtn = sl_core_hw_serdes_core_pll(&core_lgrp,
					 SL_CORE_HW_SERDES_CLOCKING_85,
					 SL_CORE_HW_SERDES_TX_PLL_BW_DEFAULT);
	if (rtn)
		return;
}
