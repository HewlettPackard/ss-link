/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_COMMON_H_
#define _SL_COMMON_H_

#include <linux/build_bug.h>
#include <linux/kernel.h>
#include <linux/spinlock.h>
#include <linux/types.h>

#define SL_STR_MAP_STR_SIZE_DEFAULT 650 /* need headroom for frame size of 1024 */

#define is_flag_set(_flags, _flag) ({              \
		typeof(_flags) __flags = (_flags); \
		typeof(_flag)  __flag  = (_flag);  \
						   \
		((__flags & __flag) == __flag);    \
})

struct sl_str_map {
	const char * const *strings;
	unsigned int        num_strings;
};

int sl_str_map_create(u64 map, const struct sl_str_map *str_map,
		      char *dest, unsigned int dest_size);

struct sl_history {
	spinlock_t  lock;        /* Protects history records and indices */
	u8         *records;
	size_t      record_size;
	u32         capacity;
	u32         next;
	u32         count;
};

void sl_history_init(struct sl_history *history, void *records, u32 capacity, size_t record_size);

#define SL_HISTORY_INIT(_history, _records)                                    \
	do {                                                                   \
		typeof(_history) __history = (_history);                       \
		typeof(_records) *__records = &(_records);                     \
		BUILD_BUG_ON(ARRAY_SIZE(*__records) == 0);                     \
		sl_history_init(__history, *__records, ARRAY_SIZE(*__records), \
				sizeof((*__records)[0]));                      \
	} while (0)

void sl_history_record_add(struct sl_history *history, const void *record, u32 *slot);
void sl_history_count_get(struct sl_history *history, u32 *count);
__must_check int sl_history_record_get(struct sl_history *history, u32 index, void *record);

#endif /* _SL_COMMON_H_ */
