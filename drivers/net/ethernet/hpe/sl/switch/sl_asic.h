/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_ASIC_H_
#define _SL_ASIC_H_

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
