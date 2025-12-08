/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CSR_H_
#define _SL_CSR_H_

#include "sl_platform.h"
#include "hw/sl_core_hw_io.h"

/* SS2 */
#include "ss2_port_pml.h"
#include "r2_csr_memorg.h"
#include "r2_counters_def.h"

/* SS3 */
#include "ss3_port_pml.h"
#include "r3_csr_memorg.h"
#include "r3_counters_def.h"

#define SS2_PORT_PML_CFG_PORT_GROUP \
	(SS2_PORT_PML_BASE(port) + SS2_PORT_PML_CFG_PORT_GROUP_OFFSET)
#define SS3_PORT_PML_CFG_PORT_GROUP \
	(SS3_PORT_PML_BASE(port) + SS3_PORT_PML_CFG_PORT_GROUP_OFFSET)

#define SL_CSR_PREFIX_SS2(_csr)          SS2_PORT_PML_##_csr
#define SL_CSR_SS2(_csr_name)            SL_CSR_PREFIX_SS2(_csr_name)
#define SL_CSR_NUM_SS2(_csr_name, _num)  SL_CSR_PREFIX_SS2(_csr_name)(_num)
#define SL_CSR_SET_SS2(_csr_name, _val)  SL_CSR_PREFIX_SS2(_csr_name##_SET)(_val)

#define SL_CSR_PREFIX_SS3(_csr)          SS3_PORT_PML_##_csr
#define SL_CSR_SS3(_csr_name)            SL_CSR_PREFIX_SS3(_csr_name)
#define SL_CSR_NUM_SS3(_csr_name, _num)  SL_CSR_PREFIX_SS3(_csr_name)(_num)
#define SL_CSR_SET_SS3(_csr_name, _val)  SL_CSR_PREFIX_SS3(_csr_name##_SET)(_val)

#define SL_CSR_UPDATE(_ldev, _csr_data, _csr_field_name, _new_val)                                   \
	do {                                                                                         \
		typeof(_ldev)     ldev     = _ldev;                                                  \
		typeof(_new_val)  new_val  = _new_val;                                               \
		typeof(_csr_data) csr_data = _csr_data;                                              \
												     \
		if (SL_PLATFORM_IS_SS2(ldev))                                                        \
			*(csr_data) = SS2_PORT_PML_##_csr_field_name##_UPDATE(*(csr_data), new_val); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                                   \
			*(csr_data) = SS3_PORT_PML_##_csr_field_name##_UPDATE(*(csr_data), new_val); \
	} while (0)

#define SL_CSR_GET(_ldev, _val, _csr_name, _csr_data)                      \
	do {                                                               \
		typeof(_ldev)     ldev     = _ldev;                        \
		typeof(_csr_data) csr_data = _csr_data;                    \
		typeof(_val)      val      = _val;                         \
									   \
		if (SL_PLATFORM_IS_SS2(ldev))                              \
			*(val) = SS2_PORT_PML_##_csr_name##_GET(csr_data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                         \
			*(val) = SS3_PORT_PML_##_csr_name##_GET(csr_data); \
	} while (0)

/* READ */

