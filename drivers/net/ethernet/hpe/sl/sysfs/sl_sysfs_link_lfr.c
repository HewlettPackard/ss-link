// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/kobject.h>
#include <linux/sysfs.h>

#include "sl_core_link.h"
#include "sl_log.h"
#include "sl_sysfs.h"
#include "sl_sysfs_history.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_SYSFS_LOG_NAME

#ifdef CONFIG_SYSFS
static ssize_t attempts_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;

	core_link = container_of(kobj, struct sl_core_link, lfr.kobj);
	return sysfs_emit(buf, "%llu\n", (unsigned long long)atomic64_read(&core_link->lfr.counters.attempts));
}

static ssize_t successes_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	struct sl_core_link *core_link;

	core_link = container_of(kobj, struct sl_core_link, lfr.kobj);
	return sysfs_emit(buf, "%llu\n", (unsigned long long)atomic64_read(&core_link->lfr.counters.successes));
}

static struct kobj_attribute attempts = __ATTR_RO(attempts);
static struct kobj_attribute successes = __ATTR_RO(successes);

static struct attribute *lfr_attrs[] = {
	&attempts.attr,
	&successes.attr,
	NULL
};
ATTRIBUTE_GROUPS(lfr);

static struct kobj_type lfr = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = lfr_groups,
};

enum lfr_history_field {
	LFR_HISTORY_TIMESTAMP,
	LFR_HISTORY_TIME_MS,
	LFR_HISTORY_RECOVERED,
	LFR_HISTORY_ALIGNED,
	LFR_HISTORY_FAULT,
	LFR_HISTORY_LOCAL_FAULT,
	LFR_HISTORY_HI_SER,
	LFR_HISTORY_NUM_FIELDS,
};

static ssize_t lfr_history_show(struct kobject *kobj, struct kobj_attribute *kattr, char *buf)
{
	const struct sl_sysfs_history_attr      *attr;
	struct sl_core_link                     *core_link;
	struct sl_core_link_lfr_history_record   record;
	u32                                      count;
	int                                      rtn;

	attr = sl_sysfs_history_attr_from_kattr(kattr);
	core_link = container_of(kobj, struct sl_core_link, lfr.history.kobj);

	sl_history_count_get(&core_link->lfr.history.ring_buffer, &count);
	if (attr->index >= count)
		return sysfs_emit(buf, SL_SYSFS_STR_NONE "\n");

	rtn = sl_history_record_get(&core_link->lfr.history.ring_buffer, attr->index, &record);
	if (rtn) {
		sl_log_warn_trace(core_link, LOG_BLOCK, LOG_NAME,
				  "lfr history get failed (index = %u) [%d]", attr->index, rtn);
		return rtn;
	}

	switch (attr->field) {
	case LFR_HISTORY_TIMESTAMP:
		return sysfs_emit(buf, "%ptTd %ptTt\n", &record.timestamp, &record.timestamp);
	case LFR_HISTORY_TIME_MS:
		return sysfs_emit(buf, "%u\n", record.time_ms);
	case LFR_HISTORY_RECOVERED:
		return sysfs_emit(buf, "%s\n", record.recovered ? "true" : "false");
	case LFR_HISTORY_ALIGNED:
		return sysfs_emit(buf, "%u\n", record.pcs_status.aligned);
	case LFR_HISTORY_FAULT:
		return sysfs_emit(buf, "%u\n", record.pcs_status.fault);
	case LFR_HISTORY_LOCAL_FAULT:
		return sysfs_emit(buf, "%u\n", record.pcs_status.local_fault);
	case LFR_HISTORY_HI_SER:
		return sysfs_emit(buf, "%u\n", record.pcs_status.hi_ser);
	default:
		sl_log_warn_trace(core_link, LOG_BLOCK, LOG_NAME,
				  "lfr history invalid field (field = %u)", attr->field);
		return -EINVAL;
	}
}

#define LFR_HISTORY_ATTR(_name, _entry, _field) \
	(SL_SYSFS_HISTORY_ATTR(_name, _entry, LFR_HISTORY_##_field, lfr_history_show))

#define LFR_HISTORY_RECORD_ATTRS(_index)                    \
	LFR_HISTORY_ATTR(timestamp,   _index, TIMESTAMP),   \
	LFR_HISTORY_ATTR(time_ms,     _index, TIME_MS),     \
	LFR_HISTORY_ATTR(recovered,   _index, RECOVERED),   \
	LFR_HISTORY_ATTR(aligned,     _index, ALIGNED),     \
	LFR_HISTORY_ATTR(fault,       _index, FAULT),       \
	LFR_HISTORY_ATTR(local_fault, _index, LOCAL_FAULT), \
	LFR_HISTORY_ATTR(hi_ser,      _index, HI_SER)

static struct attribute *lfr_history_attrs[] = {
	LFR_HISTORY_RECORD_ATTRS(0),
	LFR_HISTORY_RECORD_ATTRS(1),
	LFR_HISTORY_RECORD_ATTRS(2),
	LFR_HISTORY_RECORD_ATTRS(3),
	LFR_HISTORY_RECORD_ATTRS(4),
	LFR_HISTORY_RECORD_ATTRS(5),
	LFR_HISTORY_RECORD_ATTRS(6),
	LFR_HISTORY_RECORD_ATTRS(7),
	LFR_HISTORY_RECORD_ATTRS(8),
	LFR_HISTORY_RECORD_ATTRS(9),
	NULL
};

static_assert(ARRAY_SIZE(lfr_history_attrs) == SL_CORE_LINK_LFR_HISTORY_NUM_RECORDS * LFR_HISTORY_NUM_FIELDS + 1);
ATTRIBUTE_GROUPS(lfr_history);

static struct kobj_type lfr_history = {
	.sysfs_ops      = &kobj_sysfs_ops,
	.default_groups = lfr_history_groups,
};
#endif

int sl_sysfs_link_lfr_create(struct sl_core_link *core_link, struct kobject *parent_kobj)
{
#ifdef CONFIG_SYSFS
	int rtn;

	rtn = kobject_init_and_add(&core_link->lfr.kobj, &lfr, parent_kobj, "lfr");
	if (rtn) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME, "lfr create failed [%d]", rtn);
		kobject_put(&core_link->lfr.kobj);
		return rtn;
	}

	rtn = kobject_init_and_add(&core_link->lfr.history.kobj, &lfr_history,
				   &core_link->lfr.kobj, "history");
	if (rtn) {
		sl_log_err(core_link, LOG_BLOCK, LOG_NAME, "lfr history create failed [%d]", rtn);
		kobject_put(&core_link->lfr.history.kobj);
		kobject_put(&core_link->lfr.kobj);
		return rtn;
	}
#endif
	return 0;
}

void sl_sysfs_link_lfr_delete(struct sl_core_link *core_link)
{
#ifdef CONFIG_SYSFS
	kobject_put(&core_link->lfr.history.kobj);
	kobject_put(&core_link->lfr.kobj);
#endif
}
