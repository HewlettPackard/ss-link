/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_TEST_FUNCS_H_
#define _SL_TEST_FUNCS_H_

#include <linux/types.h>

struct sl_media_jack;
struct sl_core_link;
struct sl_core_link_fec_cw_cntrs;

typedef int (*sl_media_cable_state_get_fn)(struct sl_media_jack *media_jack, u8 *state);
typedef int (*sl_core_fec_cw_cntrs_get_fn)(struct sl_core_link *core_link,
					   struct sl_core_link_fec_cw_cntrs *cw_cntrs);

#ifdef SL_TEST
#include "test/sl_test_data.h"
#include "test/sl_test_data_fec.h"
#include "test/sl_test_data_media.h"

#define SL_FUNC_SELECT(_enabled, _func, _test_func) \
	((_enabled) ? (_test_func) : (_func))
#else
#define SL_FUNC_SELECT(_enabled, _func, _test_func) \
	(_func)
#endif /* SL_TEST */

#define SL_LDEV_FUNC_SELECT(_ldev_num, _feature, _func, _test_func) \
	SL_FUNC_SELECT(sl_test_data_ldev_is_feature_enabled(         \
		(_ldev_num), (_feature)), (_func), (_test_func))

#define SL_LGRP_FUNC_SELECT(_ldev_num, _lgrp_num, _feature, _func, _test_func) \
	SL_FUNC_SELECT(sl_test_data_lgrp_is_feature_enabled(                   \
		(_ldev_num), (_lgrp_num), (_feature)), (_func), (_test_func))

#define SL_MEDIA_FUNC_SELECT(_ldev_num, _jack_num, _feature, _func, _test_func) \
	SL_FUNC_SELECT(sl_test_data_media_is_feature_enabled(                   \
		(_ldev_num), (_jack_num), (_feature)), (_func), (_test_func))

#define SL_LINK_FUNC_SELECT(_ldev_num, _lgrp_num, _link_num, _feature, _func, _test_func) \
	SL_FUNC_SELECT(sl_test_data_link_is_feature_enabled(                             \
		(_ldev_num), (_lgrp_num), (_link_num), (_feature)), (_func), (_test_func))

#endif /* _SL_TEST_FUNCS_H_ */
