// SPDX-License-Identifier: GPL-2.0
/* Copyright 2021-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/module.h>
#include <linux/string.h>

#include <linux/hpe/sl/sl_media.h>
#include <linux/hpe/sl/sl_lgrp.h>

#include "sl_log.h"
#include "sl_media_test_str.h"
#include "sl_media_jack.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_TEST_LOG_NAME

const char *sl_media_test_cable_state_str(u32 state)
{
	const char *str;

	str = sl_media_jack_cable_state_str(state);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "cable state str (state = %u, str = %s)", state, str);

	return str;
}
EXPORT_SYMBOL_GPL(sl_media_test_cable_state_str);

int sl_media_test_cable_state_from_str(const char *str, u32 *state)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "cable state from str");

	if (!str || !state) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "cable state from str invalid argument");
		return -EINVAL;
	}

	if (!strncmp(str, "not-ready-low-power", 19)) {
		*state = SL_MEDIA_CABLE_STATE_LOW_PWR;
		return 0;
	}

	if (!strncmp(str, "powering-up", 11)) {
		*state = SL_MEDIA_CABLE_STATE_PWR_UP;
		return 0;
	}

	if (!strncmp(str, "ready-high-power", 16)) {
		*state = SL_MEDIA_CABLE_STATE_READY;
		return 0;
	}

	if (!strncmp(str, "powering-down", 13)) {
		*state = SL_MEDIA_CABLE_STATE_PWR_DN;
		return 0;
	}

	if (!strncmp(str, "fault", 5)) {
		*state = SL_MEDIA_CABLE_STATE_FAULT;
		return 0;
	}

	if (!strncmp(str, "invalid", 7)) {
		*state = SL_MEDIA_CABLE_STATE_INVALID;
		return 0;
	}

	sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "cable state from str no match");

	return -ENOENT;
}
EXPORT_SYMBOL_GPL(sl_media_test_cable_state_from_str);

void sl_media_test_cable_state_opts(char *buf, size_t size)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "cable state opts");

	snprintf(buf, size, "%s %s %s %s %s %s\n",
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_LOW_PWR),
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_PWR_UP),
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_READY),
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_PWR_DN),
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_FAULT),
		 sl_media_jack_cable_state_str(SL_MEDIA_CABLE_STATE_INVALID));
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "cable state opts (opts = %s)", buf);
}
EXPORT_SYMBOL_GPL(sl_media_test_cable_state_opts);

int sl_media_test_type_from_str(const char *str, u32 *type)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "type from str");

	if (!str || !type) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "type from str invalid argument");
		return -EINVAL;
	}

	if (!strncmp(str, "headshell", 9)) {
		*type = SL_MEDIA_TYPE_HEADSHELL;
		return 0;
	}

	if (!strncmp(str, "backplane", 9)) {
		*type = SL_MEDIA_TYPE_BACKPLANE;
		return 0;
	}

	if (!strncmp(str, "electrical", 10)) {
		*type = SL_MEDIA_TYPE_ELECTRICAL;
		return 0;
	}

	if (!strncmp(str, "optical", 7)) {
		*type = SL_MEDIA_TYPE_OPTICAL;
		return 0;
	}

	if (!strncmp(str, "passive", 7)) {
		*type = SL_MEDIA_TYPE_PASSIVE;
		return 0;
	}

	if (!strncmp(str, "active", 6)) {
		*type = SL_MEDIA_TYPE_ACTIVE;
		return 0;
	}

	if (!strncmp(str, "analog", 6)) {
		*type = SL_MEDIA_TYPE_ANALOG;
		return 0;
	}

	if (!strncmp(str, "digital", 7)) {
		*type = SL_MEDIA_TYPE_DIGITAL;
		return 0;
	}

	if (!strncmp(str, "AOC", 3)) {
		*type = SL_MEDIA_TYPE_AOC;
		return 0;
	}

	if (!strncmp(str, "PEC", 3)) {
		*type = SL_MEDIA_TYPE_PEC;
		return 0;
	}

	if (!strncmp(str, "AEC", 3)) {
		*type = SL_MEDIA_TYPE_AEC;
		return 0;
	}

	if (!strncmp(str, "BKP", 3)) {
		*type = SL_MEDIA_TYPE_BKP;
		return 0;
	}

	sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "type from str no match");
	return -ENOENT;
}
