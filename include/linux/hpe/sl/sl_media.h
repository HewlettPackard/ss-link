/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2021-2026 Hewlett Packard Enterprise Development LP */

#ifndef _LINUX_SL_MEDIA_H_
#define _LINUX_SL_MEDIA_H_

#include <linux/bitops.h>

struct sl_lgrp;

#define SL_MEDIA_FURCATION_UNKNOWN 0
#define SL_MEDIA_FURCATION_X1      0x1 /* Unfurcated   */
#define SL_MEDIA_FURCATION_X2      0x3 /* Bifurcated   */
#define SL_MEDIA_FURCATION_X4      0xF /* Quadfurcated */

#define SL_MEDIA_TYPE_HEADSHELL     BIT(0)
#define SL_MEDIA_TYPE_BACKPLANE     BIT(1)
#define SL_MEDIA_TYPE_ELECTRICAL    BIT(8)
#define SL_MEDIA_TYPE_OPTICAL       BIT(9)
#define SL_MEDIA_TYPE_PASSIVE       BIT(16)
#define SL_MEDIA_TYPE_ACTIVE        BIT(17)
#define SL_MEDIA_TYPE_TRANSCEIVER   BIT(18)
#define SL_MEDIA_TYPE_ANALOG        BIT(24)
#define SL_MEDIA_TYPE_DIGITAL       BIT(25)
#define SL_MEDIA_SIGNAL_RETIME      BIT(26)
#define SL_MEDIA_SIGNAL_REDRIVE     BIT(27)
#define SL_MEDIA_TYPE_LOOPBACK      BIT(28)
#define SL_MEDIA_TYPE_UNSUPPORTED   BIT(29)
#define SL_MEDIA_TYPE_UNKNOWN       BIT(30)

#define SL_MEDIA_TYPE_AOC		(SL_MEDIA_TYPE_HEADSHELL   | \
					 SL_MEDIA_TYPE_OPTICAL     | \
					 SL_MEDIA_TYPE_ACTIVE)
/* POC consists of two active transceivers connected by a passive optical cable */
#define SL_MEDIA_TYPE_POC		(SL_MEDIA_TYPE_HEADSHELL   | \
					 SL_MEDIA_TYPE_OPTICAL     | \
					 SL_MEDIA_TYPE_TRANSCEIVER | \
					 SL_MEDIA_TYPE_ACTIVE)
/* PEC is same type as DAC */
#define SL_MEDIA_TYPE_PEC		(SL_MEDIA_TYPE_HEADSHELL   | \
					 SL_MEDIA_TYPE_ELECTRICAL  | \
					 SL_MEDIA_TYPE_PASSIVE)
#define SL_MEDIA_TYPE_AEC		(SL_MEDIA_TYPE_HEADSHELL   | \
					 SL_MEDIA_TYPE_ELECTRICAL  | \
					 SL_MEDIA_TYPE_ACTIVE      | \
					 SL_MEDIA_SIGNAL_RETIME)
#define SL_MEDIA_TYPE_ACC		(SL_MEDIA_TYPE_HEADSHELL   | \
					 SL_MEDIA_TYPE_ELECTRICAL  | \
					 SL_MEDIA_TYPE_ACTIVE      | \
					 SL_MEDIA_SIGNAL_REDRIVE)
#define SL_MEDIA_TYPE_BKP		(SL_MEDIA_TYPE_BACKPLANE   | \
					 SL_MEDIA_TYPE_ELECTRICAL  | \
					 SL_MEDIA_TYPE_PASSIVE)

enum sl_media_vendor {
	SL_MEDIA_VENDOR_TE           = 1,
	SL_MEDIA_VENDOR_HISENSE,
	SL_MEDIA_VENDOR_LEONI,
	SL_MEDIA_VENDOR_FINISAR,
	SL_MEDIA_VENDOR_BIZLINK,
	SL_MEDIA_VENDOR_MOLEX,
	SL_MEDIA_VENDOR_HPE,
	SL_MEDIA_VENDOR_CLOUD_LIGHT,
	SL_MEDIA_VENDOR_MULTILANE,
	SL_MEDIA_VENDOR_AMPHENOL,
	SL_MEDIA_VENDOR_LIGENT,
	SL_MEDIA_VENDOR_UNKNOWN,
};

