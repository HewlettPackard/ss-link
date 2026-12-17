// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/bitops.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/types.h>

#include "sl_log.h"
#include "sl_core_str.h"
#include "data/sl_core_data_link.h"
#include "hw/sl_core_hw_ald.h"

#include "sl_sysfs.h"
#include "sl_sysfs_history.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_SYSFS_LOG_NAME

#ifdef CONFIG_SYSFS
static ssize_t rx_fecl_health_good_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u32                  rx_fecl_health_good;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_rx_fecl_health_good_get(core_link, &rx_fecl_health_good);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "rx fecl health good show (rx_fecl_health_good = 0x%08X)", rx_fecl_health_good);

	return sysfs_emit(buf, "0x%08X\n", rx_fecl_health_good);
}

static ssize_t lp_pls_available_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   lp_pls_available;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_lp_pls_available_get(core_link, &lp_pls_available);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "lp pls available show (lp_pls_available = 0x%02X)", lp_pls_available);

	return sysfs_emit(buf, "0x%02X\n", lp_pls_available);
}

static ssize_t rx_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   rx_state;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_rx_state_get(core_link, &rx_state);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx state show (rx_state = %u %s)",
		   rx_state, sl_core_link_ald_degrade_state_str(rx_state));

	return sysfs_emit(buf, "%s\n", sl_core_link_ald_degrade_state_str(rx_state));
}

static ssize_t rx_pls_available_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   rx_pls_available;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_rx_pls_available_get(core_link, &rx_pls_available);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "rx pls available show (rx_pls_available = 0x%02X)", rx_pls_available);

	return sysfs_emit(buf, "0x%02X\n", rx_pls_available);
}

static ssize_t tx_state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   tx_state;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_tx_state_get(core_link, &tx_state);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx state show (tx_state = %u %s)",
		   tx_state, sl_core_link_ald_degrade_state_str(tx_state));

	return sysfs_emit(buf, "%s\n", sl_core_link_ald_degrade_state_str(tx_state));
}

static ssize_t tx_lane_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   tx_lane;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_tx_lane_get(core_link, &tx_lane);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx lane show (tx_lane = %u)", tx_lane);

	return sysfs_emit(buf, "%u\n", tx_lane);
}

static ssize_t degrade_failure_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   degrade_failure;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_degrade_failure_get(core_link, &degrade_failure);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "degrade failure show (degrade_failure = %u)", degrade_failure);

	return sysfs_emit(buf, "%s\n", degrade_failure ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
}

static ssize_t degrading_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   degrading;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_hw_link_ald_degrading_get(core_link, &degrading);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "degrading show (degrading = %u)", degrading);

	return sysfs_emit(buf, "%u\n", degrading);
}

static ssize_t state_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   ald_state;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "state show");

	sl_core_hw_link_ald_state_get(core_link, &ald_state);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "state show (state = %u %s)",
		   ald_state, sl_link_ald_state_str(ald_state));

	return sysfs_emit(buf, "%s\n", sl_link_ald_state_str(ald_state));
}

static ssize_t is_rx_degraded_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_core_link *core_link;
	bool                 rx_degraded;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx degraded show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	rtn = sl_core_data_link_ald_is_rx_degraded(core_link, &rx_degraded);
	if (rtn)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_ERROR);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx degraded show (degraded = %s)",
		   rx_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);

	return sysfs_emit(buf, "%s\n", rx_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
}

static ssize_t rx_available_map_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;
	u8                   rx_available_map;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx available map show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	sl_core_data_link_ald_rx_available_map_get(core_link, &rx_available_map);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx available map show (map = 0x%X)", rx_available_map);

	return sysfs_emit(buf, "0x%02X\n", rx_available_map);
}

static ssize_t rx_link_speed_gbps_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_core_link *core_link;
	u16                  link_speed_gbps;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "rx link speed show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	rtn = sl_core_data_link_ald_rx_link_speed_get(core_link, &link_speed_gbps);
	if (rtn)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_ERROR);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "rx link speed show (link_speed_gbps = %u)", link_speed_gbps);

	return sysfs_emit(buf, "%u\n", link_speed_gbps);
}

