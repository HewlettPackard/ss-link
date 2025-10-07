// SPDX-License-Identifier: GPL-2.0
/* Copyright 2025 Hewlett Packard Enterprise Development LP */

#include <linux/delay.h>

#include "sl_asic.h"

#include "base/sl_media_log.h"

#include "sl_media_io.h"
#include "sl_media_jack.h"
#include "data/sl_media_data_jack.h"
#include "sl_core_link.h"

#define LOG_NAME SL_MEDIA_DATA_JACK_LOG_NAME

int sl_media_data_jack_fake_media_attr_set(struct sl_media_jack *media_jack,
					   struct sl_media_lgrp_cable_info *cable_info,
					   struct sl_media_attr *fake_media_attr)
{
	return 0;
}

void sl_media_data_jack_fake_media_attr_clr(struct sl_media_jack *media_jack,
					    struct sl_media_lgrp_cable_info *cable_info)
{
}
