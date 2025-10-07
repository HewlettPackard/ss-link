// SPDX-License-Identifier: GPL-2.0
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/time64.h>

#include "sl_log.h"
#include "sl_common.h"
#include "sl_sysfs.h"
#include "data/sl_ctrl_data_link.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_lgrp.h"
#include "sl_ctrl_ldev.h"
#include "sl_ctrl_link_priv.h"
#include "sl_core_link.h"
#include "sl_core_str.h"
#include "hw/sl_core_hw_an.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_SYSFS_LOG_NAME

#ifdef CONFIG_SYSFS
static ssize_t state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_ctrl_link *ctrl_link;
	u32                  state;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_data_link_state_get(ctrl_link, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"state show (link = 0x%p, state = %u %s)", ctrl_link, state, sl_link_state_str(state));

	return sysfs_emit(buf, "%s\n", sl_link_state_str(state));
}

static ssize_t speed_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	u32                  state;
	u32                  speed;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_state_get_cmd(ctrl_link->ctrl_lgrp->ctrl_ldev->num,
					 ctrl_link->ctrl_lgrp->num, ctrl_link->num, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	rtn = sl_core_link_speed_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num,
				     ctrl_link->ctrl_lgrp->num, ctrl_link->num, &speed);
	if (rtn == -ENOLINK)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "speed show (state = %u %s, speed = 0x%X %s)",
		   state, sl_link_state_str(state), speed, sl_lgrp_config_tech_str(speed));

	if ((state != SL_LINK_STATE_UP) && (state != SL_LINK_STATE_UP_DOWN_REQ))
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");

	return sysfs_emit(buf, "%s\n", sl_lgrp_config_tech_str(speed));
}

static ssize_t ccw_warn_limit_crossed_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	bool                 is_limit_crossed;
	time64_t             limit_crossed_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_ccw_warn_limit_crossed_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						      ctrl_link->num, &is_limit_crossed, &limit_crossed_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"ccw warn limit crossed show (is_limit_crossed = %d %s)", is_limit_crossed,
		is_limit_crossed ? "yes":"no");

	return sysfs_emit(buf, "%s\n", is_limit_crossed ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
}

static ssize_t ccw_warn_limit_last_crossed_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	bool                 is_limit_crossed;
	time64_t             limit_crossed_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_ccw_warn_limit_crossed_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						      ctrl_link->num, &is_limit_crossed, &limit_crossed_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"ccw warn limit last crossed time show (is_limit_crossed = 0x%X, time = %lld %ptTd %ptTt)",
		is_limit_crossed, limit_crossed_time, &limit_crossed_time, &limit_crossed_time);

	if (!is_limit_crossed)
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_CROSSED "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &limit_crossed_time, &limit_crossed_time);
}

static ssize_t ucw_warn_limit_crossed_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	bool                 is_limit_crossed;
	time64_t             limit_crossed_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_ucw_warn_limit_crossed_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						      ctrl_link->num, &is_limit_crossed, &limit_crossed_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"ucw warn limit crossed show (is_limit_crossed = %d %s)", is_limit_crossed,
		is_limit_crossed ? "yes":"no");

	return sysfs_emit(buf, "%s\n", is_limit_crossed ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
}

static ssize_t ucw_warn_limit_last_crossed_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	bool                 is_limit_crossed;
	time64_t             limit_crossed_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_ucw_warn_limit_crossed_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						      ctrl_link->num, &is_limit_crossed, &limit_crossed_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"ucw warn limit last crossed time show (is_limit_crossed = 0x%X, time = %lld %ptTd %ptTt)",
		is_limit_crossed, limit_crossed_time, &limit_crossed_time, &limit_crossed_time);

	if (!is_limit_crossed)
		return sysfs_emit(buf, SL_SYSFS_STR_NOT_CROSSED "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &limit_crossed_time, &limit_crossed_time);
}

static ssize_t up_count_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	u32                  up_count;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_up_count_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
					ctrl_link->num, &up_count);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "up count show (up_count = %u)", up_count);

	return sysfs_emit(buf, "%u\n", up_count);
}

