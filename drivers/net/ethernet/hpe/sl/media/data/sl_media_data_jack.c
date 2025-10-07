// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#include <linux/types.h>
#include <linux/slab.h>
#include <linux/kernel.h>
#include <linux/atomic.h>

#include <linux/hpe/sl/sl_media.h>

#include "sl_asic.h"
#include "base/sl_media_log.h"
#include "base/sl_media_eeprom.h"
#include "sl_media_ldev.h"
#include "sl_media_lgrp.h"
#include "sl_media_jack.h"
#include "data/sl_media_data_jack.h"
#include "data/sl_media_data_ldev.h"
#include "sl_ctrl_lgrp_notif.h"
#include "data/sl_media_data_lgrp.h"
#include "sl_ctrl_lgrp.h"
#include "sl_core_link.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_link_priv.h"
#include "sl_ctrl_media_counters.h"

#if defined(SL_TEST)
#include "test/sl_test_data.h"
#endif

static struct sl_media_jack *media_jacks[SL_ASIC_MAX_LDEVS][SL_MEDIA_MAX_JACK_NUM];
static DEFINE_SPINLOCK(media_jacks_lock);

#define LOG_NAME SL_MEDIA_DATA_JACK_LOG_NAME

void sl_media_data_jack_del(u8 ldev_num, u8 jack_num)
{
	struct sl_media_jack *media_jack;

	media_jack = sl_media_data_jack_get(ldev_num, jack_num);
	if (!media_jack) {
		sl_media_log_dbg(NULL, LOG_NAME, "not found (jack_num = %u)", jack_num);
		return;
	}

	sl_ctrl_media_temp_state_counters_del(media_jack);
	sl_ctrl_media_cause_counters_del(media_jack);

	spin_lock(&media_jacks_lock);
	media_jacks[ldev_num][jack_num] = NULL;
	spin_unlock(&media_jacks_lock);

	sl_media_log_dbg(media_jack, LOG_NAME, "del (jack = 0x%p)", media_jack);

	kfree(media_jack);
}

int sl_media_data_jack_new(struct sl_media_ldev *media_ldev, u8 jack_num)
{
	struct sl_media_jack *media_jack;
	int                   rtn;

	media_jack = sl_media_data_jack_get(media_ldev->num, jack_num);
	if (media_jack) {
		sl_media_log_err(NULL, LOG_NAME, "jack already exists");
		return -EEXIST;
	}

	media_jack = kzalloc(sizeof(struct sl_media_jack), GFP_KERNEL);
	if (!media_jack)
		return -ENOMEM;

	media_jack->magic        = SL_MEDIA_JACK_MAGIC;
	media_jack->num	         = jack_num;
	media_jack->physical_num = 1;
	media_jack->cable_db_idx = SL_MEDIA_DB_IDX_NONE;

	rtn = sl_ctrl_media_cause_counters_init(media_jack);
	if (rtn) {
		sl_media_log_err(media_jack, LOG_NAME, "ctrl_media_cause_counters_init failed [%d]", rtn);
		goto out;
	}

	rtn = sl_ctrl_media_temp_state_counters_init(media_jack);
	if (rtn) {
		sl_media_log_err(media_jack, LOG_NAME, "ctrl_media_temp_state_counters_init failed [%d]", rtn);
		goto out_cause_counters;
	}

	spin_lock_init(&(media_jack->data_lock));
	spin_lock_init(&(media_jack->log_lock));

	media_jack->media_ldev = media_ldev;

	sl_media_data_jack_work_init(media_jack);

	media_jack->state                  = SL_MEDIA_JACK_CABLE_REMOVED;
	media_jack->lane_data.cache.cached = false;
	media_jack->lane_data.read_state   = SL_MEDIA_JACK_LANE_DATA_READ_STATE_IDLE;

	media_jack->temperature_value_c      = -1;
	media_jack->temperature_down_limit_c = -1;
	media_jack->temperature_warn_limit_c = -1;
	init_completion(&media_jack->lane_data.read_complete);

	sl_media_log_dbg(media_jack, LOG_NAME, "new (jack = 0x%p)", media_jack);

#if defined(SL_TEST)
	sl_test_data_media_reset(media_ldev->num, jack_num);
#endif

	spin_lock(&media_jacks_lock);
	media_jacks[media_ldev->num][jack_num] = media_jack;
	spin_unlock(&media_jacks_lock);

	return 0;

out_cause_counters:
	sl_ctrl_media_cause_counters_del(media_jack);
out:
	kfree(media_jack);
	return -ENOMEM;
}

