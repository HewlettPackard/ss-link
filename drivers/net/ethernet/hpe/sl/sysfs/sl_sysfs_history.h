/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_SYSFS_HISTORY_H_
#define _SL_SYSFS_HISTORY_H_

#include <linux/kobject.h>
#include <linux/sysfs.h>

struct sl_sysfs_history_attr {
	struct kobj_attribute attr;
	u32                   index;
	u32                   field;
};

/* For use in static attribute group arrays. */
#define SL_SYSFS_HISTORY_ATTR(_name, _index, _field, _show)          \
	(&((struct sl_sysfs_history_attr) {                          \
		.attr = __ATTR(_name##_##_index, 0444, _show, NULL), \
		.index = (_index),                                   \
		.field = (_field),                                   \
	}).attr.attr)

static inline const struct sl_sysfs_history_attr *sl_sysfs_history_attr_from_kattr(struct kobj_attribute *kattr)
{
	return container_of(kattr, struct sl_sysfs_history_attr, attr);
}

#endif /* _SL_SYSFS_HISTORY_H_ */