static ssize_t time_to_link_up_ms_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	u32                  state;
	struct sl_ctrl_link *ctrl_link;
	s64                  attempt_time_ms;
	s64                  total_time_ms;
	s64                  up_time_ms;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_data_link_state_get(ctrl_link, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	if ((state != SL_LINK_STATE_UP) && (state != SL_LINK_STATE_UP_DOWN_REQ))
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");

	rtn = sl_ctrl_link_up_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
				       ctrl_link->num, &attempt_time_ms, &total_time_ms, &up_time_ms);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "time to link up show (attempt_time = %lldms, total_time = %lldms)",
		   attempt_time_ms, total_time_ms);

	return sysfs_emit(buf, "%lld\n", attempt_time_ms);
}

static ssize_t total_time_to_link_up_ms_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	u32                  state;
	struct sl_ctrl_link *ctrl_link;
	s64                  attempt_time_ms;
	s64                  total_time_ms;
	s64                  up_time_ms;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_data_link_state_get(ctrl_link, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	if ((state != SL_LINK_STATE_UP) && (state != SL_LINK_STATE_UP_DOWN_REQ))
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");

	rtn = sl_ctrl_link_up_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
				       ctrl_link->num, &attempt_time_ms, &total_time_ms, &up_time_ms);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "total time to link up show (attempt_time = %lldms, total_time = %lldms)",
		   attempt_time_ms, total_time_ms);

	return sysfs_emit(buf, "%lld\n", total_time_ms);
}

static ssize_t up_time_ms_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	u32                  state;
	struct sl_ctrl_link *ctrl_link;
	s64                  attempt_time_ms;
	s64                  total_time_ms;
	s64                  up_time_ms;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_data_link_state_get(ctrl_link, &state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	if ((state != SL_LINK_STATE_UP) && (state != SL_LINK_STATE_UP_DOWN_REQ))
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");

	rtn = sl_ctrl_link_up_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
				       ctrl_link->num, &attempt_time_ms, &total_time_ms, &up_time_ms);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "up time show (up_time = %lldms)", up_time_ms);

	return sysfs_emit(buf, "%lld\n", up_time_ms);
}

static ssize_t lp_caps_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	u32                  lp_caps_state;
	struct sl_ctrl_link *ctrl_link;
	int 		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_an_lp_caps_state_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						ctrl_link->num, &lp_caps_state);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "an lp caps state show (lp_caps_state = %u %s)",
		   lp_caps_state, sl_link_an_lp_caps_state_str(lp_caps_state));

	return sysfs_emit(buf, "%s\n", sl_link_an_lp_caps_state_str(lp_caps_state));
}

static ssize_t last_autoneg_fail_cause_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	u32                  fail_cause;
	time64_t             fail_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_an_fail_cause_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
					     ctrl_link->num, &fail_cause, &fail_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "last autoneg fail casue show (cause = %u %s)",
		   fail_cause, sl_core_link_an_fail_cause_str(fail_cause));

	if (fail_cause == SL_CORE_HW_AN_FAIL_CAUSE_NONE)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAIL "\n");

	return sysfs_emit(buf, "%s\n", sl_core_link_an_fail_cause_str(fail_cause));
}

static ssize_t last_autoneg_fail_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	u32                  fail_cause;
	time64_t             fail_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_an_fail_cause_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
					     ctrl_link->num, &fail_cause, &fail_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "last autoneg fail time show (cause = %u %s, time = %lld %ptTd %ptTt)",
		   fail_cause, sl_core_link_an_fail_cause_str(fail_cause), fail_time, &fail_time, &fail_time);

	if (fail_cause == SL_CORE_HW_AN_FAIL_CAUSE_NONE)
		return sysfs_emit(buf, SL_SYSFS_STR_NO_FAIL "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &fail_time, &fail_time);
}

static ssize_t info_map_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_ctrl_link *ctrl_link;
	u64                  info_map;
	char                 info_map_str[SL_STR_MAP_STR_SIZE_DEFAULT];

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_ctrl_link_info_map_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num,
		ctrl_link->ctrl_lgrp->num, ctrl_link->num, &info_map);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			"info map show sl_ctrl_link_info_map_get failed [%d]", rtn);
		return sysfs_emit(buf, SL_SYSFS_STR_NO_LINK "\n");
	}

	sl_core_info_map_str(info_map, info_map_str, sizeof(info_map_str));

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		"info map show (info_map = 0x%llX %s)", info_map, info_map_str);

	return sysfs_emit(buf, "%s\n", info_map_str);
}

