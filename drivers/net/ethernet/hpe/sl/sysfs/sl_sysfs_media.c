// SPDX-License-Identifier: GPL-2.0
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/bitops.h>
#include <linux/version.h>
#if KERNEL_VERSION(6, 6, 0) <= LINUX_VERSION_CODE
#include <linux/int_log.h>
#endif
#include <linux/time64.h>

#include <linux/hpe/sl/sl_media.h>

#include "sl_log.h"
#include "sl_common.h"
#include "sl_sysfs.h"
#include "sl_core_str.h"
#include "sl_core_lgrp.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_ldev.h"
#include "sl_media_lgrp.h"
#include "sl_media_ldev.h"
#include "sl_media_jack.h"
#include "data/sl_media_data_lgrp.h"
#include "data/sl_media_data_jack.h"
#include "base/sl_media_eeprom.h"
#include "hw/sl_media_hw_power.h"
#include "sl_sysfs_media_last_cable.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_SYSFS_LOG_NAME

#ifdef CONFIG_SYSFS
static ssize_t state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    state;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	rtn = sl_media_jack_state_get(media_lgrp->media_jack, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "state show (media_lgrp = 0x%p, state = %u %s)",
		   media_lgrp, state, sl_media_state_str(state));

	return sysfs_emit(buf, "%s\n", sl_media_state_str(state));
}

static ssize_t cable_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    cable_state;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_state_get(media_lgrp->media_ldev->num, media_lgrp->num, &cable_state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "cable state show (cable_state = 0x%X %s)", cable_state,
		   sl_media_jack_cable_state_str(cable_state));

	return sysfs_emit(buf, "%s\n", sl_media_jack_cable_state_str(cable_state));
}

static ssize_t supported_monitors_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	char                  supported_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	u32                   media_type;
	u8                    supported;
	int                   rtn;

	media_lgrp = container_of(kobj->parent, struct sl_media_lgrp, kobj);

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME, "supported monitors show");

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_type_get(media_lgrp, &media_type);
	if (rtn) {
		sl_log_err_trace(media_lgrp, LOG_BLOCK, LOG_NAME, "supported monitors show type get failed [%d]", rtn);
		return rtn;
	}

	if (!(media_type & SL_MEDIA_TYPE_OPTICAL))
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_OPTICAL "\n");

	rtn = sl_media_jack_optical_monitors_supported_get(media_lgrp->media_jack, &supported);
	if (rtn) {
		sl_log_err_trace(media_lgrp, LOG_BLOCK, LOG_NAME, "supported monitors show get failed [%d]", rtn);
		if (rtn == -EOPNOTSUPP)
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");
	}

	rtn = sl_media_hw_power_optical_monitors_supported_str(supported, supported_str, sizeof(supported_str));
	if (rtn) {
		sl_log_err_trace(media_lgrp, LOG_BLOCK, LOG_NAME, "supported monitors show str failed [%d]", rtn);
		return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");
	}

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME, "supported monitors show (supported = 0x%X %s)",
		   supported, supported_str);

	return sysfs_emit(buf, "%s\n", supported_str);
}

enum sl_sysfs_optical_monitor_type {
	SL_SYSFS_TX_POWER_MW   = 1,
	SL_SYSFS_TX_POWER_DBM,
	SL_SYSFS_RX_POWER_MW,
	SL_SYSFS_RX_POWER_DBM,
	SL_SYSFS_TX_BIAS_MA,
};

struct sl_sysfs_optical_monitor_attribute {
	struct kobj_attribute kattr;
	u8                    lane;
	u8                    type;
};

#if KERNEL_VERSION(6, 6, 0) <= LINUX_VERSION_CODE
static int optical_monitor_dbm(int mw, int *dbm)
{
	/* Value cannot be 0 when calculating dBm because it is logarithmic. 0 dBm represents 1 mW. */
	if (mw == 0) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "optical monitor dbm failed (mw = %d)", mw);
		return -EINVAL;
	}

	/* optical_power_mW  = raw × 0.0001
	 *                   = raw / 10000
	 *
	 * optical_power_dBm = 10 × log10(optical_power_mW)
	 *
	 * dBm = 10 * log10(raw / 10000)
	 *     = 10 * (log10(raw) - log10(10000))
	 *     = (10 * log10(raw)) - (10 * 4)
	 *
	 * intlog10() returns log10(value) scaled by 2^24. Scale the result to
	 * hundredths of a dBm before removing the fixed-point scaling.
	 *     = ((1000 * intlog10(raw)) >> 24) - 4000
	 *
	 * Round to the nearest hundredth by adding half of the 2^24 scale
	 * after multiplying by 1000.
	 *     = ((1000 * intlog10(raw) + (1 << 23)) >> 24) - 4000
	 */

	/* Cast to u64 to avoid overflow */
	*dbm = ((1000 * (u64)intlog10(mw) + BIT(23)) >> 24) - 4000;

	return 0;
}
#else
static int optical_monitor_dbm(int mw, int *dbm)
{
	/* 0 is not reasonable for default dbm */

	return -EOPNOTSUPP;
}
#endif

