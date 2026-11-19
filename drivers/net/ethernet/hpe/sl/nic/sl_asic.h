/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_ASIC_H_
#define _SL_ASIC_H_

#if defined(SL_SS2) + defined(SL_SS3) != 1
#error "Must have SL_SS2 exclusive or SL_SS3 defined!"
#endif

#ifdef SL_SS2
#include "cassini_user_defs.h"
#include "cassini_csr_defaults.h"
#include "cassini_cntr_defs.h"
#define PLATFORM_ASIC   C_PLATFORM_ASIC
#define PLATFORM_NETSIM C_PLATFORM_NETSIM
#define PLATFORM_Z1     C_PLATFORM_Z1
#endif /* SL_SS2 */

#ifdef SL_SS3
#include "cassini3_user_defs.h"
#include "cassini3_csr_defaults.h"
#define PLATFORM_ASIC   C3_PLATFORM_ASIC
#define PLATFORM_NETSIM C3_PLATFORM_NETSIM
#define PLATFORM_Z1     C3_PLATFORM_Z1
#endif /* SL_SS3 */

#include "sl_asic_csrs.h"

#define SL_MAX_SERDES_LANES 4

#define SL_ASIC_MAX_LDEVS  16
#define SL_ASIC_MAX_LGRPS  1
#define SL_ASIC_MAX_LINKS  1
#define SL_ASIC_MAX_LANES  4
#define SL_ASIC_MAX_SERDES 1

#define SL_MEDIA_MAX_JACK_NUM          1
#define SL_MEDIA_MAX_LGRPS_PER_JACK    1
#define SL_MEDIA_LGRPS_PER_PORT        1
#define SL_MEDIA_LGRPS_DIVIDE_PER_PORT 0

#define SL_SERDES_NUM_MICROS    2
#define SL_SERDES_ACTIVE_MICROS (BIT(1) | BIT(0))
#define SL_SERDES_NUM_PLLS      1
#define SL_SERDES_NUM_LANES     4

#endif /* _SL_ASIC_H_ */