static ssize_t high_ser_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	time64_t             high_ser_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_high_ser_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
					     ctrl_link->num, &high_ser_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "high ser time show (time = %lld %ptTd %ptTt)",
		   high_ser_time, &high_ser_time, &high_ser_time);

	if (!high_ser_time)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &high_ser_time, &high_ser_time);
}

static ssize_t llr_max_starvation_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	time64_t             llr_max_starvation_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_llr_max_starvation_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						       ctrl_link->num, &llr_max_starvation_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "llr max starvation time show (time = %lld %ptTd %ptTt)",
		   llr_max_starvation_time, &llr_max_starvation_time, &llr_max_starvation_time);

	if (!llr_max_starvation_time)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &llr_max_starvation_time, &llr_max_starvation_time);
}

static ssize_t llr_starved_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_ctrl_link *ctrl_link;
	time64_t             llr_starved_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, kobj);

	rtn = sl_core_link_llr_starved_time_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
						ctrl_link->num, &llr_starved_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "llr starve time show (time = %lld %ptTd %ptTt)",
		   llr_starved_time, &llr_starved_time, &llr_starved_time);

	if (!llr_starved_time)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &llr_starved_time, &llr_starved_time);
}

static struct kobj_attribute link_state                            = __ATTR_RO(state);
static struct kobj_attribute link_speed                            = __ATTR_RO(speed);
static struct kobj_attribute link_ccw_warn_limit_crossed           = __ATTR_RO(ccw_warn_limit_crossed);
static struct kobj_attribute link_ccw_warn_limit_last_crossed_time = __ATTR_RO(ccw_warn_limit_last_crossed_time);
static struct kobj_attribute link_ucw_warn_limit_crossed           = __ATTR_RO(ucw_warn_limit_crossed);
static struct kobj_attribute link_ucw_warn_limit_last_crossed_time = __ATTR_RO(ucw_warn_limit_last_crossed_time);
static struct kobj_attribute link_up_count                         = __ATTR_RO(up_count);
static struct kobj_attribute link_up_time_ms                       = __ATTR_RO(up_time_ms);
static struct kobj_attribute link_time_to_link_up_ms               = __ATTR_RO(time_to_link_up_ms);
static struct kobj_attribute link_total_time_to_link_up_ms         = __ATTR_RO(total_time_to_link_up_ms);
static struct kobj_attribute link_lp_caps_state                    = __ATTR_RO(lp_caps_state);
static struct kobj_attribute link_last_autoneg_fail_cause          = __ATTR_RO(last_autoneg_fail_cause);
static struct kobj_attribute link_last_autoneg_fail_time           = __ATTR_RO(last_autoneg_fail_time);
static struct kobj_attribute link_info_map                         = __ATTR_RO(info_map);
static struct kobj_attribute link_high_ser_time                    = __ATTR_RO(high_ser_time);
static struct kobj_attribute link_llr_max_starvation_time          = __ATTR_RO(llr_max_starvation_time);
static struct kobj_attribute link_llr_starved_time                 = __ATTR_RO(llr_starved_time);

static struct attribute *link_attrs[] = {
	&link_state.attr,
	&link_speed.attr,
	&link_ccw_warn_limit_crossed.attr,
	&link_ccw_warn_limit_last_crossed_time.attr,
	&link_ucw_warn_limit_crossed.attr,
	&link_ucw_warn_limit_last_crossed_time.attr,
	&link_up_count.attr,
	&link_up_time_ms.attr,
	&link_time_to_link_up_ms.attr,
	&link_total_time_to_link_up_ms.attr,
	&link_lp_caps_state.attr,
	&link_last_autoneg_fail_cause.attr,
	&link_last_autoneg_fail_time.attr,
	&link_info_map.attr,
	&link_high_ser_time.attr,
	&link_llr_max_starvation_time.attr,
	&link_llr_starved_time.attr,
	NULL
};
ATTRIBUTE_GROUPS(link);

static struct kobj_type link_info = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = link_groups,
};

static ssize_t last_down_cause_map_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf, u8 num)
{
	struct sl_ctrl_link *ctrl_link;
	u64                  down_cause_map;
	time64_t             down_time;
	char                 cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, last_down_kobj);

	rtn = sl_core_link_last_down_cause_map_info_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
							ctrl_link->num, num, &down_cause_map, &down_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_link_down_cause_map_with_info_str(down_cause_map, cause_str, sizeof(cause_str));
	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "last down cause show (num = %u, cause_map = 0x%llX %s)",
		   num, down_cause_map, cause_str);

	return sysfs_emit(buf, "%s\n", cause_str);
}