enum sl_media_shape {
	SL_MEDIA_SHAPE_STRAIGHT    = 1,
	SL_MEDIA_SHAPE_SPLITTER,
	SL_MEDIA_SHAPE_BIFURCATED,
	SL_MEDIA_SHAPE_UNKNOWN,
};

#define SL_MEDIA_CABLE_END_DD      0x41
#define SL_MEDIA_CABLE_END_END1    0x42
#define SL_MEDIA_CABLE_END_END2    0x43

#define SL_MEDIA_SPEEDS_SUPPORT_CK_400G  BIT(0)
#define SL_MEDIA_SPEEDS_SUPPORT_CK_200G  BIT(1)
#define SL_MEDIA_SPEEDS_SUPPORT_CK_100G  BIT(2)
#define SL_MEDIA_SPEEDS_SUPPORT_BS_200G  BIT(3)
#define SL_MEDIA_SPEEDS_SUPPORT_BJ_100G  BIT(4)
#define SL_MEDIA_SPEEDS_SUPPORT_CD_100G  BIT(5)
#define SL_MEDIA_SPEEDS_SUPPORT_CD_50G   BIT(6)
#define SL_MEDIA_SPEEDS_SUPPORT_DJ_800G  BIT(7)
#define SL_MEDIA_SPEEDS_SUPPORT_DJ_400G  BIT(8)
#define SL_MEDIA_SPEEDS_SUPPORT_DJ_200G  BIT(9)

#define SL_MEDIA_INFO_AUTONEG                BIT(0)
#define SL_MEDIA_INFO_FAKE                   BIT(1)
#define SL_MEDIA_INFO_RESETTABLE             BIT(2)
#define SL_MEDIA_INFO_LINKTRAIN              BIT(3)
#define SL_MEDIA_INFO_SUPPORTED_SS200_CABLE  BIT(4)

enum sl_media_error_bit {
	SL_MEDIA_ERROR_CABLE_UNSUPPORTED_BIT = 0,
	SL_MEDIA_ERROR_CABLE_FORMAT_UNSUPPORTED_BIT,
	SL_MEDIA_ERROR_CABLE_FW_UNSUPPORTED_BIT,
	SL_MEDIA_ERROR_CABLE_HEADSHELL_FAULT_BIT,
	SL_MEDIA_ERROR_TEMP_DOWN_LIMIT_DEFAULT_BIT,
	SL_MEDIA_ERROR_TEMP_WARN_LIMIT_DEFAULT_BIT,

	SL_MEDIA_ERROR_TRYABLE_BIT                  = 31,
};

#define SL_MEDIA_ERROR_CABLE_UNSUPPORTED        BIT(SL_MEDIA_ERROR_CABLE_UNSUPPORTED_BIT)
#define SL_MEDIA_ERROR_CABLE_FORMAT_UNSUPPORTED BIT(SL_MEDIA_ERROR_CABLE_FORMAT_UNSUPPORTED_BIT)
#define SL_MEDIA_ERROR_CABLE_FW_UNSUPPORTED     BIT(SL_MEDIA_ERROR_CABLE_FW_UNSUPPORTED_BIT)
#define SL_MEDIA_ERROR_CABLE_HEADSHELL_FAULT    BIT(SL_MEDIA_ERROR_CABLE_HEADSHELL_FAULT_BIT)
#define SL_MEDIA_ERROR_TEMP_DOWN_LIMIT_DEFAULT  BIT(SL_MEDIA_ERROR_TEMP_DOWN_LIMIT_DEFAULT_BIT)
#define SL_MEDIA_ERROR_TEMP_WARN_LIMIT_DEFAULT  BIT(SL_MEDIA_ERROR_TEMP_WARN_LIMIT_DEFAULT_BIT)
#define SL_MEDIA_ERROR_TRYABLE                  BIT(SL_MEDIA_ERROR_TRYABLE_BIT)

#define SL_MEDIA_QSFP_DENSITY_SINGLE   1
#define SL_MEDIA_QSFP_DENSITY_DOUBLE   2
#define SL_MEDIA_QSFP_DENSITY_EXTENDED 3
#define SL_MEDIA_QSFP_DENSITY_UNKNOWN  4