static ssize_t optical_monitor_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_sysfs_optical_monitor_attribute *monitor_attr;
	struct sl_media_lgrp                      *media_lgrp;
	u16                                        media_value;
	u32                                        value;
	u32                                        media_type;
	int                                        dbm;
	int                                        rtn;

	media_lgrp   = container_of(kobj->parent, struct sl_media_lgrp, kobj);
	monitor_attr = container_of(kattr, struct sl_sysfs_optical_monitor_attribute, kattr);

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME, "optical monitor show");

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_type_get(media_lgrp, &media_type);
	if (rtn) {
		sl_log_err_trace(media_lgrp, LOG_BLOCK, LOG_NAME,
				 "optical monitor show type get failed [%d]", rtn);
		return rtn;
	}

	if (!(media_type & SL_MEDIA_TYPE_OPTICAL))
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_OPTICAL "\n");

	switch (monitor_attr->type) {
	case SL_SYSFS_TX_POWER_MW:
	case SL_SYSFS_TX_POWER_DBM:
		rtn = sl_media_jack_tx_power_get(media_lgrp->media_jack, monitor_attr->lane, &media_value);
		if (rtn == -EOPNOTSUPP)
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");
		if (rtn)
			return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");
		break;
	case SL_SYSFS_RX_POWER_MW:
	case SL_SYSFS_RX_POWER_DBM:
		rtn = sl_media_jack_rx_power_get(media_lgrp->media_jack, monitor_attr->lane, &media_value);
		if (rtn == -EOPNOTSUPP)
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");
		if (rtn)
			return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");
		break;
	case SL_SYSFS_TX_BIAS_MA:
		rtn = sl_media_jack_tx_bias_get(media_lgrp->media_jack, monitor_attr->lane, &value);
		if (rtn == -EOPNOTSUPP)
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");
		if (rtn)
			return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");

		return sysfs_emit(buf, "%u.%03u\n", value / 1000, value % 1000);
	}

	value = media_value;

	if (monitor_attr->type == SL_SYSFS_TX_POWER_MW ||
	    monitor_attr->type == SL_SYSFS_RX_POWER_MW)
		return sysfs_emit(buf, "%u.%04u\n", value / 10000, value % 10000);

	if (value == 0)
		return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");

	rtn = optical_monitor_dbm(value, &dbm);
	if (rtn == -EOPNOTSUPP)
		return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED "\n");
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	return sysfs_emit(buf, "%s%d.%02d\n", dbm < 0 ? "-" : "",
			  abs(dbm) / 100, abs(dbm) % 100);
}

static ssize_t temperature_celsius_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    temp;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp   = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_temp_get(media_lgrp->media_ldev->num, media_lgrp->num, &temp);
	if (rtn == -EBADRQC)
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");
	if (rtn == -EIO)
		return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "temperature_celsius show (media_lgrp = 0x%p, temp = %uc)", media_lgrp, temp);

	return sysfs_emit(buf, "%u\n", temp);
}

static ssize_t temperature_warn_limit_celsius_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    temp_warn_limit_c;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp  = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_temp_warn_limit_get(media_lgrp->media_ldev->num,
						      media_lgrp->num, &temp_warn_limit_c);

	if (rtn == -EBADRQC)
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");
	if (rtn == -EIO)
		return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "temperature_warn_limit_celsius show (media_lgrp = 0x%p, temp = %uc)",
		   media_lgrp, temp_warn_limit_c);

	return sysfs_emit(buf, "%u\n", temp_warn_limit_c);
}

static ssize_t temperature_down_limit_celsius_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    temp_down_limit_c;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp  = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_temp_down_limit_get(media_lgrp->media_ldev->num,
						      media_lgrp->num, &temp_down_limit_c);

	if (rtn == -EBADRQC)
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");
	if (rtn == -EIO)
		return sysfs_emit(buf, SL_SYSFS_STR_IO_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "temperature_down_limit_celsius show (media_lgrp = 0x%p, temp = %uc)",
		   media_lgrp, temp_down_limit_c);

	return sysfs_emit(buf, "%u\n", temp_down_limit_c);
}

static ssize_t temperature_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    temperature_state;
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp   = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	if (!sl_media_lgrp_media_type_is_active(media_lgrp->media_ldev->num, media_lgrp->num))
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");

	rtn  = sl_media_jack_cable_temp_state_get(media_lgrp->media_jack, &temperature_state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "temperature state show (media_lgrp = 0x%p, temperature_state = %u %s)",
		   media_lgrp, temperature_state, sl_media_temp_state_str(temperature_state));

	return sysfs_emit(buf, "%s\n", sl_media_temp_state_str(temperature_state));
}

static ssize_t vendor_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   vendor;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_vendor_get(media_lgrp, &vendor);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "vendor show (media_lgrp = 0x%p, vendor = %u %s)",
		   media_lgrp, vendor, sl_media_vendor_str(vendor));

	return sysfs_emit(buf, "%s\n", sl_media_vendor_str(vendor));
}

static ssize_t vendor_part_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	char                  vendor_pn_str[SL_MEDIA_VENDOR_PN_SIZE];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp  = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_vendor_pn_str_get(media_lgrp, vendor_pn_str);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "vendor part num show (media_lgrp = 0x%p, vendor_pn_str = %s)",
		   media_lgrp, vendor_pn_str);

	if (strlen(vendor_pn_str) == 0)
		return sysfs_emit(buf, SL_SYSFS_STR_EMPTY "\n");

	return sysfs_emit(buf, "%s\n", vendor_pn_str);
}

static ssize_t type_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   type;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_type_get(media_lgrp, &type);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "type show (media_lgrp = 0x%p, type = %u %s)",
		   media_lgrp, type, sl_media_type_str(type));

	return sysfs_emit(buf, "%s\n", sl_media_type_str(type));
}

static ssize_t shape_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   shape;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_shape_get(media_lgrp, &shape);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"shape show (media_lgrp = 0x%p, shape = %u %s)", media_lgrp, shape, sl_media_shape_str(shape));

	return sysfs_emit(buf, "%s\n", sl_media_shape_str(shape));
}

static ssize_t cable_end_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    cable_end;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_end_get(media_lgrp->media_jack, &cable_end);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"cable_end show (media_lgrp = 0x%p, cable_end = %u %s)",
		media_lgrp, cable_end, sl_media_cable_end_str(cable_end));

	return sysfs_emit(buf, "%s\n", sl_media_cable_end_str(cable_end));
}

