// SPDX-License-Identifier: GPL-2.0
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>

#include "sl_asic.h"
#include "base/sl_media_log.h"
#include "sl_media_jack.h"
#include "data/sl_media_data_jack.h"

#define LOG_NAME SL_MEDIA_DATA_JACK_LOG_NAME

int sl_media_data_jack_scan(struct sl_media_ldev *media_ldev)
{
	struct sl_media_jack *media_jack;
	u8                    i;
	u8                    j;
	u8                    start;
	u8                    end;
	u8                    index;

	sl_media_log_dbg(media_ldev, LOG_NAME, "jack scan");

	for (i = 0; i < SL_MEDIA_MAX_JACK_NUM; ++i) {
		media_jack = sl_media_data_jack_get(media_ldev->num, i);
		start = i * SL_MEDIA_LGRPS_PER_PORT;
		end = start + SL_MEDIA_LGRPS_PER_PORT;
		index = 0;
		for (j = start; j < end; ++j) {
			media_jack->cable_info[index].ldev_num = media_ldev->num;
			media_jack->cable_info[index].lgrp_num = j;
			media_jack->state                      = SL_MEDIA_JACK_CABLE_INSERTED;
			index++;
		}
	}

	return 0;
}

void sl_media_data_jack_scan_cancel(struct sl_media_ldev *media_ldev)
{
}

int sl_media_data_jack_lgrp_connect(struct sl_media_lgrp *media_lgrp)
{
	struct sl_media_jack *media_jack;
	u8                    i;

	sl_media_log_dbg(media_lgrp, LOG_NAME, "jack lgrp connect");

	media_jack = sl_media_data_jack_get(media_lgrp->media_ldev->num,
					    media_lgrp->num >> (SL_MEDIA_LGRPS_DIVIDE_PER_PORT));
	for (i = 0; i < SL_MEDIA_LGRPS_PER_PORT; ++i) {
		if (media_jack->cable_info[i].lgrp_num == media_lgrp->num) {
			media_lgrp->media_jack = media_jack;
			media_lgrp->cable_info = &media_jack->cable_info[i];
			return 0;
		}
	}

	return -EFAULT;
}

int sl_media_data_jack_unregister_event_notifier(void)
{
	return 0;
}

void sl_media_data_jack_event_ignore_set(bool val)
{
}

int sl_media_data_jack_cable_downshift(struct sl_media_jack *media_jack, u8 version)
{
	return 0;
}

int sl_media_data_jack_cable_hw_shift_state_get(struct sl_media_jack *media_jack)
{
	return SL_MEDIA_JACK_CABLE_HW_SHIFT_STATE_DOWNSHIFTED;
}

int sl_media_data_jack_cable_upshift(struct sl_media_jack *media_jack, u8 version)
{
	return 0;
}

int sl_media_data_jack_cable_temp_get(struct sl_media_jack *media_jack, u8 *temp)
{
	*temp = 24;
	return 0;
}

void sl_media_data_jack_led_set(struct sl_media_jack *media_jack)
{
}

int sl_media_data_jack_cable_temp_warn_limit_get(struct sl_media_jack *media_jack, u8 *temp_warn_limit_c)
{
	*temp_warn_limit_c = 65;
	return 0;
}

int sl_media_data_jack_cable_temp_down_limit_get(struct sl_media_jack *media_jack, u8 *temp_down_limit_c)
{
	*temp_down_limit_c = 80;
	return 0;
}

void sl_media_data_jack_cable_temp_monitor_start(struct sl_media_ldev *media_ldev)
{
}

void sl_media_data_jack_cable_temp_monitor_stop(struct sl_media_ldev *media_ldev)
{
}

void sl_media_data_jack_work_init(struct sl_media_jack *media_jack)
{
}