#define SL_MEDIA_JACK_TYPE_BACKPLANE   1
#define SL_MEDIA_JACK_TYPE_SFP         2
#define SL_MEDIA_JACK_TYPE_QSFP        3
#define SL_MEDIA_JACK_TYPE_OSFP        4
#define SL_MEDIA_JACK_TYPE_UNKNOWN     5
#define SL_MEDIA_JACK_TYPE_UNSUPPORTED 6

#define SL_MEDIA_ADVERTISED_FLAGS_TX_LOS BIT(1)
#define SL_MEDIA_ADVERTISED_FLAGS_TX_LOL BIT(2)
#define SL_MEDIA_ADVERTISED_FLAGS_RX_LOS BIT(1)
#define SL_MEDIA_ADVERTISED_FLAGS_RX_LOL BIT(2)

enum sl_media_mgmt_if {
	SL_MEDIA_MGMT_IF_UNKNOWN = 0,
	SL_MEDIA_MGMT_IF_SFF8636, // FIXME: need to remove the number
	SL_MEDIA_MGMT_IF_CMIS,
};

struct sl_media_qsfp {
	u32 density;
};

#define SL_MEDIA_SERIAL_NUM_SIZE                 17
#define SL_MEDIA_HPE_PN_SIZE                     13
#define SL_MEDIA_CRAY_PN_SIZE                    12
#define SL_MEDIA_DATE_CODE_SIZE                  9
#define SL_MEDIA_FIRMWARE_VERSION_SIZE           2
#define SL_MEDIA_VENDOR_PN_SIZE                  18
#define SL_MEDIA_SUPPORTED_FLAGS_ADVERTISED_SIZE 2

#define SL_MEDIA_ATTR_MAGIC 0x6c6d6d61
#define SL_MEDIA_ATTR_VER   12
struct sl_media_attr {
	u32           magic;
	u32           ver;
	u32           size;

	u8            format;
	u8            version;
	u32           type;
	u32           vendor;
	char          vendor_pn_str[SL_MEDIA_VENDOR_PN_SIZE];
	u32           length_cm;
	unsigned long speeds_map;      /* Supported speeds on cable */
	u32           hpe_pn;          /* HPE part number */
	u32           shape;
	char          hpe_pn_str[SL_MEDIA_HPE_PN_SIZE];
	char          serial_num_str[SL_MEDIA_SERIAL_NUM_SIZE];
	char          date_code_str[SL_MEDIA_DATE_CODE_SIZE];
	u8            fw_ver[SL_MEDIA_FIRMWARE_VERSION_SIZE];
	u32           max_speed;
	u32           furcation;
	u32           jack_type;
	union {
		struct sl_media_qsfp qsfp;
	} jack_type_info;
	u8            supported_flags_advertised[SL_MEDIA_SUPPORTED_FLAGS_ADVERTISED_SIZE];
	u8            loopback_caps;
	u32           info;
	u32           errors;
};

struct sl_lgrp;

int sl_media_cable_insert(struct sl_lgrp *lgrp, u8 *eeprom_page0,
			  u8 *eeprom_page1, u32 flags);
int sl_media_cable_remove(struct sl_lgrp *lgrp);

int sl_media_fake_headshell_insert(struct sl_lgrp *lgrp,  struct sl_media_attr *media_attr);
int sl_media_fake_headshell_remove(struct sl_lgrp *lgrp);

int sl_media_headshell_temp_get(struct sl_lgrp *lgrp, u8 *temp);

const char *sl_media_furcation_str(u32 furcation);
const char *sl_media_state_str(u8 state);
const char *sl_media_cable_speed_state_str(u8 cable_shift_state);
const char *sl_media_mgmt_if_str(u8 format);
const char *sl_media_type_str(u32 type);
const char *sl_media_shape_str(u32 shape);
const char *sl_media_cable_end_str(u8 cable_end);
const char *sl_media_vendor_str(u32 vendor);
const char *sl_media_speed_str(u32 speed);
const char *sl_media_ber_str(u8 media_interface);
const char *sl_media_host_interface_str(u32 speed, u32 type);
const char *sl_media_info_str(u32 info);
const char *sl_media_opt_str(u32 option);
const char *sl_media_error_str(u32 error);
const char *sl_media_jack_type_str(u32 jack_type, u32 density);

#endif /* _LINUX_SL_MEDIA_H_ */
