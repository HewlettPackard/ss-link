/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_PLATFORM_H_
#define _SL_PLATFORM_H_

#include <linux/version.h>

/* SS2 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "rosetta2_user_defs.h"
#pragma GCC diagnostic pop

/* SS3 */
#include "rosetta3_user_defs.h"

#define SL_PLATFORM_IS_R2(_ldev) \
	((_ldev)->device_id == 0x0370)
#define SL_PLATFORM_IS_R3(_ldev) \
	((_ldev)->device_id == 0x041C)

#define SL_PLATFORM_IS_C2(_ldev) \
	((_ldev)->device_id == 0x0371)
#define SL_PLATFORM_IS_C3(_ldev) \
	((_ldev)->device_id == 0x0373)

#define SL_PLATFORM_IS_SS2(_ldev) ({                              \
	typeof(_ldev) __ldev = _ldev;                             \
								  \
	(SL_PLATFORM_IS_R2(__ldev) || SL_PLATFORM_IS_C2(__ldev)); \
})
#define SL_PLATFORM_IS_SS3(_ldev) ({                              \
	typeof(_ldev) (__ldev) = (_ldev);                         \
								  \
	(SL_PLATFORM_IS_R3(__ldev) || SL_PLATFORM_IS_C3(__ldev)); \
})

#define SL_PLATFORM_IS_HARDWARE(_ldev) \
	((_ldev)->platform == PLATFORM_ASIC)

#define SL_PLATFORM_IS_NETSIM(_ldev) \
	((_ldev)->platform == PLATFORM_NETSIM)

#define SL_PLATFORM_IS_EMULATOR(_ldev) \
	((_ldev)->platform == PLATFORM_Z1)

#define SL_PLATFORM_IS_NO_PCS(_ldev) \
	((_ldev)->is_no_pcs)

#endif /* _SL_PLATFORM_H_ */