struct sl_media_jack *sl_media_data_jack_get(u8 ldev_num, u8 jack_num)
{
	struct sl_media_jack *media_jack;

	spin_lock(&media_jacks_lock);
	media_jack = media_jacks[ldev_num][jack_num];
	spin_unlock(&media_jacks_lock);

	sl_media_log_dbg(media_jack, LOG_NAME, "get (jack = 0x%p)", media_jack);

	return media_jack;
}

void sl_media_data_cable_serdes_settings_clr(struct sl_media_jack *media_jack)
{
	sl_media_log_dbg(media_jack, LOG_NAME, "serdes settings clr");

	spin_lock(&media_jack->data_lock);
	memset(&(media_jack->serdes_settings), 0, sizeof(struct sl_media_serdes_settings));
	spin_unlock(&media_jack->data_lock);
}

void sl_media_data_jack_eeprom_clr(struct sl_media_jack *media_jack)
{
	sl_media_log_dbg(media_jack, LOG_NAME, "eeprom clr");

	spin_lock(&media_jack->data_lock);
	memset(media_jack->eeprom_page0, 0, SL_MEDIA_EEPROM_PAGE_SIZE);
	memset(media_jack->eeprom_page1, 0, SL_MEDIA_EEPROM_PAGE_SIZE);
	spin_unlock(&media_jack->data_lock);
}

int sl_media_data_jack_media_attr_set(struct sl_media_jack *media_jack,
				      struct sl_media_lgrp_cable_info *cable_info, struct sl_media_attr *media_attr)
{
	sl_media_log_dbg(media_jack, LOG_NAME,
			 "media attr set (format = %u %s, vendor = %d %s, type = 0x%X %s, "
			 "length_cm = %d, speeds_map = 0x%lX)",
			 media_attr->format, sl_media_mgmt_if_str(media_attr->format),
			 media_attr->vendor, sl_media_vendor_str(media_attr->vendor),
			 media_attr->type, sl_media_type_str(media_attr->type),
			 media_attr->length_cm, media_attr->speeds_map);

	spin_lock(&media_jack->data_lock);

	if (cable_info->real_cable_status == CABLE_MEDIA_ATTR_ADDED) {
		sl_media_log_warn_trace(media_jack, LOG_NAME, "media attr already set");
		cable_info->media_attr = *media_attr;
		spin_unlock(&media_jack->data_lock);
		return 0;
	}

	if (cable_info->fake_cable_status == CABLE_MEDIA_ATTR_ADDED) {
		cable_info->stashed_media_attr = *media_attr;
		cable_info->real_cable_status  = CABLE_MEDIA_ATTR_STASHED;
	} else {
		cable_info->media_attr        = *media_attr;
		cable_info->real_cable_status = CABLE_MEDIA_ATTR_ADDED;
	}

	spin_unlock(&media_jack->data_lock);

	return 0;
}

void sl_media_data_jack_media_attr_clr(struct sl_media_jack *media_jack,
		struct sl_media_lgrp_cable_info *cable_info)
{
	struct sl_media_lgrp *media_lgrp;

	sl_media_log_dbg(media_jack, LOG_NAME, "media attr clr");

	media_lgrp = sl_media_data_lgrp_get(cable_info->ldev_num, cable_info->lgrp_num);
	spin_lock(&media_jack->data_lock);
	if (cable_info->real_cable_status == CABLE_MEDIA_ATTR_REMOVED) {
		spin_unlock(&media_jack->data_lock);
		sl_media_log_dbg(media_jack, LOG_NAME, "no media attr to clear");
		return;
	}