#define link_last_down_cause_map(_num)                                                                               \
	static inline ssize_t cause_map_##_num##_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf) \
	{                                                                                                            \
		return last_down_cause_map_show(kobj, kattr, buf, (_num));                                           \
	}                                                                                                            \
	static struct kobj_attribute link_last_down_cause_map_##_num = __ATTR_RO(cause_map_##_num)

link_last_down_cause_map(0);
link_last_down_cause_map(1);
link_last_down_cause_map(2);
link_last_down_cause_map(3);
link_last_down_cause_map(4);
link_last_down_cause_map(5);
link_last_down_cause_map(6);
link_last_down_cause_map(7);
link_last_down_cause_map(8);
link_last_down_cause_map(9);

static ssize_t last_down_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf, u8 num)
{
	struct sl_ctrl_link *ctrl_link;
	u64                  down_cause_map;
	time64_t             down_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, last_down_kobj);

	rtn = sl_core_link_last_down_cause_map_info_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
							ctrl_link->num, num, &down_cause_map, &down_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "last down time show (num = %u, cause_map = 0x%llX, time = %lld %ptTd %ptTt)",
		   num, down_cause_map, down_time, &down_time, &down_time);

	if (down_cause_map == SL_LINK_DOWN_CAUSE_NONE)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &down_time, &down_time);
}

#define link_last_down_time(_num)                                                                               \
	static inline ssize_t time_##_num##_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf) \
	{                                                                                                       \
		return last_down_time_show(kobj, kattr, buf, (_num));                                           \
	}                                                                                                       \
	static struct kobj_attribute link_last_down_time_##_num = __ATTR_RO(time_##_num)

link_last_down_time(0);
link_last_down_time(1);
link_last_down_time(2);
link_last_down_time(3);
link_last_down_time(4);
link_last_down_time(5);
link_last_down_time(6);
link_last_down_time(7);
link_last_down_time(8);
link_last_down_time(9);

static struct attribute *last_down_attrs[] = {
	&link_last_down_cause_map_0.attr,
	&link_last_down_time_0.attr,
	&link_last_down_cause_map_1.attr,
	&link_last_down_time_1.attr,
	&link_last_down_cause_map_2.attr,
	&link_last_down_time_2.attr,
	&link_last_down_cause_map_3.attr,
	&link_last_down_time_3.attr,
	&link_last_down_cause_map_4.attr,
	&link_last_down_time_4.attr,
	&link_last_down_cause_map_5.attr,
	&link_last_down_time_5.attr,
	&link_last_down_cause_map_6.attr,
	&link_last_down_time_6.attr,
	&link_last_down_cause_map_7.attr,
	&link_last_down_time_7.attr,
	&link_last_down_cause_map_8.attr,
	&link_last_down_time_8.attr,
	&link_last_down_cause_map_9.attr,
	&link_last_down_time_9.attr,
	NULL,
};
ATTRIBUTE_GROUPS(last_down);

static struct kobj_type last_down = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = last_down_groups,
};

static ssize_t last_up_fail_cause_map_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf, u8 num)
{
	struct sl_ctrl_link *ctrl_link;
	u64                  up_fail_cause_map;
	time64_t             up_fail_time;
	char                 cause_str[SL_STR_MAP_STR_SIZE_DEFAULT];
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, last_up_fail_kobj);
	rtn = sl_core_link_last_up_fail_cause_map_info_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
							   ctrl_link->num, num, &up_fail_cause_map, &up_fail_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_link_down_cause_map_with_info_str(up_fail_cause_map, cause_str, sizeof(cause_str));
	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "last up_fail cause show (num = %u, cause_map = 0x%llX %s)",
		   num, up_fail_cause_map, cause_str);

	return sysfs_emit(buf, "%s\n", cause_str);
}

#define link_last_up_fail_cause_map(_num)                                                                                    \
	static inline ssize_t up_fail_cause_map_##_num##_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf) \
	{                                                                                                                    \
		return last_up_fail_cause_map_show(kobj, kattr, buf, (_num));                                                \
	}                                                                                                                    \
	static struct kobj_attribute link_last_up_fail_cause_map_##_num = __ATTR_RO(up_fail_cause_map_##_num)

