/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023,2024,2025 Hewlett Packard Enterprise Development LP */

#ifndef _SL_ASIC_H_
#define _SL_ASIC_H_

// FIXME: all the CSR things will go in a central place

#include "ss2_port_pml.h"
#include "r2_csr_memorg.h"
#include "r2_counters_def.h"

/* Currently we don't use r2_cntr_descs_str */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "rosetta2_user_defs.h"
#pragma GCC diagnostic pop

#define SL_CSR_PREFIX(_csr) \
	SS2_PORT_PML_##_csr

#define SL_CSR(_csr_name) \
	SL_CSR_PREFIX(_csr_name)

#define SL_CSR_TYPE(_csr_type) \
	SL_CSR_PREFIX(_csr_type)

#define SL_CSR_LINK(_csr_name, _num) \
	SL_CSR_PREFIX(_csr_name)(_num)

#define SL_CSR_OFFSET(_csr_name, _offset) \
	SL_CSR_PREFIX(_csr_name##_OFFSET)(_offset)

#define SL_CSR_GET(_csr_name, _csr_data) \
	SL_CSR_PREFIX(_csr_name##_GET)(_csr_data)

#define SL_CSR_SET(_csr_name, _val) \
	SL_CSR_PREFIX(_csr_name##_SET)(_val)

#define SL_CSR_UPDATE(_csr_data, _csr_field_name, _new_val) \
	SL_CSR_PREFIX(_csr_field_name##_UPDATE)(_csr_data, _new_val)

#define SL_PF_PML_BASE(_lgrp_num) \
	R2_PF_PML_BASE(_lgrp_num)

#define SS2_PORT_BASE(port) SS2_PORT_PML_BASE(port)
// FIXME: temporary addition in anticipation of CSR changes
#define SL_PORT_PML_CFG_PORT_GROUP \
	(SS2_PORT_PML_BASE(port) + SS2_PORT_PML_CFG_PORT_GROUP_OFFSET)

// FIXME: leave everything below in this file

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

//FIXME: Remove when SS3 changes merged in SSHOTPFCMN-218
#define PLATFORM_NIC (SL_MAX_SERDES_LANES == 4)

#endif /* _SL_ASIC_H_ */