static ssize_t length_cm_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   length_cm;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_length_get(media_lgrp, &length_cm);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "length_cm show (media_lgrp = 0x%p, length_cm = %u)",
		media_lgrp, length_cm);

	return sysfs_emit(buf, "%u\n", length_cm);
}

static ssize_t max_speed_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   max_speed;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_max_speed_get(media_lgrp, &max_speed);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "max speed show (media_lgrp = 0x%p, max_speed = %u %s)",
		   media_lgrp, max_speed, sl_media_speed_str(max_speed));

	return sysfs_emit(buf, "%s\n", sl_media_speed_str(max_speed));
}

static ssize_t serial_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	char                  serial_num_str[SL_MEDIA_SERIAL_NUM_SIZE];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_serial_num_str_get(media_lgrp, serial_num_str);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "serial num show (media_lgrp = 0x%p, serial_num = %s)",
		   media_lgrp, serial_num_str);

	if (strlen(serial_num_str) == 0)
		return sysfs_emit(buf, SL_SYSFS_STR_EMPTY "\n");

	return sysfs_emit(buf, "%s\n", serial_num_str);
}

static ssize_t hpe_part_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	char                  hpe_pn_str[SL_MEDIA_HPE_PN_SIZE];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_hpe_pn_str_get(media_lgrp, hpe_pn_str);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "hpe part num show (media_lgrp = 0x%p, hpe_pn = %s)",
		media_lgrp, hpe_pn_str);

	if (strlen(hpe_pn_str) == 0)
		return sysfs_emit(buf, SL_SYSFS_STR_EMPTY "\n");

	return sysfs_emit(buf, "%s\n", hpe_pn_str);
}

static ssize_t jack_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"jack_num show (media_lgrp = 0x%p, jack_num = %u)",
		media_lgrp, media_lgrp->media_jack->physical_num);

	return sysfs_emit(buf, "%u\n", media_lgrp->media_jack->physical_num);
}

static ssize_t jack_type_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   density;
	u32                   jack_type;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_jack_type_get(media_lgrp, &jack_type);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_lgrp_jack_type_qsfp_density_get(media_lgrp, &density);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "jack type show (media_lgrp = 0x%p, jack_type = %u %s)",
		media_lgrp, jack_type, sl_media_jack_type_str(jack_type, density));

	return sysfs_emit(buf, "%s\n", sl_media_jack_type_str(jack_type, density));
}

static ssize_t furcation_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   furcation;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_furcation_get(media_lgrp, &furcation);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "furcation show (media_lgrp = 0x%p, furcation = %u %s)",
		media_lgrp, furcation, sl_media_furcation_str(furcation));

	return sysfs_emit(buf, "%s\n", sl_media_furcation_str(furcation));
}

static ssize_t is_supported_cable_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	bool                  unsupported;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	unsupported = sl_media_lgrp_is_cable_unsupported(media_lgrp);

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "is_supported_cable show (media_lgrp = 0x%p, is_supported_cable = %s)",
		   media_lgrp, unsupported ? "no" : "yes");

	return sysfs_emit(buf, "%s\n", unsupported ? SL_SYSFS_STR_NO : SL_SYSFS_STR_YES);
}

static ssize_t date_code_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	char                  date_code_str[SL_MEDIA_DATE_CODE_SIZE];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_date_code_str_get(media_lgrp, date_code_str);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "date code show (media_lgrp = 0x%p, date_code = %s)",
		media_lgrp, date_code_str);

	if (strlen(date_code_str) == 0)
		return sysfs_emit(buf, SL_SYSFS_STR_EMPTY "\n");

	return sysfs_emit(buf, "%s\n", date_code_str);
}

static ssize_t firmware_version_hex_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    fw_ver[SL_MEDIA_FIRMWARE_VERSION_SIZE];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	if (!sl_media_lgrp_media_type_is_active(media_lgrp->media_ldev->num, media_lgrp->num))
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");

	rtn = sl_media_lgrp_fw_ver_str_get(media_lgrp, fw_ver);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"firmware version hex show (media_lgrp = 0x%p, firmware_version_hex = %02X.%02X)",
		media_lgrp, fw_ver[0], fw_ver[1]);

	return sysfs_emit(buf, "%02X.%02X\n", fw_ver[0], fw_ver[1]);
}

static ssize_t target_firmware_version_hex_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    target_fw_ver_str[25];
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_eeprom_target_fw_ver_str_get(media_lgrp->media_jack, target_fw_ver_str, sizeof(target_fw_ver_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"target firmware version hex show (media_lgrp = 0x%p, target_firmware_version_hex = %s)",
		media_lgrp, target_fw_ver_str);

	return sysfs_emit(buf, "%s\n", target_fw_ver_str);
}

static ssize_t cable_speed_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    cable_speed_state;
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_cable_shift_state_get(media_lgrp->media_jack, &cable_speed_state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "cable_speed state show (media_lgrp = 0x%p, cable_speed_state = %u %s)",
		   media_lgrp, cable_speed_state, sl_media_cable_speed_state_str(cable_speed_state));

	return sysfs_emit(buf, "%s\n", sl_media_cable_speed_state_str(cable_speed_state));
}

static ssize_t active_cable_200g_host_interface_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    host_interface;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_200g_host_interface_get(media_lgrp->media_jack, &host_interface);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "active cable 200g host interface show (media_lgrp = 0x%p, host_interface = 0x%X)",
		   media_lgrp, host_interface);

	return sysfs_emit(buf, "0x%02x\n", host_interface);
}

static ssize_t active_cable_200g_lane_count_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    lane_count;
	int 		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_200g_lane_count_get(media_lgrp->media_jack, &lane_count);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "active cable 200g lane coiunt show (media_lgrp = 0x%p, lane_count = 0x%X)",
		   media_lgrp, lane_count);

	return sysfs_emit(buf, "0x%02x\n", lane_count);
}