link_last_up_fail_cause_map(0);
link_last_up_fail_cause_map(1);
link_last_up_fail_cause_map(2);
link_last_up_fail_cause_map(3);
link_last_up_fail_cause_map(4);
link_last_up_fail_cause_map(5);
link_last_up_fail_cause_map(6);
link_last_up_fail_cause_map(7);
link_last_up_fail_cause_map(8);
link_last_up_fail_cause_map(9);

static ssize_t last_up_fail_time_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf, u8 num)
{
	struct sl_ctrl_link *ctrl_link;
	u64                  up_fail_cause_map;
	time64_t             up_fail_time;
	int		     rtn;

	ctrl_link = container_of(kobj, struct sl_ctrl_link, last_up_fail_kobj);
	rtn = sl_core_link_last_up_fail_cause_map_info_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num, ctrl_link->ctrl_lgrp->num,
							   ctrl_link->num, num, &up_fail_cause_map, &up_fail_time);
	if (rtn)
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "last up_fail time show (num = %u, cause_map = 0x%llX, time = %lld %ptTd %ptTt)",
		   num, up_fail_cause_map, up_fail_time, &up_fail_time, &up_fail_time);

	if (up_fail_cause_map == SL_LINK_DOWN_CAUSE_NONE)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	return sysfs_emit(buf, "%ptTd %ptTt\n", &up_fail_time, &up_fail_time);
}

#define link_last_up_fail_time(_num)                                                                                    \
	static inline ssize_t up_fail_time_##_num##_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf) \
	{                                                                                                               \
		return last_up_fail_time_show(kobj, kattr, buf, (_num));                                                \
	}                                                                                                               \
	static struct kobj_attribute link_last_up_fail_time_##_num = __ATTR_RO(up_fail_time_##_num)

link_last_up_fail_time(0);
link_last_up_fail_time(1);
link_last_up_fail_time(2);
link_last_up_fail_time(3);
link_last_up_fail_time(4);
link_last_up_fail_time(5);
link_last_up_fail_time(6);
link_last_up_fail_time(7);
link_last_up_fail_time(8);
link_last_up_fail_time(9);

static struct attribute *last_up_fail_attrs[] = {
	&link_last_up_fail_cause_map_0.attr,
	&link_last_up_fail_time_0.attr,
	&link_last_up_fail_cause_map_1.attr,
	&link_last_up_fail_time_1.attr,
	&link_last_up_fail_cause_map_2.attr,
	&link_last_up_fail_time_2.attr,
	&link_last_up_fail_cause_map_3.attr,
	&link_last_up_fail_time_3.attr,
	&link_last_up_fail_cause_map_4.attr,
	&link_last_up_fail_time_4.attr,
	&link_last_up_fail_cause_map_5.attr,
	&link_last_up_fail_time_5.attr,
	&link_last_up_fail_cause_map_6.attr,
	&link_last_up_fail_time_6.attr,
	&link_last_up_fail_cause_map_7.attr,
	&link_last_up_fail_time_7.attr,
	&link_last_up_fail_cause_map_8.attr,
	&link_last_up_fail_time_8.attr,
	&link_last_up_fail_cause_map_9.attr,
	&link_last_up_fail_time_9.attr,
	NULL,
};
ATTRIBUTE_GROUPS(last_up_fail);

static struct kobj_type last_up_fail = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = last_up_fail_groups,
};

static int sl_sysfs_link_last_up_fail_create(struct sl_ctrl_link *ctrl_link)
{
	int rtn;

	rtn = kobject_init_and_add(&ctrl_link->last_up_fail_kobj,
				   &last_up_fail, &ctrl_link->kobj, "last_up_fail");
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "last up_fail create kobject_init_and_add failed [%d]", rtn);
		kobject_put(&ctrl_link->last_up_fail_kobj);
		return rtn;
	}

	return 0;
}

static void sl_sysfs_link_last_up_fail_delete(struct sl_ctrl_link *ctrl_link)
{
	kobject_put(&ctrl_link->last_up_fail_kobj);
}

