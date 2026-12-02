// SPDX-License-Identifier: GPL-2.0
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#include <linux/bitmap.h>
#include <linux/bitops.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/string.h>

#include "sl_asic.h"
#include "sl_log.h"
#include "sl_test_data.h"
#include "sl_test_data_fec.h"
#include "sl_test_data_media.h"
#include "media/sl_media_jack.h"

#define LOG_BLOCK SL_LOG_BLOCK
#define LOG_NAME  SL_LOG_TEST_LOG_NAME

struct sl_test_data_ldev_features {
	spinlock_t lock; /* Protects the link device feature bitmap. */
	DECLARE_BITMAP(bits, SL_TEST_LDEV_FEATURE_COUNT);
};

struct sl_test_data_lgrp_features {
	spinlock_t lock; /* Protects the link group feature bitmap. */
	DECLARE_BITMAP(bits, SL_TEST_LGRP_FEATURE_COUNT);
};

struct sl_test_data_link_features {
	spinlock_t lock; /* Protects the link feature bitmap. */
	DECLARE_BITMAP(bits, SL_TEST_LINK_FEATURE_COUNT);
};

struct sl_test_data_media_features {
	spinlock_t lock; /* Protects the media feature bitmap. */
	DECLARE_BITMAP(bits, SL_TEST_MEDIA_FEATURE_COUNT);
};

static struct sl_test_data_ldev_features  sl_test_data_ldev_features[SL_ASIC_MAX_LDEVS];
static struct sl_test_data_lgrp_features  sl_test_data_lgrp_features[SL_ASIC_MAX_LDEVS][SL_ASIC_MAX_LGRPS];
static struct sl_test_data_link_features  sl_test_data_link_features[SL_ASIC_MAX_LDEVS][SL_ASIC_MAX_LGRPS][SL_ASIC_MAX_LINKS];
static struct sl_test_data_media_features sl_test_data_media_features[SL_ASIC_MAX_LDEVS][SL_MEDIA_MAX_JACK_NUM];