#define SL_CSR_READ_LINK(_ldev, _link, _csr_name, _data)                      \
	do {                                                                  \
		typeof(_ldev) ldev = _ldev;                                   \
		typeof(_link) link = _link;                                   \
		typeof(_data) data = _data;                                   \
									      \
		if (SL_PLATFORM_IS_SS2(ldev))                                 \
			sl_core_read64(link, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                            \
			sl_core_read64(link, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_READ_LINK_OFFSET(_ldev, _link, _csr_name, _offset, _data)               \
	do {                                                                           \
		typeof(_ldev)   ldev   = _ldev;                                        \
		typeof(_link)   link   = _link;                                        \
		typeof(_offset) offset = _offset;                                      \
		typeof(_data)   data   = _data;                                        \
										       \
		if (SL_PLATFORM_IS_SS2(ldev))                                          \
			sl_core_read64(link, SS2_PORT_PML_##_csr_name + offset, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                     \
			sl_core_read64(link, SS3_PORT_PML_##_csr_name + offset, data); \
	} while (0)

#define SL_CSR_READ_LINK_NUM(_ldev, _link, _csr_name, _data)                             \
	do {                                                                             \
		typeof(_ldev) ldev = _ldev;                                              \
		typeof(_link) link = _link;                                              \
		typeof(_data) data = _data;                                              \
											 \
		if (SL_PLATFORM_IS_SS2(ldev))                                            \
			sl_core_read64(link, SS2_PORT_PML_##_csr_name(link->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                       \
			sl_core_read64(link, SS3_PORT_PML_##_csr_name(link->num), data); \
	} while (0)

#define SL_CSR_READ_LLR(_ldev, _llr, _csr_name, _data)                           \
	do {                                                                     \
		typeof(_ldev) ldev = _ldev;                                      \
		typeof(_llr)  llr  = _llr;                                       \
		typeof(_data) data = _data;                                      \
										 \
		if (SL_PLATFORM_IS_SS2(ldev))                                    \
			sl_core_llr_read64(llr, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                               \
			sl_core_llr_read64(llr, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_READ_LLR_OFFSET(_ldev, _llr, _csr_name, _offset, _data)                    \
	do {                                                                              \
		typeof(_ldev)   ldev   = _ldev;                                           \
		typeof(_llr)    llr    = _llr;                                            \
		typeof(_offset) offset = _offset;                                         \
		typeof(_data)   data   = _data;                                           \
											  \
		if (SL_PLATFORM_IS_SS2(ldev))                                             \
			sl_core_llr_read64(llr, SS2_PORT_PML_##_csr_name + offset, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                        \
			sl_core_llr_read64(llr, SS3_PORT_PML_##_csr_name + offset, data); \
	} while (0)

#define SL_CSR_READ_LLR_NUM(_ldev, _llr, _csr_name, _data)                                 \
	do {                                                                               \
		typeof(_ldev) ldev = _ldev;                                                \
		typeof(_llr)  llr  = _llr;                                                 \
		typeof(_data) data = _data;                                                \
											   \
		if (SL_PLATFORM_IS_SS2(ldev))                                              \
			sl_core_llr_read64(llr, SS2_PORT_PML_##_csr_name(llr->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                         \
			sl_core_llr_read64(llr, SS3_PORT_PML_##_csr_name(llr->num), data); \
	} while (0)

#define SL_CSR_READ_MAC(_ldev, _mac, _csr_name, _data)                           \
	do {                                                                     \
		typeof(_ldev) ldev = _ldev;                                      \
		typeof(_mac)  mac  = _mac;                                       \
		typeof(_data) data = _data;                                      \
										 \
		if (SL_PLATFORM_IS_SS2(ldev))                                    \
			sl_core_mac_read64(mac, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                               \
			sl_core_mac_read64(mac, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_READ_MAC_NUM(_ldev, _mac, _csr_name, _data)                                 \
	do {                                                                               \
		typeof(_ldev) ldev = _ldev;                                                \
		typeof(_mac)  mac  = _mac;                                                 \
		typeof(_data) data = _data;                                                \
											   \
		if (SL_PLATFORM_IS_SS2(ldev))                                              \
			sl_core_mac_read64(mac, SS2_PORT_PML_##_csr_name(mac->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                         \
			sl_core_mac_read64(mac, SS3_PORT_PML_##_csr_name(mac->num), data); \
	} while (0)

#define SL_CSR_READ_LGRP(_ldev, _lgrp, _csr_name, _data)                           \
	do {                                                                       \
		typeof(_ldev) ldev = _ldev;                                        \
		typeof(_lgrp) lgrp = _lgrp;                                        \
		typeof(_data) data = _data;                                        \
										   \
		if (SL_PLATFORM_IS_SS2(ldev))                                      \
			sl_core_lgrp_read64(lgrp, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                 \
			sl_core_lgrp_read64(lgrp, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_READ_LGRP_LANE_NUM(_ldev, _lgrp, _lane_num, _csr_name, _data)                 \
	do {                                                                                 \
		typeof(_ldev)     ldev     = _ldev;                                          \
		typeof(_lgrp)     lgrp     = _lgrp;                                          \
		typeof(_lane_num) lane_num = _lane_num;                                      \
		typeof(_data)     data     = _data;                                          \
											     \
		if (SL_PLATFORM_IS_SS2(ldev))                                                \
			sl_core_lgrp_read64(lgrp, SS2_PORT_PML_##_csr_name(lane_num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                           \
			sl_core_lgrp_read64(lgrp, SS3_PORT_PML_##_csr_name(lane_num), data); \
	} while (0)

/* WRITE */

#define SL_CSR_WRITE_LINK(_ldev, _link, _csr_name, _data)                      \
	do {                                                                   \
		typeof(_ldev) ldev = _ldev;                                    \
		typeof(_link) link = _link;                                    \
		typeof(_data) data = _data;                                    \
									       \
		if (SL_PLATFORM_IS_SS2(ldev))                                  \
			sl_core_write64(link, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                             \
			sl_core_write64(link, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_WRITE_LINK_OFFSET(_ldev, _link, _csr_name, _offset, _data)               \
	do {                                                                            \
		typeof(_ldev)   ldev   = _ldev;                                         \
		typeof(_link)   link   = _link;                                         \
		typeof(_offset) offset = _offset;                                       \
		typeof(_data)   data   = _data;                                         \
										        \
		if (SL_PLATFORM_IS_SS2(ldev))                                           \
			sl_core_write64(link, SS2_PORT_PML_##_csr_name + offset, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                      \
			sl_core_write64(link, SS3_PORT_PML_##_csr_name + offset, data); \
	} while (0)

#define SL_CSR_WRITE_LINK_NUM(_ldev, _link, _csr_name, _data)                             \
	do {                                                                              \
		typeof(_ldev) ldev = _ldev;                                               \
		typeof(_link) link = _link;                                               \
		typeof(_data) data = _data;                                               \
											  \
		if (SL_PLATFORM_IS_SS2(ldev))                                             \
			sl_core_write64(link, SS2_PORT_PML_##_csr_name(link->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                        \
			sl_core_write64(link, SS3_PORT_PML_##_csr_name(link->num), data); \
	} while (0)

#define SL_CSR_WRITE_LLR(_ldev, _llr, _csr_name, _data)                           \
	do {                                                                      \
		typeof(_ldev) ldev = _ldev;                                       \
		typeof(_llr)  llr  = _llr;                                        \
		typeof(_data) data = _data;                                       \
										  \
		if (SL_PLATFORM_IS_SS2(ldev))                                     \
			sl_core_llr_write64(llr, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                \
			sl_core_llr_write64(llr, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_WRITE_LLR_OFFSET(_ldev, _llr, _csr_name, _offset, _data)                    \
	do {                                                                               \
		typeof(_ldev)   ldev   = _ldev;                                            \
		typeof(_llr)    llr    = _llr;                                             \
		typeof(_offset) offset = _offset;                                          \
		typeof(_data)   data   = _data;                                            \
											   \
		if (SL_PLATFORM_IS_SS2(ldev))                                              \
			sl_core_llr_write64(llr, SS2_PORT_PML_##_csr_name + offset, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                         \
			sl_core_llr_write64(llr, SS3_PORT_PML_##_csr_name + offset, data); \
	} while (0)

#define SL_CSR_WRITE_LLR_NUM(_ldev, _llr, _csr_name, _data)                                 \
	do {                                                                                \
		typeof(_ldev) ldev = _ldev;                                                 \
		typeof(_llr)  llr  = _llr;                                                  \
		typeof(_data) data = _data;                                                 \
											    \
		if (SL_PLATFORM_IS_SS2(ldev))                                               \
			sl_core_llr_write64(llr, SS2_PORT_PML_##_csr_name(llr->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                          \
			sl_core_llr_write64(llr, SS3_PORT_PML_##_csr_name(llr->num), data); \
	} while (0)

#define SL_CSR_WRITE_MAC(_ldev, _mac, _csr_name, _data)                           \
	do {                                                                      \
		typeof(_ldev) ldev = _ldev;                                       \
		typeof(_mac)  mac  = _mac;                                        \
		typeof(_data) data = _data;                                       \
										  \
		if (SL_PLATFORM_IS_SS2(ldev))                                     \
			sl_core_mac_write64(mac, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                \
			sl_core_mac_write64(mac, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_WRITE_MAC_NUM(_ldev, _mac, _csr_name, _data)                                 \
	do {                                                                                \
		typeof(_ldev) ldev = _ldev;                                                 \
		typeof(_mac)  mac  = _mac;                                                  \
		typeof(_data) data = _data;                                                 \
											    \
		if (SL_PLATFORM_IS_SS2(ldev))                                               \
			sl_core_mac_write64(mac, SS2_PORT_PML_##_csr_name(mac->num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                          \
			sl_core_mac_write64(mac, SS3_PORT_PML_##_csr_name(mac->num), data); \
	} while (0)

#define SL_CSR_WRITE_LGRP(_ldev, _lgrp, _csr_name, _data)                           \
	do {                                                                        \
		typeof(_ldev) ldev = _ldev;                                         \
		typeof(_lgrp) lgrp = _lgrp;                                         \
		typeof(_data) data = _data;                                         \
										    \
		if (SL_PLATFORM_IS_SS2(ldev))                                       \
			sl_core_lgrp_write64(lgrp, SS2_PORT_PML_##_csr_name, data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                  \
			sl_core_lgrp_write64(lgrp, SS3_PORT_PML_##_csr_name, data); \
	} while (0)

#define SL_CSR_WRITE_LGRP_LANE_NUM(_ldev, _lgrp, _lane_num, _csr_name, _data)                 \
	do {                                                                                  \
		typeof(_ldev)     ldev     = _ldev;                                           \
		typeof(_lgrp)     lgrp     = _lgrp;                                           \
		typeof(_lane_num) lane_num = _lane_num;                                       \
		typeof(_data)     data     = _data;                                           \
											      \
		if (SL_PLATFORM_IS_SS2(ldev))                                                 \
			sl_core_lgrp_write64(lgrp, SS2_PORT_PML_##_csr_name(lane_num), data); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                            \
			sl_core_lgrp_write64(lgrp, SS3_PORT_PML_##_csr_name(lane_num), data); \
	} while (0)

/* FLUSH */

#define SL_CSR_FLUSH_LINK(_ldev, _link, _csr_name)                       \
	do {                                                             \
		typeof(_ldev) ldev = _ldev;                              \
		typeof(_link) link = _link;                              \
									 \
		if (SL_PLATFORM_IS_SS2(ldev))                            \
			sl_core_flush64(link, SS2_PORT_PML_##_csr_name); \
		else if (SL_PLATFORM_IS_SS3(ldev))                       \
			sl_core_flush64(link, SS3_PORT_PML_##_csr_name); \
	} while (0)

#define SL_CSR_FLUSH_LINK_NUM(_ldev, _link, _csr_name)                              \
	do {                                                                        \
		typeof(_ldev) ldev = _ldev;                                         \
		typeof(_link) link = _link;                                         \
										    \
		if (SL_PLATFORM_IS_SS2(ldev))                                       \
			sl_core_flush64(link, SS2_PORT_PML_##_csr_name(link->num)); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                  \
			sl_core_flush64(link, SS3_PORT_PML_##_csr_name(link->num)); \
	} while (0)

#define SL_CSR_FLUSH_LLR(_ldev, _llr, _csr_name)                            \
	do {                                                                \
		typeof(_ldev) ldev = _ldev;                                 \
		typeof(_llr)  llr  = _llr;                                  \
									    \
		if (SL_PLATFORM_IS_SS2(ldev))                               \
			sl_core_llr_flush64(llr, SS2_PORT_PML_##_csr_name); \
		else if (SL_PLATFORM_IS_SS3(ldev))                          \
			sl_core_llr_flush64(llr, SS3_PORT_PML_##_csr_name); \
	} while (0)

#define SL_CSR_FLUSH_LLR_NUM(_ldev, _llr, _csr_name)                                  \
	do {                                                                          \
		typeof(_ldev) ldev = _ldev;                                           \
		typeof(_llr)  llr  = _llr;                                            \
										      \
		if (SL_PLATFORM_IS_SS2(ldev))                                         \
			sl_core_llr_flush64(llr, SS2_PORT_PML_##_csr_name(llr->num)); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                    \
			sl_core_llr_flush64(llr, SS3_PORT_PML_##_csr_name(llr->num)); \
	} while (0)

#define SL_CSR_FLUSH_MAC(_ldev, _mac, _csr_name)                            \
	do {                                                                \
		typeof(_ldev) ldev = _ldev;                                 \
		typeof(_mac)  mac  = _mac;                                  \
									    \
		if (SL_PLATFORM_IS_SS2(ldev))                               \
			sl_core_mac_flush64(mac, SS2_PORT_PML_##_csr_name); \
		else if (SL_PLATFORM_IS_SS3(ldev))                          \
			sl_core_mac_flush64(mac, SS3_PORT_PML_##_csr_name); \
	} while (0)

#define SL_CSR_FLUSH_MAC_NUM(_ldev, _mac, _csr_name)                                  \
	do {                                                                          \
		typeof(_ldev) ldev = _ldev;                                           \
		typeof(_mac)  mac  = _mac;                                            \
										      \
		if (SL_PLATFORM_IS_SS2(ldev))                                         \
			sl_core_mac_flush64(mac, SS2_PORT_PML_##_csr_name(mac->num)); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                    \
			sl_core_mac_flush64(mac, SS3_PORT_PML_##_csr_name(mac->num)); \
	} while (0)

#define SL_CSR_FLUSH_LGRP(_ldev, _lgrp, _csr_name)                            \
	do {                                                                  \
		typeof(_ldev) ldev = _ldev;                                   \
		typeof(_lgrp) lgrp = _lgrp;                                   \
									      \
		if (SL_PLATFORM_IS_SS2(ldev))                                 \
			sl_core_lgrp_flush64(lgrp, SS2_PORT_PML_##_csr_name); \
		else if (SL_PLATFORM_IS_SS3(ldev))                            \
			sl_core_lgrp_flush64(lgrp, SS3_PORT_PML_##_csr_name); \
	} while (0)

#define SL_CSR_FLUSH_LGRP_LANE_NUM(_ldev, _lgrp, _lane_num, _csr_name)                  \
	do {                                                                            \
		typeof(_ldev)     ldev     = _ldev;                                     \
		typeof(_lgrp)     lgrp     = _lgrp;                                     \
		typeof(_lane_num) lane_num = _lane_num;                                 \
										        \
		if (SL_PLATFORM_IS_SS2(ldev))                                           \
			sl_core_lgrp_flush64(lgrp, SS2_PORT_PML_##_csr_name(lane_num)); \
		else if (SL_PLATFORM_IS_SS3(ldev))                                      \
			sl_core_lgrp_flush64(lgrp, SS3_PORT_PML_##_csr_name(lane_num)); \
	} while (0)

#endif /* _SL_CSR_H_ */