static ssize_t active_cable_200g_appsel_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    appsel_num;
	int rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_200g_appsel_num_get(media_lgrp->media_jack, &appsel_num);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"active cable 200g appsel no show (media_lgrp = 0x%p, appsel_num = 0x%X)", media_lgrp, appsel_num);

	return sysfs_emit(buf, "0x%02x\n", appsel_num);
}

static ssize_t active_cable_400g_host_interface_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    host_interface;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_400g_host_interface_get(media_lgrp->media_jack, &host_interface);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "active cable 400g host interface show (media_lgrp = 0x%p, host_interface = 0x%X)",
		   media_lgrp, host_interface);

	return sysfs_emit(buf, "0x%02x\n", host_interface);
}

static ssize_t active_cable_400g_lane_count_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    lane_count;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_400g_lane_count_get(media_lgrp->media_jack, &lane_count);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "active cable 400g lane count show (media_lgrp = 0x%p, lane_count = 0x%X)",
		   media_lgrp, lane_count);

	return sysfs_emit(buf, "0x%02x\n", lane_count);
}

static ssize_t active_cable_400g_appsel_num_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u8                    appsel_num;
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_jack_active_cable_400g_appsel_num_get(media_lgrp->media_jack, &appsel_num);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"active cable 400g appsel no show (media_lgrp = 0x%p, appsel_num = 0x%X)", media_lgrp, appsel_num);

	return sysfs_emit(buf, "0x%02x\n", appsel_num);
}

static ssize_t last_io_fault_cause_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   io_fault_cause;
	u32                   fault_cause;
	time64_t              io_fault_time;
	time64_t              fault_time;
	char		      io_cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	rtn = sl_media_jack_fault_cause_get(media_lgrp->media_jack, &io_fault_cause, &io_fault_time,
					    &fault_cause, &fault_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_fault_cause_str_create(media_lgrp->media_jack, io_fault_cause,
					      io_cause_str, sizeof(io_cause_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "last_io_fault cause show (cause = 0x%x %s, time = %lld %ptTd %ptTt)",
		   io_fault_cause, io_cause_str,
		   io_fault_time, &io_fault_time, &io_fault_time);

	if (!io_fault_cause)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAULT "\n");

	return sysfs_emit(buf, "%s\n", io_cause_str);
}

static ssize_t last_io_fault_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   io_fault_cause;
	u32                   fault_cause;
	time64_t              io_fault_time;
	time64_t              fault_time;
	char		      io_cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	rtn = sl_media_jack_fault_cause_get(media_lgrp->media_jack, &io_fault_cause, &io_fault_time,
					    &fault_cause, &fault_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_fault_cause_str_create(media_lgrp->media_jack, io_fault_cause,
					      io_cause_str, sizeof(io_cause_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "last io fault time show (cause = 0x%x %s, time = %lld %ptTd %ptTt)",
		   io_fault_cause, io_cause_str,
		   io_fault_time, &io_fault_time, &io_fault_time);

	if (!io_fault_cause)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAULT "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &io_fault_time, &io_fault_time);
}

static ssize_t last_fault_cause_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   io_fault_cause;
	u32                   fault_cause;
	time64_t              io_fault_time;
	time64_t              fault_time;
	char		      fault_cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	rtn = sl_media_jack_fault_cause_get(media_lgrp->media_jack, &io_fault_cause, &io_fault_time,
					    &fault_cause, &fault_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_fault_cause_str_create(media_lgrp->media_jack, fault_cause,
					      fault_cause_str, sizeof(fault_cause_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "last_fault cause show (cause = 0x%x %s, time = %lld %ptTd %ptTt)",
		   fault_cause, fault_cause_str,
		   fault_time, &fault_time, &fault_time);

	if (!fault_cause)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAULT "\n");

	return sysfs_emit(buf, "%s\n", fault_cause_str);
}

static ssize_t last_fault_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;
	u32                   io_fault_cause;
	u32                   fault_cause;
	time64_t              io_fault_time;
	time64_t              fault_time;
	char		      fault_cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		      rtn;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ctrl_lgrp = sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num);

	rtn = sl_media_jack_fault_cause_get(media_lgrp->media_jack, &io_fault_cause, &io_fault_time,
					    &fault_cause, &fault_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_fault_cause_str_create(media_lgrp->media_jack, fault_cause,
					      fault_cause_str, sizeof(fault_cause_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "last fault time show (cause = 0x%x %s, time = %lld %ptTd %ptTt)",
		   fault_cause, fault_cause_str,
		   fault_time, &fault_time, &fault_time);

	if (!fault_cause)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAULT "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &fault_time, &fault_time);
}

static ssize_t is_supported_ss200_cable_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME,
		"is supported ss200 cable show (is_supported_ss200_cable = %s)",
		media_lgrp->media_jack->is_supported_ss200_cable ? "yes" : "no");

	if (media_lgrp->media_jack->is_supported_ss200_cable)
		return sysfs_emit(buf, SL_SYSFS_STR_YES "\n");

	return sysfs_emit(buf, "no\n");
}

static ssize_t jack_part_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp *media_lgrp;
	u8                    ldev_num;
	u8                    lgrp_num;
	u32                   jack_part;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ldev_num = media_lgrp->media_ldev->num;
	lgrp_num = media_lgrp->num;

	jack_part = sl_core_lgrp_jack_part_get(ldev_num, lgrp_num);

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME,
		   "jack part show (jack_part = %u %s)", jack_part, sl_core_lgrp_dt_jack_part_str(jack_part));

	return sysfs_emit(buf, "%s\n", sl_core_lgrp_dt_jack_part_str(jack_part));
}