	if (cable_info->real_cable_status == CABLE_MEDIA_ATTR_ADDED)
		memset(&(cable_info->media_attr), 0, sizeof(struct sl_media_attr));

	cable_info->real_cable_status = CABLE_MEDIA_ATTR_REMOVED;
	spin_unlock(&media_jack->data_lock);

	if (media_lgrp) {
		/* Only send notification if both real and fake cables are removed */
		if (cable_info->fake_cable_status == CABLE_MEDIA_ATTR_REMOVED)
			sl_media_data_jack_cable_if_not_present_send(media_lgrp);
	}
}

void sl_media_data_jack_data_clr(struct sl_media_jack *media_jack)
{
	sl_media_log_dbg(media_jack, LOG_NAME, "jack data clr");

	spin_lock(&media_jack->data_lock);

	media_jack->temperature_value_c         = -1;
	media_jack->temperature_down_limit_c    = -1;
	media_jack->temperature_warn_limit_c    = -1;
	media_jack->is_cable_unsupported        = false;
	media_jack->is_cable_format_unsupported = false;
	media_jack->is_supported_ss200_cable    = false;

	spin_unlock(&media_jack->data_lock);
}

bool sl_media_data_jack_media_is_format_cmis(struct sl_media_jack *media_jack)
{
	return sl_media_eeprom_is_cmis(media_jack);
}

void sl_media_data_jack_cable_if_present_send(struct sl_media_lgrp *media_lgrp)
{
	int                      rtn;
	union sl_lgrp_notif_info info;

	sl_media_log_dbg(media_lgrp, LOG_NAME, "present send");

	spin_lock(&media_lgrp->media_jack->data_lock);
	if ((media_lgrp->cable_info->real_cable_status == CABLE_MEDIA_ATTR_ADDED) ||
		(media_lgrp->cable_info->fake_cable_status == CABLE_MEDIA_ATTR_ADDED)) {
		info.media_attr = media_lgrp->cable_info->media_attr;
		rtn = sl_ctrl_lgrp_notif_enqueue(sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num),
			SL_LGRP_NOTIF_NO_LINK, SL_LGRP_NOTIF_MEDIA_PRESENT, &info, 0);
		if (rtn)
			sl_media_log_warn_trace(media_lgrp, LOG_NAME,
				"present_send ctrl_lgrp_notif_enqueue failed [%d]", rtn);
	}
	spin_unlock(&media_lgrp->media_jack->data_lock);
}

void sl_media_data_jack_cable_if_not_present_send(struct sl_media_lgrp *media_lgrp)
{
	int rtn;

	sl_media_log_dbg(media_lgrp, LOG_NAME, "not present send");

	spin_lock(&media_lgrp->media_jack->data_lock);
	if (media_lgrp->cable_info->real_cable_status == CABLE_MEDIA_ATTR_REMOVED) {
		rtn = sl_ctrl_lgrp_notif_enqueue(sl_ctrl_lgrp_get(media_lgrp->media_ldev->num, media_lgrp->num),
			SL_LGRP_NOTIF_NO_LINK, SL_LGRP_NOTIF_MEDIA_NOT_PRESENT, NULL, 0);
		if (rtn)
			sl_media_log_warn_trace(media_lgrp, LOG_NAME,
				"not_present_send ctrl_lgrp_notif_enqueue failed [%d]", rtn);
	}
	spin_unlock(&media_lgrp->media_jack->data_lock);
}

void sl_media_data_jack_cable_temp_state_init(struct sl_media_jack *media_jack)
{
	spin_lock(&media_jack->data_lock);
	media_jack->temperature_prev_state = SL_MEDIA_JACK_TEMP_STATE_COLD;
	media_jack->temperature_state = SL_MEDIA_JACK_TEMP_STATE_COLD;
	SL_CTRL_MEDIA_TEMP_STATE_COUNTER_INC(media_jack, MEDIA_TEMP_STATE_COLD);
	spin_unlock(&media_jack->data_lock);

	sl_media_log_dbg(media_jack, LOG_NAME, "temperature state init (prev_state = %u, state = %u)",
			 media_jack->temperature_prev_state, media_jack->temperature_state);
}