static ssize_t is_tx_degraded_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_core_link *core_link;
	bool                 tx_degraded;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx degraded show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	rtn = sl_core_data_link_ald_is_tx_degraded(core_link, &tx_degraded);
	if (rtn)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_ERROR);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx degraded show (degraded = %s)",
		   tx_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);

	return sysfs_emit(buf, "%s\n", tx_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
}

static ssize_t tx_available_map_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_core_link *core_link;
	u8                   tx_available_map;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx available map show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	rtn = sl_core_data_link_ald_tx_available_map_get(core_link, &tx_available_map);
	if (rtn)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_ERROR);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx available map show (map = 0x%X)", tx_available_map);

	return sysfs_emit(buf, "0x%02X\n", tx_available_map);
}

static ssize_t tx_link_speed_gbps_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                  rtn;
	struct sl_core_link *core_link;
	u16                  link_speed_gbps;
	u8                   is_active;

	core_link = container_of(kobj, struct sl_core_link, ald_kobj);
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "tx link speed show");

	sl_core_hw_link_ald_state_is_active(core_link, &is_active);
	if (!is_active)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_INACTIVE);

	rtn = sl_core_data_link_ald_tx_link_speed_get(core_link, &link_speed_gbps);
	if (rtn)
		return sysfs_emit(buf, "%s\n", SL_SYSFS_STR_ERROR);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
		   "tx link speed show (speed = %u)", link_speed_gbps);

	return sysfs_emit(buf, "%u\n", link_speed_gbps);
}

static struct kobj_attribute ald_rx_fecl_health_good    = __ATTR_RO(rx_fecl_health_good);
static struct kobj_attribute ald_lp_pls_available       = __ATTR_RO(lp_pls_available);
static struct kobj_attribute ald_rx_state               = __ATTR_RO(rx_state);
static struct kobj_attribute ald_rx_pls_available       = __ATTR_RO(rx_pls_available);
static struct kobj_attribute ald_tx_state               = __ATTR_RO(tx_state);
static struct kobj_attribute ald_tx_lane                = __ATTR_RO(tx_lane);
static struct kobj_attribute ald_degrade_failure        = __ATTR_RO(degrade_failure);
static struct kobj_attribute ald_degrading              = __ATTR_RO(degrading);
static struct kobj_attribute ald_state                  = __ATTR_RO(state);
static struct kobj_attribute ald_is_rx_degraded         = __ATTR_RO(is_rx_degraded);
static struct kobj_attribute ald_rx_available_map       = __ATTR_RO(rx_available_map);
static struct kobj_attribute ald_rx_link_speed_gbps     = __ATTR_RO(rx_link_speed_gbps);
static struct kobj_attribute ald_is_tx_degraded         = __ATTR_RO(is_tx_degraded);
static struct kobj_attribute ald_tx_available_map       = __ATTR_RO(tx_available_map);
static struct kobj_attribute ald_tx_link_speed_gbps     = __ATTR_RO(tx_link_speed_gbps);
static struct attribute *ald_attrs[] = {
	&ald_rx_fecl_health_good.attr,
	&ald_lp_pls_available.attr,
	&ald_rx_state.attr,
	&ald_rx_pls_available.attr,
	&ald_tx_state.attr,
	&ald_tx_lane.attr,
	&ald_degrade_failure.attr,
	&ald_degrading.attr,
	&ald_state.attr,
	&ald_is_rx_degraded.attr,
	&ald_rx_available_map.attr,
	&ald_rx_link_speed_gbps.attr,
	&ald_is_tx_degraded.attr,
	&ald_tx_available_map.attr,
	&ald_tx_link_speed_gbps.attr,
	NULL
};
ATTRIBUTE_GROUPS(ald);

static struct kobj_type ald = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = ald_groups,
};