int sl_test_data_ldev_feature_set(u8 ldev_num, const unsigned long *options)
{
	struct sl_test_data_ldev_features *ldev_features;

	ldev_features = &sl_test_data_ldev_features[ldev_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data ldev feature set (ldev_num = %u)", ldev_num);

	spin_lock(&ldev_features->lock);
	bitmap_copy(ldev_features->bits, options, SL_TEST_LDEV_FEATURE_COUNT);
	spin_unlock(&ldev_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data ldev feature set (options = 0x%*pb)",
		   SL_TEST_LDEV_FEATURE_COUNT, options);
	return 0;
}

int sl_test_data_lgrp_feature_set(u8 ldev_num, u8 lgrp_num, const unsigned long *options)
{
	struct sl_test_data_lgrp_features *lgrp_features;

	lgrp_features = &sl_test_data_lgrp_features[ldev_num][lgrp_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data lgrp feature set (ldev_num = %u, lgrp_num = %u)", ldev_num, lgrp_num);

	spin_lock(&lgrp_features->lock);
	bitmap_copy(lgrp_features->bits, options, SL_TEST_LGRP_FEATURE_COUNT);
	spin_unlock(&lgrp_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data lgrp feature set (options = 0x%*pb)",
		   SL_TEST_LGRP_FEATURE_COUNT, options);
	return 0;
}

int sl_test_data_media_feature_set(u8 ldev_num, u8 jack_num, const unsigned long *options)
{
	struct sl_test_data_media_features *media_features;

	media_features = &sl_test_data_media_features[ldev_num][jack_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data media feature set (ldev_num = %u, jack_num = %u)", ldev_num, jack_num);

	spin_lock(&media_features->lock);
	bitmap_copy(media_features->bits, options, SL_TEST_MEDIA_FEATURE_COUNT);
	spin_unlock(&media_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data media feature set (options = 0x%*pb)",
		   SL_TEST_MEDIA_FEATURE_COUNT, options);
	return 0;
}

int sl_test_data_link_feature_set(u8 ldev_num, u8 lgrp_num, u8 link_num,
				  const unsigned long *options)
{
	struct sl_test_data_link_features *link_features;

	link_features = &sl_test_data_link_features[ldev_num][lgrp_num][link_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data link feature set (ldev_num = %u, lgrp_num = %u, link_num = %u)",
		   ldev_num, lgrp_num, link_num);

	spin_lock(&link_features->lock);
	bitmap_copy(link_features->bits, options, SL_TEST_LINK_FEATURE_COUNT);
	spin_unlock(&link_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data link feature set (options = 0x%*pb)",
		   SL_TEST_LINK_FEATURE_COUNT, options);
	return 0;
}

bool sl_test_data_ldev_is_feature_enabled(u8 ldev_num, unsigned int feature)
{
	struct sl_test_data_ldev_features *ldev_features;
	bool enabled;

	ldev_features = &sl_test_data_ldev_features[ldev_num];

	spin_lock(&ldev_features->lock);
	enabled = test_bit(feature, ldev_features->bits);
	spin_unlock(&ldev_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data ldev is feature enabled (feature = %u, enabled = %u)",
		   feature, enabled);

	return enabled;
}

bool sl_test_data_lgrp_is_feature_enabled(u8 ldev_num, u8 lgrp_num, unsigned int feature)
{
	struct sl_test_data_lgrp_features *lgrp_features;
	bool enabled;

	lgrp_features = &sl_test_data_lgrp_features[ldev_num][lgrp_num];

	spin_lock(&lgrp_features->lock);
	enabled = test_bit(feature, lgrp_features->bits);
	spin_unlock(&lgrp_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data lgrp is feature enabled (feature = %u, enabled = %u)",
		   feature, enabled);

	return enabled;
}

bool sl_test_data_media_is_feature_enabled(u8 ldev_num, u8 jack_num, unsigned int feature)
{
	struct sl_test_data_media_features *media_features;
	bool enabled;

	media_features = &sl_test_data_media_features[ldev_num][jack_num];

	spin_lock(&media_features->lock);
	enabled = test_bit(feature, media_features->bits);
	spin_unlock(&media_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data media is feature enabled (feature = %u, enabled = %u)",
		   feature, enabled);

	return enabled;
}

bool sl_test_data_link_is_feature_enabled(u8 ldev_num, u8 lgrp_num, u8 link_num, unsigned int feature)
{
	struct sl_test_data_link_features *link_features;
	bool enabled;

	link_features = &sl_test_data_link_features[ldev_num][lgrp_num][link_num];

	spin_lock(&link_features->lock);
	enabled = test_bit(feature, link_features->bits);
	spin_unlock(&link_features->lock);

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data link is feature enabled (feature = %u, enabled = %u)",
		   feature, enabled);

	return enabled;
}

void sl_test_data_ldev_reset(u8 ldev_num)
{
	struct sl_test_data_ldev_features *ldev_features;

	ldev_features = &sl_test_data_ldev_features[ldev_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data ldev reset (ldev_num = %u)", ldev_num);

	spin_lock(&ldev_features->lock);
	bitmap_zero(ldev_features->bits, SL_TEST_LDEV_FEATURE_COUNT);
	spin_unlock(&ldev_features->lock);
}

void sl_test_data_lgrp_reset(u8 ldev_num, u8 lgrp_num)
{
	struct sl_test_data_lgrp_features *lgrp_features;

	lgrp_features = &sl_test_data_lgrp_features[ldev_num][lgrp_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data lgrp reset (ldev_num = %u, lgrp_num = %u)", ldev_num, lgrp_num);

	spin_lock(&lgrp_features->lock);
	bitmap_zero(lgrp_features->bits, SL_TEST_LGRP_FEATURE_COUNT);
	spin_unlock(&lgrp_features->lock);
}

void sl_test_data_media_reset(u8 ldev_num, u8 jack_num)
{
	struct sl_test_data_media_features *media_features;

	media_features = &sl_test_data_media_features[ldev_num][jack_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data media reset (ldev_num = %u, jack_num = %u)", ldev_num, jack_num);

	spin_lock(&media_features->lock);
	bitmap_zero(media_features->bits, SL_TEST_MEDIA_FEATURE_COUNT);
	spin_unlock(&media_features->lock);

	sl_test_data_media_jack_reset(ldev_num, jack_num);
}

void sl_test_data_link_reset(u8 ldev_num, u8 lgrp_num, u8 link_num)
{
	struct sl_test_data_link_features *link_features;

	link_features = &sl_test_data_link_features[ldev_num][lgrp_num][link_num];

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME,
		   "data link reset (ldev_num = %u, lgrp_num = %u, link_num = %u)",
		   ldev_num, lgrp_num, link_num);

	spin_lock(&link_features->lock);
	bitmap_zero(link_features->bits, SL_TEST_LINK_FEATURE_COUNT);
	spin_unlock(&link_features->lock);
}

void sl_test_data_init(void)
{
	int jack_num;
	int ldev_num;
	int lgrp_num;
	int link_num;

	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data init");

	memset(sl_test_data_ldev_features,  0, sizeof(sl_test_data_ldev_features));
	memset(sl_test_data_lgrp_features,  0, sizeof(sl_test_data_lgrp_features));
	memset(sl_test_data_link_features,  0, sizeof(sl_test_data_link_features));
	memset(sl_test_data_media_features, 0, sizeof(sl_test_data_media_features));

	for (ldev_num = 0; ldev_num < SL_ASIC_MAX_LDEVS; ldev_num++) {
		spin_lock_init(&sl_test_data_ldev_features[ldev_num].lock);

		for (lgrp_num = 0; lgrp_num < SL_ASIC_MAX_LGRPS; lgrp_num++) {
			spin_lock_init(&sl_test_data_lgrp_features[ldev_num][lgrp_num].lock);

			for (link_num = 0; link_num < SL_ASIC_MAX_LINKS; link_num++)
				spin_lock_init(&sl_test_data_link_features[ldev_num][lgrp_num][link_num].lock);
		}

		for (jack_num = 0; jack_num < SL_MEDIA_MAX_JACK_NUM; jack_num++)
			spin_lock_init(&sl_test_data_media_features[ldev_num][jack_num].lock);
	}

	sl_test_data_media_init();
	sl_test_data_fec_init();
}

void sl_test_data_exit(void)
{
	sl_log_dbg(NULL, LOG_BLOCK, LOG_NAME, "data exit");

	sl_test_data_fec_exit();
}
