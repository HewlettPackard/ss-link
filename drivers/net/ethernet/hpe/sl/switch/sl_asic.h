/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_ASIC_H_
#define _SL_ASIC_H_

#if defined(SL_SS2) + defined(SL_SS3) != 1
#error "Must have SL_SS2 exclusive or SL_SS3 defined!"
#endif

#ifdef SL_SS2
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "rosetta2_user_defs.h"
#pragma GCC diagnostic pop
#include "ss2_port_pml.h"
#include "r2_csr_memorg.h"
#include "r2_counters_def.h"

#define SS2_PORT_PML_CFG_PORT_GROUP \
	(SS2_PORT_PML_BASE(port) + SS2_PORT_PML_CFG_PORT_GROUP_OFFSET)
#endif /* SL_SS2 */

#ifdef SL_SS3
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "rosetta3_user_defs.h"
#pragma GCC diagnostic pop
#include "ss3_port_pml.h"
#include "r3_csr_memorg.h"
#include "r3_counters_def.h"

#define SS3_PORT_PML_CFG_PORT_GROUP \
	(SS3_PORT_PML_BASE(port) + SS3_PORT_PML_CFG_PORT_GROUP_OFFSET)
#endif /* SL_SS3 */

#define SL_MAX_SERDES_LANES 8

#define SL_ASIC_MAX_LDEVS  1
#define SL_ASIC_MAX_LGRPS  64
#define SL_ASIC_MAX_LINKS  4
#define SL_ASIC_MAX_LANES  4
#define SL_ASIC_MAX_SERDES 32

#define SL_MEDIA_MAX_JACK_NUM          32
#define SL_MEDIA_MAX_LGRPS_PER_JACK    32
#define SL_MEDIA_LGRPS_PER_PORT        2
#define SL_MEDIA_LGRPS_DIVIDE_PER_PORT (SL_MEDIA_LGRPS_PER_PORT >> 1)

#define SL_SERDES_NUM_MICROS    4
#define SL_SERDES_ACTIVE_MICROS (BIT(3) | BIT(2) | BIT(1) | BIT(0))
#define SL_SERDES_NUM_PLLS      1
#define SL_SERDES_NUM_LANES     8

#endif /* _SL_ASIC_H_ */
