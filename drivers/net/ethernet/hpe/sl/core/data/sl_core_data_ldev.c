// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/spinlock.h>
#include <linux/err.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#include <linux/hpe/sl/sl_ldev.h>

#include "sl_platform.h"
#include "sl_csr.h"
#include "base/sl_core_log.h"
#include "sl_core_ldev.h"
#include "sl_core_lgrp.h"
#include "data/sl_core_data_ldev.h"
#include "data/sl_core_data_lgrp.h"
#include "hw/sl_core_hw_serdes_osprey.h"
#include "hw/sl_core_hw_serdes_condor.h"

#if defined(SL_TEST)
#include "test/sl_test_data.h"
#endif

static struct sl_core_ldev *core_ldevs[SL_ASIC_MAX_LDEVS];
static DEFINE_SPINLOCK(core_ldevs_lock);

#define LOG_NAME SL_CORE_DATA_LDEV_LOG_NAME

int sl_core_data_ldev_new(u8 ldev_num, struct sl_accessors *accessors,
			  struct sl_ops *ops, struct workqueue_struct *workqueue)
{
	int                  rtn;
	struct sl_core_ldev *core_ldev;
	u16                  proto;

	core_ldev = sl_core_ldev_get(ldev_num);
	if (core_ldev) {
		sl_core_log_err(core_ldev, LOG_NAME, "exists (ldev = 0x%p)", core_ldev);
		return -EBADRQC;
	}

	core_ldev = kzalloc(sizeof(struct sl_core_ldev), GFP_KERNEL);
	if (core_ldev == NULL)
		return -ENOMEM;

	core_ldev->magic           = SL_CORE_LDEV_MAGIC;
	core_ldev->num             = ldev_num;
	core_ldev->accessors       = *accessors;
	core_ldev->ops             = *ops;
	spin_lock_init(&(core_ldev->data_lock));

	rtn = core_ldev->ops.mb_info_get(core_ldev->accessors.mb,
					 &core_ldev->platform, &core_ldev->device_id,
					 &core_ldev->revision, &proto);
	if (rtn) {
		sl_core_log_err(core_ldev, LOG_NAME, "mb_info_get failed [%d]", rtn);
		kfree(core_ldev);
		return -EIO;
	}

	core_ldev->workqueue = workqueue;

	if (!SL_PLATFORM_IS_HARDWARE(core_ldev)) {
		u32 port;

		port = 0;
		sl_core_log_dbg(core_ldev, LOG_NAME, "is no pcs (port = %u)", port);
		if (SL_PLATFORM_IS_SS2(core_ldev))
			core_ldev->is_no_pcs = (ops->read64(accessors->pci, SL_CSR_SS2(CFG_PCS)) == -1);
		else if (SL_PLATFORM_IS_SS3(core_ldev))
			core_ldev->is_no_pcs = (ops->read64(accessors->pci, SL_CSR_SS3(CFG_PCS)) == -1);

		sl_core_ldev_serdes_is_ready_set(core_ldev, true);
	}

	if (SL_PLATFORM_IS_SS3(core_ldev)) {
		core_ldev->serdes.addrs = serdes_addrs_condor;
		// FIXME: temp hack for FEC data
		core_ldev->ops.dmac_alloc = NULL;
		core_ldev->ops.dmac_xfer  = NULL;
		core_ldev->ops.dmac_free  = NULL;
	} else {
		core_ldev->serdes.addrs = serdes_addrs_osprey;
	}

	sl_core_log_dbg(core_ldev, LOG_NAME,
			"new (ldev = 0x%p, platform = %u, device_id = 0x%X, revision = %u)",
			core_ldev, core_ldev->platform, core_ldev->device_id, core_ldev->revision);

#if defined(SL_TEST)
	sl_test_data_ldev_reset(ldev_num);
#endif

	spin_lock(&core_ldevs_lock);
	core_ldevs[ldev_num] = core_ldev;
	spin_unlock(&core_ldevs_lock);

	// FIXME: add a sysfs node
	if (SL_PLATFORM_IS_HARDWARE(core_ldev)) {
		if (SL_PLATFORM_IS_R2(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS2 switch");
		else if (SL_PLATFORM_IS_R3(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS3 switch");
		else if (SL_PLATFORM_IS_C2(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS2 nic");
		else if (SL_PLATFORM_IS_C3(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS3 nic");
	} else {
		if (SL_PLATFORM_IS_R2(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS2 switch emulator");
		else if (SL_PLATFORM_IS_R3(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS3 switch emulator");
		else if (SL_PLATFORM_IS_C2(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS2 nic emulator");
		else if (SL_PLATFORM_IS_C3(core_ldev))
			sl_core_log_info(core_ldev, LOG_NAME, "SS3 nic emulator");
	}

	return 0;
}

void sl_core_data_ldev_del(u8 ldev_num)
{
	struct sl_core_ldev *core_ldev;

	core_ldev = sl_core_ldev_get(ldev_num);
	if (!core_ldev) {
		sl_core_log_dbg(NULL, LOG_NAME, "not found (ldev_num = %u)", ldev_num);
		return;
	}

	spin_lock(&core_ldevs_lock);
	core_ldevs[ldev_num] = NULL;
	spin_unlock(&core_ldevs_lock);

	sl_core_log_dbg(core_ldev, LOG_NAME, "del (ldev = 0x%p)", core_ldev);

	kfree(core_ldev);
}

struct sl_core_ldev *sl_core_data_ldev_get(u8 ldev_num)
{
	struct sl_core_ldev *core_ldev;

	spin_lock(&core_ldevs_lock);
	core_ldev = core_ldevs[ldev_num];
	spin_unlock(&core_ldevs_lock);

	sl_core_log_dbg(core_ldev, LOG_NAME, "get (ldev = 0x%p)", core_ldev);

	return core_ldev;
}