void sl_media_data_jack_cable_temp_state_set(struct sl_media_jack *media_jack, u8 temperature_state)
{
	spin_lock(&media_jack->data_lock);
	media_jack->temperature_prev_state = media_jack->temperature_state;
	media_jack->temperature_state = temperature_state;
	spin_unlock(&media_jack->data_lock);

	sl_ctrl_media_temp_state_counter_inc(media_jack, temperature_state);

	sl_media_log_dbg(media_jack, LOG_NAME, "temperature state set (state = %u)", media_jack->temperature_state);
}

int sl_media_data_jack_cable_temp_state_get(struct sl_media_jack *media_jack, u8 *temperature_state)
{
	spin_lock(&media_jack->data_lock);
	*temperature_state = media_jack->temperature_state;
	spin_unlock(&media_jack->data_lock);

	sl_media_log_dbg(media_jack, LOG_NAME, "temperature state get (state = %u %s)",
			 *temperature_state, sl_media_temp_state_str(*temperature_state));

	return 0;
}

int  sl_media_data_jack_cable_temp_prev_state_get(struct sl_media_jack *media_jack, u8 *temperature_prev_state)
{
	spin_lock(&media_jack->data_lock);
	*temperature_prev_state = media_jack->temperature_prev_state;
	spin_unlock(&media_jack->data_lock);

	sl_media_log_dbg(media_jack, LOG_NAME, "temperature prev state get (state = %u %s)",
			 *temperature_prev_state, sl_media_temp_state_str(*temperature_prev_state));

	return 0;
}

void sl_media_data_jack_headshell_busy_set(struct sl_media_jack *media_jack, int value)
{
	atomic_set(&media_jack->is_headshell_busy, value);
}

bool sl_media_data_jack_is_headshell_busy(struct sl_media_jack *media_jack)
{
	return (atomic_read(&media_jack->is_headshell_busy) == SL_MEDIA_JACK_HEADSHELL_BUSY);
}

void sl_media_data_jack_last_cable_insert_set(struct sl_media_jack *media_jack, struct sl_media_attr *media_attr)
{
	struct sl_media_cable_insert_entry *cable_insert_entry;

	sl_media_log_dbg(media_jack, LOG_NAME, "cable insert set (jack = 0x%p)", media_jack);

	spin_lock(&media_jack->data_lock);
	media_jack->last_cable_insert_entry_num++;
	if (media_jack->last_cable_insert_entry_num >= SL_MEDIA_JACK_LAST_CABLE_INSERT_NUM_ENTRIES)
		media_jack->last_cable_insert_entry_num = 0;

	cable_insert_entry = &media_jack->last_cable_insert_entry[media_jack->last_cable_insert_entry_num];
	cable_insert_entry->timestamp = ktime_get_real_seconds();
	memcpy(&cable_insert_entry->cable, media_attr, sizeof(cable_insert_entry->cable));
	spin_unlock(&media_jack->data_lock);
}

int sl_media_data_jack_last_cable_insert_get(struct sl_media_jack *media_jack, u8 entry_num,
					     struct sl_media_cable_insert_entry *cable_insert_entry)
{
	u8 actual_entry_num;

	sl_media_log_dbg(media_jack, LOG_NAME, "last cable insert get (jack = 0x%p)", media_jack);

	spin_lock(&media_jack->data_lock);
	if (entry_num > media_jack->last_cable_insert_entry_num)
		actual_entry_num = SL_MEDIA_JACK_LAST_CABLE_INSERT_NUM_ENTRIES -
				   (entry_num - media_jack->last_cable_insert_entry_num);
	else
		actual_entry_num = media_jack->last_cable_insert_entry_num - entry_num;

	memcpy(cable_insert_entry, &media_jack->last_cable_insert_entry[actual_entry_num],
	       sizeof(*cable_insert_entry));
	spin_unlock(&media_jack->data_lock);

	return 0;
}