enum ald_history_field {
	ALD_HISTORY_TIMESTAMP,
	ALD_HISTORY_TX_LINK_SPEED_GBPS,
	ALD_HISTORY_RX_LINK_SPEED_GBPS,
	ALD_HISTORY_IS_TX_DEGRADED,
	ALD_HISTORY_IS_RX_DEGRADED,
	ALD_HISTORY_TX_AVAILABLE_MAP,
	ALD_HISTORY_RX_AVAILABLE_MAP,
	ALD_HISTORY_RX_FECL_HEALTH_GOOD,
	ALD_HISTORY_RX_PLS_AVAILABLE,
	ALD_HISTORY_LP_PLS_AVAILABLE,
	ALD_HISTORY_DEGRADE_FAILURE,
	ALD_HISTORY_NUM_FIELDS,
};

static ssize_t ald_history_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	int                                     rtn;
	u32                                     count;
	bool                                    is_degraded;
	const struct sl_sysfs_history_attr     *attr;
	struct sl_core_link                    *core_link;
	struct sl_core_link_ald_history_record  record;

	attr      = sl_sysfs_history_attr_from_kattr(kattr);
	core_link = container_of(kobj, struct sl_core_link, ald.history_kobj);

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "ald history show (attr = %s)", kattr->attr.name);

	sl_history_count_get(&core_link->ald.history, &count);
	if (attr->index >= count) {
		sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME,
			   "ald history show no entry (index = %u, count = %u)", attr->index, count);
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");
	}

	rtn = sl_history_record_get(&core_link->ald.history, attr->index, &record);
	if (rtn == -ENOENT)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");
	if (rtn) {
		sl_log_err_trace(core_link, LOG_BLOCK, LOG_NAME,
				 "ald history show get failed (attr = %s) [%d]", kattr->attr.name, rtn);
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");
	}

	switch (attr->field) {
	case ALD_HISTORY_TIMESTAMP:
		return sysfs_emit(buf, "%ptTd %ptTt\n", &record.timestamp, &record.timestamp);
	case ALD_HISTORY_TX_LINK_SPEED_GBPS:
		return sysfs_emit(buf, "%u\n", record.notif.tx_link_speed_gbps);
	case ALD_HISTORY_RX_LINK_SPEED_GBPS:
		return sysfs_emit(buf, "%u\n", record.notif.rx_link_speed_gbps);
	case ALD_HISTORY_IS_TX_DEGRADED:
		rtn = sl_core_data_link_ald_is_degraded(core_link, record.status.tx_state, &is_degraded);
		if (rtn)
			return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");
		return sysfs_emit(buf, "%s\n", is_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
	case ALD_HISTORY_IS_RX_DEGRADED:
		rtn = sl_core_data_link_ald_is_degraded(core_link, record.status.rx_state, &is_degraded);
		if (rtn)
			return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");
		return sysfs_emit(buf, "%s\n", is_degraded ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
	case ALD_HISTORY_TX_AVAILABLE_MAP:
		return sysfs_emit(buf, "0x%02X\n", record.notif.tx_available_map);
	case ALD_HISTORY_RX_AVAILABLE_MAP:
		return sysfs_emit(buf, "0x%02X\n", record.notif.rx_available_map);
	case ALD_HISTORY_RX_FECL_HEALTH_GOOD:
		return sysfs_emit(buf, "0x%08X\n", record.status.rx_fecl_health_good);
	case ALD_HISTORY_RX_PLS_AVAILABLE:
		return sysfs_emit(buf, "0x%02X\n", record.status.rx_pls_available);
	case ALD_HISTORY_LP_PLS_AVAILABLE:
		return sysfs_emit(buf, "0x%02X\n", record.status.lp_pls_available);
	case ALD_HISTORY_DEGRADE_FAILURE:
		return sysfs_emit(buf, "%s\n", record.status.degrade_failure ? SL_SYSFS_STR_YES : SL_SYSFS_STR_NO);
	default:
		sl_log_err_trace(core_link, LOG_BLOCK, LOG_NAME,
				 "ald history show invalid field (attr = %s, field = %u)",
				 kattr->attr.name, attr->field);
		return sysfs_emit(buf, SL_SYSFS_STR_ERROR "\n");
	}
}

#define ALD_HISTORY_ATTR(_name, _entry, _field) \
	(SL_SYSFS_HISTORY_ATTR(_name, _entry, ALD_HISTORY_##_field, ald_history_show))

#define ALD_HISTORY_RECORD_ATTRS(_index)                                    \
	ALD_HISTORY_ATTR(timestamp,           _index, TIMESTAMP),           \
	ALD_HISTORY_ATTR(tx_link_speed_gbps,  _index, TX_LINK_SPEED_GBPS),  \
	ALD_HISTORY_ATTR(rx_link_speed_gbps,  _index, RX_LINK_SPEED_GBPS),  \
	ALD_HISTORY_ATTR(is_tx_degraded,      _index, IS_TX_DEGRADED),      \
	ALD_HISTORY_ATTR(is_rx_degraded,      _index, IS_RX_DEGRADED),      \
	ALD_HISTORY_ATTR(tx_available_map,    _index, TX_AVAILABLE_MAP),    \
	ALD_HISTORY_ATTR(rx_available_map,    _index, RX_AVAILABLE_MAP),    \
	ALD_HISTORY_ATTR(rx_fecl_health_good, _index, RX_FECL_HEALTH_GOOD), \
	ALD_HISTORY_ATTR(rx_pls_available,    _index, RX_PLS_AVAILABLE),    \
	ALD_HISTORY_ATTR(lp_pls_available,    _index, LP_PLS_AVAILABLE),    \
	ALD_HISTORY_ATTR(degrade_failure,     _index, DEGRADE_FAILURE)

static struct attribute *ald_history_attrs[] = {
	ALD_HISTORY_RECORD_ATTRS(0),
	ALD_HISTORY_RECORD_ATTRS(1),
	ALD_HISTORY_RECORD_ATTRS(2),
	ALD_HISTORY_RECORD_ATTRS(3),
	ALD_HISTORY_RECORD_ATTRS(4),
	ALD_HISTORY_RECORD_ATTRS(5),
	ALD_HISTORY_RECORD_ATTRS(6),
	ALD_HISTORY_RECORD_ATTRS(7),
	ALD_HISTORY_RECORD_ATTRS(8),
	ALD_HISTORY_RECORD_ATTRS(9),
	NULL
};

static_assert(ARRAY_SIZE(ald_history_attrs) == SL_CORE_LINK_ALD_HISTORY_NUM_RECORDS * ALD_HISTORY_NUM_FIELDS + 1);
ATTRIBUTE_GROUPS(ald_history);

static struct kobj_type ald_history = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = ald_history_groups,
};
#endif /* CONFIG_SYSFS */

int sl_sysfs_link_ald_create(struct sl_core_link *core_link, struct kobject *parent_kobj)
{
#ifdef CONFIG_SYSFS
	int rtn;
#endif

	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "ald create");

#ifdef CONFIG_SYSFS
	rtn = kobject_init_and_add(&core_link->ald_kobj, &ald, parent_kobj, "ald");
	if (rtn) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME,
			   "ald create kobject_init_and_add failed [%d]", rtn);
		kobject_put(&core_link->ald_kobj);
		return rtn;
	}

	rtn = kobject_init_and_add(&core_link->ald.history_kobj, &ald_history, &core_link->ald_kobj, "history");
	if (rtn) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME,
			   "ald create history kobject_init_and_add failed [%d]", rtn);
		kobject_put(&core_link->ald.history_kobj);
		kobject_put(&core_link->ald_kobj);
		return rtn;
	}

	return 0;
#else /* CONFIG_SYSFS */
	return 0;
#endif /* CONFIG_SYSFS */
}

void sl_sysfs_link_ald_delete(struct sl_core_link *core_link)
{
	sl_log_dbg(core_link, LOG_BLOCK, LOG_NAME, "ald delete");

#ifdef CONFIG_SYSFS
	kobject_put(&core_link->ald.history_kobj);
	kobject_put(&core_link->ald_kobj);
#endif /* CONFIG_SYSFS */
}