static ssize_t signal_cache_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_media_lgrp *media_lgrp;
	u8                   ldev_num;
	u8                   lgrp_num;
	time64_t             signal_cache_time_s;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);
	ldev_num = media_lgrp->media_ldev->num;
	lgrp_num = media_lgrp->num;

	rtn = sl_media_jack_signal_cache_time_s_get(ldev_num, lgrp_num, &signal_cache_time_s);
	if (rtn) {
		sl_log_err_trace(media_lgrp, LOG_BLOCK, LOG_NAME, "signal cache time show failed [%d]", rtn);
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CACHE "\n");
	}

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME,
		   "signal cache time show (signal_cache_time_s = %llu)", signal_cache_time_s);

	return sysfs_emit(buf, "%ptTd %ptTt\n", &signal_cache_time_s, &signal_cache_time_s);
}

static ssize_t error_info_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	u32                   error_map;
	struct sl_media_lgrp *media_lgrp;
	char                  error_str[SL_STR_MAP_STR_SIZE_DEFAULT];

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);

	rtn = sl_media_jack_attr_error_map_get(media_lgrp->media_jack, &error_map);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_jack_attr_error_map_str(error_map, error_str, sizeof(error_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME,
		   "error info show (error_map = 0x%x %s)", error_map, error_str);

	return sysfs_emit(buf, "%s\n", error_str);
}

static ssize_t loopback_caps_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                   rtn;
	struct sl_media_lgrp *media_lgrp;
	char                  caps_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	u8                    loopback_caps;

	media_lgrp = container_of(kobj, struct sl_media_lgrp, kobj);

	rtn = sl_media_data_lgrp_loopback_caps_get(media_lgrp, &loopback_caps);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_media_lgrp_loopback_caps_str(loopback_caps, caps_str, sizeof(caps_str));
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(media_lgrp, LOG_BLOCK, LOG_NAME,
		   "loopback host supported show (loopback_caps = 0x%x %s)", loopback_caps, caps_str);

	return sysfs_emit(buf, "%s\n", caps_str);
}

static struct kobj_attribute media_state                            = __ATTR_RO(state);
static struct kobj_attribute media_cable_state                      = __ATTR_RO(cable_state);
static struct kobj_attribute media_temperature_celsius              = __ATTR_RO(temperature_celsius);
static struct kobj_attribute media_temperature_warn_limit_celsius   = __ATTR_RO(temperature_warn_limit_celsius);
static struct kobj_attribute media_temperature_down_limit_celsius   = __ATTR_RO(temperature_down_limit_celsius);
static struct kobj_attribute media_temperature_state                = __ATTR_RO(temperature_state);
static struct kobj_attribute media_vendor                           = __ATTR_RO(vendor);
static struct kobj_attribute media_vendor_part_num                  = __ATTR_RO(vendor_part_num);
static struct kobj_attribute media_type                             = __ATTR_RO(type);
static struct kobj_attribute media_shape                            = __ATTR_RO(shape);
static struct kobj_attribute media_cable_end                        = __ATTR_RO(cable_end);
static struct kobj_attribute media_length_cm                        = __ATTR_RO(length_cm);
static struct kobj_attribute media_max_speed                        = __ATTR_RO(max_speed);
static struct kobj_attribute media_serial_num                       = __ATTR_RO(serial_num);
static struct kobj_attribute media_hpe_part_num                     = __ATTR_RO(hpe_part_num);
static struct kobj_attribute media_jack_num                         = __ATTR_RO(jack_num);
static struct kobj_attribute media_jack_type                        = __ATTR_RO(jack_type);
static struct kobj_attribute media_furcation                        = __ATTR_RO(furcation);
static struct kobj_attribute media_is_supported_cable               = __ATTR_RO(is_supported_cable);
static struct kobj_attribute media_date_code                        = __ATTR_RO(date_code);
static struct kobj_attribute media_firmware_version_hex             = __ATTR_RO(firmware_version_hex);
static struct kobj_attribute media_target_firmware_version_hex      = __ATTR_RO(target_firmware_version_hex);
static struct kobj_attribute media_cable_speed_state                = __ATTR_RO(cable_speed_state);
static struct kobj_attribute media_active_cable_200g_host_interface = __ATTR_RO(active_cable_200g_host_interface);
static struct kobj_attribute media_active_cable_200g_lane_count     = __ATTR_RO(active_cable_200g_lane_count);
static struct kobj_attribute media_active_cable_200g_appsel_num     = __ATTR_RO(active_cable_200g_appsel_num);
static struct kobj_attribute media_active_cable_400g_host_interface = __ATTR_RO(active_cable_400g_host_interface);
static struct kobj_attribute media_active_cable_400g_lane_count     = __ATTR_RO(active_cable_400g_lane_count);
static struct kobj_attribute media_active_cable_400g_appsel_num     = __ATTR_RO(active_cable_400g_appsel_num);
static struct kobj_attribute media_last_io_fault_cause              = __ATTR_RO(last_io_fault_cause);
static struct kobj_attribute media_last_fault_cause 		    = __ATTR_RO(last_fault_cause);
static struct kobj_attribute media_last_io_fault_time               = __ATTR_RO(last_io_fault_time);
static struct kobj_attribute media_last_fault_time		    = __ATTR_RO(last_fault_time);
static struct kobj_attribute media_is_supported_ss200_cable         = __ATTR_RO(is_supported_ss200_cable);
static struct kobj_attribute media_jack_part                        = __ATTR_RO(jack_part);
static struct kobj_attribute media_signal_cache_time                = __ATTR_RO(signal_cache_time);
static struct kobj_attribute media_error_info                       = __ATTR_RO(error_info);
static struct kobj_attribute media_loopback_caps                    = __ATTR_RO(loopback_caps);
static struct kobj_attribute media_supported_monitors               = __ATTR_RO(supported_monitors);

#define OPTICAL_MONITOR_ATTRIBUTE(_id, _name, _lane, _type)               \
	static struct sl_sysfs_optical_monitor_attribute _id = {          \
		.kattr = __ATTR(_name, 0444, optical_monitor_show, NULL), \
		.lane = _lane,                                            \
		.type = _type,                                            \
	}

