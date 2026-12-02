// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/bitmap.h>
#include <linux/debugfs.h>
#include <linux/module.h>
#include <linux/seq_file.h>

#include <linux/hpe/sl/sl_test.h>

#include "log/sl_log.h"
#include "sl_test_common.h"
#include "sl_test_debugfs_ldev.h"
#include "sl_test_debugfs_media.h"
#include "media/sl_media_jack.h"
#include "media/test/sl_media_test_str.h"

#define LOG_BLOCK "media"
#define LOG_NAME  SL_LOG_DEBUGFS_LOG_NAME

static DECLARE_BITMAP(test_media_options, SL_TEST_MEDIA_FEATURE_COUNT);
static struct sl_media_ldev media_ldev = {
	.magic = SL_MEDIA_LDEV_MAGIC,
};

static struct sl_media_jack media_jack = {
	.magic = SL_MEDIA_JACK_MAGIC,
	.media_ldev = &media_ldev,
};

#define STATIC_TEST_OPT_ENTRY(_name, _bit_field) static struct options_field_entry test_option_##_name = { \
	.options = test_media_options,                                                                     \
	.field   = SL_TEST_MEDIA_OPT_##_bit_field,                                                         \
}

STATIC_TEST_OPT_ENTRY(cable_state, CABLE_STATE_BIT);

static u32 cable_state;
static struct str_conv_u32 cable_state_entry = {
	.to_str = sl_media_test_cable_state_str,
	.to_u32 = sl_media_test_cable_state_from_str,
	.opts   = sl_media_test_cable_state_opts,
	.value  = &cable_state,
};

enum media_cmd_index {
	MEDIA_OPTION_SET_CMD,
	MEDIA_CABLE_STATE_SET_CMD,
	NUM_CMDS,
};

static struct cmd_entry media_cmd_list[] = {
	[MEDIA_OPTION_SET_CMD]      = { .cmd = "media_opt_set",         .desc = "set media test options",     .call = sl_test_media_options_set         },
	[MEDIA_CABLE_STATE_SET_CMD] = { .cmd = "media_cable_state_set", .desc = "set media test cable state", .call = sl_test_media_cable_state_set_cmd },
};

static ssize_t sl_test_media_cmd_write(struct file *f, const char __user *buf, size_t size, loff_t *pos)
{
	int     rtn;
	int     call_rtn;
	ssize_t len;
	char    cmd_buf[CMD_LEN];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media cmd write");

	if (*pos != 0) {
		sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "cmd_write partial");
		return 0;
	}

	if (!size || size >= sizeof(cmd_buf)) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "cmd_write too big (size = %zu)", size);
		return -ENOSPC;
	}

	len = simple_write_to_buffer(cmd_buf, sizeof(cmd_buf) - 1, pos, buf, size);
	if (len < 0) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "cmd_write simple_write_to_buffer [%zd]", len);
		return len;
	}

	cmd_buf[len] = '\0';

	rtn = sl_test_debugfs_cmd_call(cmd_buf, media_cmd_list, ARRAY_SIZE(media_cmd_list), &call_rtn);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "cmd_write failed (cmd_buf = %s) [%d]", cmd_buf, rtn);
		return rtn;
	}
	if (call_rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME,
			   "cmd_write call failed (cmd_buf = %s) [%d]", cmd_buf, call_rtn);
		return call_rtn;
	}

	return size;
}

static const struct file_operations sl_test_media_cmd_fops = {
	.owner = THIS_MODULE,
	.open  = simple_open,
	.write = sl_test_media_cmd_write,
};

static int sl_test_media_cmds_show(struct seq_file *s, void *unused)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media cmds show");

	rtn = sl_test_cmds_show(s, media_cmd_list, ARRAY_SIZE(media_cmd_list));
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media cmds show failed [%d]", rtn);
		return rtn;
	}

	return 0;
}

static int sl_test_media_cmds_open(struct inode *inode, struct file *file)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media cmds open");

	rtn = single_open(file, sl_test_media_cmds_show, inode->i_private);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media cmds open failed [%d]", rtn);
		return rtn;
	}

	return 0;
}

static const struct file_operations sl_test_media_cmds_fops = {
	.owner   = THIS_MODULE,
	.open    = sl_test_media_cmds_open,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = single_release,
};

int sl_test_debugfs_media_create(struct dentry *top_dir)
{
	int            rtn;
	struct dentry *media_dir;
	struct dentry *test_dir;
	struct dentry *options_dir;
	struct dentry *dentry;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media create");

	media_dir = debugfs_create_dir("media", top_dir);
	rtn = sl_test_debugfs_entry_check(media_dir);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media create debugfs_create_dir failed [%d]", rtn);
		return rtn;
	}

	SL_TEST_DEBUGFS_CREATE(u8, "jack_num", media_dir, &media_jack.num);

	test_dir = debugfs_create_dir("test", media_dir);
	rtn = sl_test_debugfs_entry_check(test_dir);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media create test debugfs_create_dir failed [%d]", rtn);
		return rtn;
	}

	SL_TEST_DEBUGFS_CREATE(str_conv_u32, "cable_state", test_dir, &cable_state_entry);

	options_dir = debugfs_create_dir("options", test_dir);
	rtn = sl_test_debugfs_entry_check(options_dir);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media create options debugfs_create_dir failed [%d]", rtn);
		return rtn;
	}

	SL_TEST_DEBUGFS_CREATE(opt, "cable_state", options_dir, &test_option_cable_state);

	dentry = debugfs_create_file("cmds", 0644, media_dir, NULL, &sl_test_media_cmds_fops);
	rtn = sl_test_debugfs_entry_check(dentry);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media create cmds debugfs_create_file failed [%d]", rtn);
		return rtn;
	}

	dentry = debugfs_create_file("cmd", 0644, media_dir, NULL, &sl_test_media_cmd_fops);
	rtn = sl_test_debugfs_entry_check(dentry);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media create cmd debugfs_create_file failed [%d]", rtn);
		return rtn;
	}

	return 0;
}

int sl_test_media_options_set(void)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media options set");

	media_ldev.num = sl_test_debugfs_ldev_num_get();

	rtn = sl_test_media_feature_set(&media_jack, test_media_options);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "media options set failed [%d]", rtn);
		return rtn;
	}

	return 0;
}

int sl_test_media_cable_state_set_cmd(void)
{
	int rtn;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media cable state set cmd");

	media_ldev.num = sl_test_debugfs_ldev_num_get();

	rtn = sl_test_media_cable_state_set(&media_jack, cable_state);
	if (rtn) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME,
			   "media cable state set cmd failed [%d]", rtn);
		return rtn;
	}

	return 0;
}