static int sl_sysfs_link_last_down_create(struct sl_ctrl_link *ctrl_link)
{
	int rtn;

	rtn = kobject_init_and_add(&ctrl_link->last_down_kobj,
				   &last_down, &ctrl_link->kobj, "last_down");
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "last down create kobject_init_and_add failed [%d]", rtn);
		kobject_put(&ctrl_link->last_down_kobj);
		return rtn;
	}

	return 0;
}

static void sl_sysfs_link_last_down_delete(struct sl_ctrl_link *ctrl_link)
{
	kobject_put(&ctrl_link->last_down_kobj);
}
#endif /* CONFIG_SYSFS */

int sl_sysfs_link_create(struct sl_ctrl_link *ctrl_link)
{
#ifdef CONFIG_SYSFS
	int                  rtn;
	struct sl_core_link *core_link;

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "link create (num = %u)", ctrl_link->num);

	if (!ctrl_link->parent_kobj) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME, "link create missing parent");
		return -EBADRQC;
	}

	core_link = sl_core_link_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num,
				     ctrl_link->ctrl_lgrp->num, ctrl_link->num);

	rtn = kobject_init_and_add(&ctrl_link->kobj, &link_info, ctrl_link->parent_kobj, "link");
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "link create kobject_init_and_add failed [%d]", rtn);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_policy_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_policy_create failed [%d]", rtn);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_config_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_config_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_degrade_create(core_link, &ctrl_link->kobj);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_degrade_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_pml_rec_create(core_link, &ctrl_link->kobj);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME, "sl_sysfs_link_pml_rec_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_fec_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_fec_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		sl_sysfs_link_pml_rec_delete(core_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_caps_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_caps_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		sl_sysfs_link_pml_rec_delete(core_link);
		sl_sysfs_link_fec_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_counters_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_counters_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		sl_sysfs_link_pml_rec_delete(core_link);
		sl_sysfs_link_fec_delete(ctrl_link);
		sl_sysfs_link_caps_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_last_down_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_last_down_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		sl_sysfs_link_pml_rec_delete(core_link);
		sl_sysfs_link_fec_delete(ctrl_link);
		sl_sysfs_link_caps_delete(ctrl_link);
		sl_sysfs_link_counters_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}

	rtn = sl_sysfs_link_last_up_fail_create(ctrl_link);
	if (rtn) {
		sl_log_err(ctrl_link, LOG_BLOCK, LOG_NAME,
			   "sl_sysfs_link_last_up_fail_create failed [%d]", rtn);
		sl_sysfs_link_policy_delete(ctrl_link);
		sl_sysfs_link_config_delete(ctrl_link);
		sl_sysfs_link_degrade_delete(core_link);
		sl_sysfs_link_pml_rec_delete(core_link);
		sl_sysfs_link_fec_delete(ctrl_link);
		sl_sysfs_link_caps_delete(ctrl_link);
		sl_sysfs_link_counters_delete(ctrl_link);
		sl_sysfs_link_last_down_delete(ctrl_link);
		kobject_put(&ctrl_link->kobj);
		return rtn;
	}


	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME,
		   "link create (link_kobj = 0x%p)", &ctrl_link->kobj);

	return 0;
#else /* CONFIG_SYSFS */
	return 0;
#endif /* CONFIG_SYSFS */
}

void sl_sysfs_link_delete(struct sl_ctrl_link *ctrl_link)
{
#ifdef CONFIG_SYSFS
	struct sl_core_link *core_link;

	sl_log_dbg(ctrl_link, LOG_BLOCK, LOG_NAME, "link delete (num = %u)", ctrl_link->num);

	if (!ctrl_link->parent_kobj)
		return;

	core_link = sl_core_link_get(ctrl_link->ctrl_lgrp->ctrl_ldev->num,
				     ctrl_link->ctrl_lgrp->num, ctrl_link->num);

	sl_sysfs_link_policy_delete(ctrl_link);
	sl_sysfs_link_config_delete(ctrl_link);
	sl_sysfs_link_degrade_delete(core_link);
	sl_sysfs_link_pml_rec_delete(core_link);
	sl_sysfs_link_fec_delete(ctrl_link);
	sl_sysfs_link_caps_delete(ctrl_link);
	sl_sysfs_link_counters_delete(ctrl_link);
	sl_sysfs_link_last_down_delete(ctrl_link);
	sl_sysfs_link_last_up_fail_delete(ctrl_link);
	kobject_put(&ctrl_link->kobj);
#endif /* CONFIG_SYSFS */
}