OPTICAL_MONITOR_ATTRIBUTE(media_lane1_tx_power_mw,  tx_power_mw,  0, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane1_tx_power_dbm, tx_power_dbm, 0, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane1_rx_power_mw,  rx_power_mw,  0, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane1_rx_power_dbm, rx_power_dbm, 0, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane1_tx_bias_ma,   tx_bias_ma,   0, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane2_tx_power_mw,  tx_power_mw,  1, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane2_tx_power_dbm, tx_power_dbm, 1, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane2_rx_power_mw,  rx_power_mw,  1, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane2_rx_power_dbm, rx_power_dbm, 1, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane2_tx_bias_ma,   tx_bias_ma,   1, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane3_tx_power_mw,  tx_power_mw,  2, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane3_tx_power_dbm, tx_power_dbm, 2, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane3_rx_power_mw,  rx_power_mw,  2, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane3_rx_power_dbm, rx_power_dbm, 2, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane3_tx_bias_ma,   tx_bias_ma,   2, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane4_tx_power_mw,  tx_power_mw,  3, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane4_tx_power_dbm, tx_power_dbm, 3, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane4_rx_power_mw,  rx_power_mw,  3, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane4_rx_power_dbm, rx_power_dbm, 3, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane4_tx_bias_ma,   tx_bias_ma,   3, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane5_tx_power_mw,  tx_power_mw,  4, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane5_tx_power_dbm, tx_power_dbm, 4, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane5_rx_power_mw,  rx_power_mw,  4, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane5_rx_power_dbm, rx_power_dbm, 4, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane5_tx_bias_ma,   tx_bias_ma,   4, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane6_tx_power_mw,  tx_power_mw,  5, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane6_tx_power_dbm, tx_power_dbm, 5, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane6_rx_power_mw,  rx_power_mw,  5, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane6_rx_power_dbm, rx_power_dbm, 5, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane6_tx_bias_ma,   tx_bias_ma,   5, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane7_tx_power_mw,  tx_power_mw,  6, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane7_tx_power_dbm, tx_power_dbm, 6, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane7_rx_power_mw,  rx_power_mw,  6, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane7_rx_power_dbm, rx_power_dbm, 6, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane7_tx_bias_ma,   tx_bias_ma,   6, SL_SYSFS_TX_BIAS_MA);
OPTICAL_MONITOR_ATTRIBUTE(media_lane8_tx_power_mw,  tx_power_mw,  7, SL_SYSFS_TX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane8_tx_power_dbm, tx_power_dbm, 7, SL_SYSFS_TX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane8_rx_power_mw,  rx_power_mw,  7, SL_SYSFS_RX_POWER_MW);
OPTICAL_MONITOR_ATTRIBUTE(media_lane8_rx_power_dbm, rx_power_dbm, 7, SL_SYSFS_RX_POWER_DBM);
OPTICAL_MONITOR_ATTRIBUTE(media_lane8_tx_bias_ma,   tx_bias_ma,   7, SL_SYSFS_TX_BIAS_MA);

#define OPTICAL_MONITOR_LANE_ATTRIBUTES(_lane)                   \
	static struct attribute *media_lane##_lane##_attrs[] = { \
		&media_lane##_lane##_tx_power_mw.kattr.attr,     \
		&media_lane##_lane##_tx_power_dbm.kattr.attr,    \
		&media_lane##_lane##_rx_power_mw.kattr.attr,     \
		&media_lane##_lane##_rx_power_dbm.kattr.attr,    \
		&media_lane##_lane##_tx_bias_ma.kattr.attr,      \
		NULL,                                            \
	}

OPTICAL_MONITOR_LANE_ATTRIBUTES(1);
OPTICAL_MONITOR_LANE_ATTRIBUTES(2);
OPTICAL_MONITOR_LANE_ATTRIBUTES(3);
OPTICAL_MONITOR_LANE_ATTRIBUTES(4);
OPTICAL_MONITOR_LANE_ATTRIBUTES(5);
OPTICAL_MONITOR_LANE_ATTRIBUTES(6);
OPTICAL_MONITOR_LANE_ATTRIBUTES(7);
OPTICAL_MONITOR_LANE_ATTRIBUTES(8);

#define OPTICAL_MONITOR_LANE_GROUP(_lane)                           \
	static struct attribute_group media_lane##_lane##_group = { \
		.name = "lane" #_lane,                              \
		.attrs = media_lane##_lane##_attrs,                 \
	}

OPTICAL_MONITOR_LANE_GROUP(1);
OPTICAL_MONITOR_LANE_GROUP(2);
OPTICAL_MONITOR_LANE_GROUP(3);
OPTICAL_MONITOR_LANE_GROUP(4);
OPTICAL_MONITOR_LANE_GROUP(5);
OPTICAL_MONITOR_LANE_GROUP(6);
OPTICAL_MONITOR_LANE_GROUP(7);
OPTICAL_MONITOR_LANE_GROUP(8);

static struct attribute *media_attrs[] = {
	&media_state.attr,
	&media_cable_state.attr,
	&media_temperature_celsius.attr,
	&media_temperature_warn_limit_celsius.attr,
	&media_temperature_down_limit_celsius.attr,
	&media_temperature_state.attr,
	&media_vendor.attr,
	&media_vendor_part_num.attr,
	&media_type.attr,
	&media_shape.attr,
	&media_cable_end.attr,
	&media_length_cm.attr,
	&media_max_speed.attr,
	&media_serial_num.attr,
	&media_hpe_part_num.attr,
	&media_jack_num.attr,
	&media_jack_type.attr,
	&media_furcation.attr,
	&media_is_supported_cable.attr,
	&media_date_code.attr,
	&media_firmware_version_hex.attr,
	&media_target_firmware_version_hex.attr,
	&media_cable_speed_state.attr,
	&media_active_cable_200g_host_interface.attr,
	&media_active_cable_200g_lane_count.attr,
	&media_active_cable_200g_appsel_num.attr,
	&media_active_cable_400g_host_interface.attr,
	&media_active_cable_400g_lane_count.attr,
	&media_active_cable_400g_appsel_num.attr,
	&media_last_io_fault_cause.attr,
	&media_last_fault_cause.attr,
	&media_last_io_fault_time.attr,
	&media_last_fault_time.attr,
	&media_is_supported_ss200_cable.attr,
	&media_jack_part.attr,
	&media_signal_cache_time.attr,
	&media_error_info.attr,
	&media_loopback_caps.attr,
	NULL
};

