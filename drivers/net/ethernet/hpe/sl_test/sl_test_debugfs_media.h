/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_TEST_DEBUGFS_MEDIA_H_
#define _SL_TEST_DEBUGFS_MEDIA_H_

struct dentry;

int sl_test_debugfs_media_create(struct dentry *top_dir);
int sl_test_media_options_set(void);

int sl_test_media_cable_state_set_cmd(void);

#endif /* _SL_TEST_DEBUGFS_MEDIA_H_ */
