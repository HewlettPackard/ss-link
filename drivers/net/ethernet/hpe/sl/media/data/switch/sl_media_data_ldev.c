// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/errno.h>

#include "sl_asic.h"
#include "base/sl_media_log.h"
#include "sl_media_ldev.h"
#include "sl_media_jack.h"
#include "data/sl_media_data_ldev.h"
#include "data/sl_media_data_lgrp.h"
#include "data/sl_media_data_jack.h"

#define LOG_NAME SL_MEDIA_DATA_LDEV_LOG_NAME

void sl_media_data_ldev_lgrp_del(u8 ldev_num)
{
	u8 lgrp_num;

	for (lgrp_num = 0; lgrp_num < SL_ASIC_MAX_LGRPS; ++lgrp_num)
		sl_media_data_lgrp_del(ldev_num, lgrp_num);
}

void sl_media_data_ldev_jack_del(u8 ldev_num)
{
	u8 jack_num;

	for (jack_num = 0; jack_num < SL_MEDIA_MAX_JACK_NUM; ++jack_num)
		sl_media_data_jack_del(ldev_num, jack_num);

	sl_media_data_jack_unregister_event_notifier();
}