static struct attribute_group media_group = {
	.attrs = media_attrs,
};

static const struct attribute_group *media_groups[] = {
	&media_group,
	NULL,
};

static struct kobj_type media_info = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = media_groups,
};

static struct attribute *media_power_attrs[] = {
	&media_supported_monitors.attr,
	NULL,
};

static struct attribute_group media_power_group = {
	.attrs = media_power_attrs,
};

static const struct attribute_group *media_power_groups[] = {
	&media_power_group,
	&media_lane1_group,
	&media_lane2_group,
	&media_lane3_group,
	&media_lane4_group,
	&media_lane5_group,
	&media_lane6_group,
	&media_lane7_group,
	&media_lane8_group,
	NULL,
};

static struct kobj_type media_power_info = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = media_power_groups,
};

static ssize_t host_interface_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp_speed_kobject *speed_kobj;
	struct sl_ctrl_lgrp                *ctrl_lgrp;
	u32                                 speed;
	u32                                 type;
	int				    rtn;

	speed_kobj = container_of(kobj, struct sl_media_lgrp_speed_kobject, kobj);

	ctrl_lgrp = sl_ctrl_lgrp_get(speed_kobj->media_lgrp->media_ldev->num, speed_kobj->media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(speed_kobj->media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(speed_kobj->media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_type_get(speed_kobj->media_lgrp, &type);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	speed = speed_kobj->speed;

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		"host interface show (media_lgrp = 0x%p, host_interface = %s)",
		speed_kobj->media_lgrp, sl_media_host_interface_str(speed, type));

	return sysfs_emit(buf, "%s\n", sl_media_host_interface_str(speed, type));
}

static ssize_t projected_ber_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_media_lgrp_speed_kobject *speed_kobj;
	struct sl_ctrl_lgrp                *ctrl_lgrp;
	u8                                  media_interface;
	u32                                 type;
	int				    rtn;

	speed_kobj = container_of(kobj, struct sl_media_lgrp_speed_kobject, kobj);

	ctrl_lgrp = sl_ctrl_lgrp_get(speed_kobj->media_lgrp->media_ldev->num, speed_kobj->media_lgrp->num);

	if (!sl_media_jack_is_cable_inserted(speed_kobj->media_lgrp->media_jack)) {
		if (sl_media_jack_is_cable_format_unsupported(speed_kobj->media_lgrp->media_jack))
			return sysfs_emit(buf, SL_SYSFS_STR_UNSUPPORTED_FORMAT "\n");
		return sysfs_emit(buf, SL_SYSFS_STR_NO_CABLE "\n");
	}

	rtn = sl_media_lgrp_type_get(speed_kobj->media_lgrp, &type);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	if (!SL_MEDIA_LGRP_MEDIA_TYPE_IS_ACTIVE(type)) {
		sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
			   "projected_ber show (media_lgrp = 0x%p, projected_ber = 0)", speed_kobj->media_lgrp);
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_ACTIVE "\n");
	}

	rtn = sl_media_eeprom_media_interface_get(speed_kobj->media_lgrp->media_jack, &media_interface);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME,
		   "projected_ber show (media_lgrp = 0x%p, projected_ber = %s)",
		   speed_kobj->media_lgrp, sl_media_ber_str(media_interface));

	return sysfs_emit(buf, "%s\n", sl_media_ber_str(media_interface));
}

static struct kobj_attribute media_speed_host_interface = __ATTR_RO(host_interface);
static struct kobj_attribute media_speed_projected_ber  = __ATTR_RO(projected_ber);

static struct attribute *media_speed_attrs[] = {
	&media_speed_host_interface.attr,
	&media_speed_projected_ber.attr,
	NULL
};
ATTRIBUTE_GROUPS(media_speed);

static struct kobj_type media_speed_info = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = media_speed_groups,
};

static void parent_speed_release(struct kobject *kobj)
{
}

static struct kobj_type parent_speed_info = {
	.release = parent_speed_release,
};
#endif /* CONFIG_SYSFS */

