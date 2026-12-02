// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/compiler.h>
#include <linux/errno.h>
#include <linux/string.h>

#include "sl_asic.h"
#include "sl_log.h"
#include "sl_test_data_media.h"
#include "media/sl_media_jack.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_TEST_LOG_NAME

static u8 sl_test_data_media_cable_states[SL_ASIC_MAX_LDEVS][SL_MEDIA_MAX_JACK_NUM];

int sl_test_data_media_jack_check(struct sl_media_jack *media_jack)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data media jack check");

	if (!media_jack) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media NULL jack");
		return -EINVAL;
	}

	if (!media_jack->media_ldev) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media NULL ldev");
		return -EINVAL;
	}

	if (media_jack->media_ldev->num >= SL_ASIC_MAX_LDEVS) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media invalid ldev num [%u]",
			   media_jack->media_ldev->num);
		return -EINVAL;
	}

	if (media_jack->num >= SL_MEDIA_MAX_JACK_NUM) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media invalid jack num [%u]",
			   media_jack->num);
		return -EINVAL;
	}

	return 0;
}

int sl_test_data_media_cable_state_set(struct sl_media_jack *media_jack, u8 state)
{
	int rtn;

	sl_log_dbg(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state set (state = %u %s)",
		   state, sl_media_jack_cable_state_str(state));

	rtn = sl_test_data_media_jack_check(media_jack);
	if (rtn) {
		sl_log_err(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state set jack check failed [%d]", rtn);
		return rtn;
	}

	if (state > SL_MEDIA_CABLE_STATE_FAULT) {
		sl_log_err(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state set invalid (state = %u %s)",
			   state, sl_media_jack_cable_state_str(state));
		return -EINVAL;
	}

	WRITE_ONCE(sl_test_data_media_cable_states[media_jack->media_ldev->num][media_jack->num], state);

	sl_log_dbg(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state set (state = %u %s)",
		   state, sl_media_jack_cable_state_str(state));
	return 0;
}

int sl_test_data_media_cable_state_get(struct sl_media_jack *media_jack, u8 *state)
{
	int rtn;

	sl_log_dbg(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state get");

	rtn = sl_test_data_media_jack_check(media_jack);
	if (rtn) {
		sl_log_err(media_jack, LOG_BLOCK, LOG_NAME, "data media cable state get jack check failed [%d]", rtn);
		return rtn;
	}

	if (!state) {
		sl_log_err(media_jack, LOG_BLOCK, LOG_NAME, "media cable state get NULL state");
		return -EINVAL;
	}

	*state = READ_ONCE(sl_test_data_media_cable_states[media_jack->media_ldev->num][media_jack->num]);

	sl_log_dbg(media_jack, LOG_BLOCK, LOG_NAME, "media cable state get (state = %u %s)",
		   *state, sl_media_jack_cable_state_str(*state));

	return 0;
}

void sl_test_data_media_jack_reset(u8 ldev_num, u8 jack_num)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data media jack reset (ldev_num = %u, jack_num = %u)",
		   ldev_num, jack_num);

	if (ldev_num >= SL_ASIC_MAX_LDEVS) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media jack reset invalid ldev num [%u]", ldev_num);
		return;
	}

	if (jack_num >= SL_MEDIA_MAX_JACK_NUM) {
		sl_log_err(NULL, LOG_BLOCK, LOG_NAME, "data media jack reset invalid jack num [%u]", jack_num);
		return;
	}

	WRITE_ONCE(sl_test_data_media_cable_states[ldev_num][jack_num],
		   SL_MEDIA_CABLE_STATE_INVALID);
}

void sl_test_data_media_init(void)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "media init");

	memset(sl_test_data_media_cable_states, SL_MEDIA_CABLE_STATE_INVALID,
	       sizeof(sl_test_data_media_cable_states));
}