int sl_sysfs_media_create(struct sl_ctrl_lgrp *ctrl_lgrp)
{
#ifdef CONFIG_SYSFS
	int                   rtn;
	u8                    state;
	struct sl_media_lgrp *media_lgrp;

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media create");

	if (!ctrl_lgrp->parent_kobj) {
		sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media create missing parent");
		return 0;
	}

	media_lgrp = sl_media_lgrp_get(ctrl_lgrp->ctrl_ldev->num, ctrl_lgrp->num);
	if (!media_lgrp) {
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media_lgrp_get failed");
		return -EFAULT;
	}

	rtn = kobject_init_and_add(&media_lgrp->kobj, &media_info, ctrl_lgrp->parent_kobj, "media");
	if (rtn) {
		kobject_put(&media_lgrp->kobj);
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "kobject_init_and_add failed [%d]", rtn);
		return rtn;
	}

	rtn = kobject_init_and_add(&media_lgrp->power_kobj, &media_power_info, &media_lgrp->kobj, "power");
	if (rtn) {
		kobject_put(&media_lgrp->power_kobj);
		kobject_put(&media_lgrp->kobj);
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media power kobject_init_and_add failed [%d]", rtn);
		return rtn;
	}

	rtn = kobject_init_and_add(&media_lgrp->parent_speed_kobj, &parent_speed_info, &media_lgrp->kobj, "speeds");
	if (rtn) {
		kobject_put(&media_lgrp->parent_speed_kobj);
		kobject_put(&media_lgrp->power_kobj);
		kobject_put(&media_lgrp->kobj);
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "kobject_init_and_add failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_sysfs_media_last_cable_create(ctrl_lgrp, media_lgrp);
	if (rtn) {
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media last cable create failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_sysfs_media_counters_create(ctrl_lgrp);
	if (rtn) {
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media counters create failed [%d]", rtn);
		return rtn;
	}

	rtn = sl_media_jack_state_get(media_lgrp->media_jack, &state);
	if (rtn)
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media_jack_state_get failed [%d]", rtn);

	if (state == SL_MEDIA_JACK_CABLE_INSERTED) {
		rtn = sl_sysfs_media_speeds_create(ctrl_lgrp->ctrl_ldev->num, ctrl_lgrp->num);
		if (rtn) {
			sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media speeds create failed [%d]", rtn);
			return rtn;
		}
	}

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "create (media_kobj = 0x%p)", &media_lgrp->kobj);

	return 0;
#else /* CONFIG_SYSFS */
	return 0;
#endif /* CONFIG_SYSFS */
}

int sl_sysfs_media_speeds_create(u8 ldev_num, u8 lgrp_num)
{
#ifdef CONFIG_SYSFS
	int                   rtn;
	int                   i;
	struct sl_media_lgrp *media_lgrp;
	struct sl_ctrl_lgrp  *ctrl_lgrp;

	media_lgrp = sl_media_lgrp_get(ldev_num, lgrp_num);
	ctrl_lgrp = sl_ctrl_lgrp_get(ldev_num, lgrp_num);

	if (media_lgrp->speeds_kobj_init)
		return 0;

	media_lgrp->supported_speeds_num = 0;
	if (media_lgrp->cable_info->real_cable_status == CABLE_MEDIA_ATTR_ADDED) {
		for_each_set_bit(i, &media_lgrp->cable_info->media_attr.speeds_map,
				 sizeof(media_lgrp->cable_info->media_attr.speeds_map) * BITS_PER_BYTE) {
			media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].media_lgrp = media_lgrp;
			media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].speed = BIT(i);
			rtn = kobject_init_and_add(&media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].kobj,
					&media_speed_info, &media_lgrp->parent_speed_kobj, sl_media_speed_str(BIT(i)));
			if (rtn) {
				for (i = 0; i <= media_lgrp->supported_speeds_num; ++i)
					kobject_put(&media_lgrp->speeds_kobj[i].kobj);
				kobject_put(&media_lgrp->parent_speed_kobj);
				kobject_put(&media_lgrp->kobj);
				sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "kobject_init_and_add failed [%d]", rtn);
				return rtn;
			}
			media_lgrp->supported_speeds_num++;
		}
	} else if (media_lgrp->cable_info->fake_cable_status == CABLE_MEDIA_ATTR_ADDED) {
		for_each_set_bit(i, &media_lgrp->cable_info->stashed_media_attr.speeds_map,
				 sizeof(media_lgrp->cable_info->stashed_media_attr.speeds_map) * BITS_PER_BYTE) {
			media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].media_lgrp = media_lgrp;
			media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].speed = BIT(i);
			rtn = kobject_init_and_add(&media_lgrp->speeds_kobj[media_lgrp->supported_speeds_num].kobj,
					&media_speed_info, &media_lgrp->parent_speed_kobj, sl_media_speed_str(BIT(i)));
			if (rtn) {
				for (i = 0; i <= media_lgrp->supported_speeds_num; ++i)
					kobject_put(&media_lgrp->speeds_kobj[i].kobj);
				kobject_put(&media_lgrp->parent_speed_kobj);
				kobject_put(&media_lgrp->kobj);
				sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "kobject_init_and_add failed [%d]", rtn);
				return rtn;
			}
			media_lgrp->supported_speeds_num++;
		}
	}

	media_lgrp->speeds_kobj_init = true;

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media speed nodes created");

	return 0;
#else /* CONFIG_SYSFS */
	return 0;
#endif /* CONFIG_SYSFS */
}

void sl_sysfs_media_delete(struct sl_ctrl_lgrp *ctrl_lgrp)
{
#ifdef CONFIG_SYSFS
	struct sl_media_lgrp *media_lgrp;
	u8                    i;

	sl_log_dbg(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media delete");

	if (!ctrl_lgrp->parent_kobj)
		return;

	sl_sysfs_media_counters_delete(ctrl_lgrp);

	media_lgrp = sl_media_lgrp_get(ctrl_lgrp->ctrl_ldev->num, ctrl_lgrp->num);
	if (!media_lgrp) {
		sl_log_err(ctrl_lgrp, LOG_BLOCK, LOG_NAME, "media_lgrp_get failed");
		return;
	}

	for (i = 0; i < SL_MEDIA_JACK_LAST_CABLE_INSERT_NUM_ENTRIES; ++i)
		kobject_put(&media_lgrp->last_cable_insert_cables_kobj[i].kobj);

	kobject_put(&media_lgrp->last_cable_insert_kobj);

	if (media_lgrp->speeds_kobj_init) {
		for (i = 0; i < media_lgrp->supported_speeds_num; ++i)
			kobject_put(&media_lgrp->speeds_kobj[i].kobj);
	}

	media_lgrp->speeds_kobj_init = false;
	kobject_put(&media_lgrp->parent_speed_kobj);
	kobject_put(&media_lgrp->power_kobj);
	kobject_put(&media_lgrp->kobj);
#endif /* CONFIG_SYSFS */
}
