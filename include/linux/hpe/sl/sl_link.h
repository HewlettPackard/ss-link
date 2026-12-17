/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023-2026 Hewlett Packard Enterprise Development LP */

#ifndef _LINUX_SL_LINK_H_
#define _LINUX_SL_LINK_H_

#include <linux/bitops.h>
#include <linux/kobject.h>
#include <linux/atomic.h>

struct sl_lgrp;
struct sl_link;

enum sl_link_state {
	SL_LINK_STATE_INVALID,
	SL_LINK_STATE_DOWN,
	SL_LINK_STATE_AN,
	SL_LINK_STATE_STARTING,
	SL_LINK_STATE_UP,
	SL_LINK_STATE_UP_DOWN_REQ,
	SL_LINK_STATE_STOPPING,
};

#define SL_LINK_CAPS_MAGIC 0x6D676774
#define SL_LINK_CAPS_VER   1
struct sl_link_caps {
	u32 magic;
	u32 ver;
	u32 size;

	u32 pause_map;
	u32 tech_map;
	u32 fec_map;
	u32 hpe_map;
};

#define SL_LINK_CONFIG_PAUSE_ASYM        BIT(1)
#define SL_LINK_CONFIG_PAUSE_SYM         BIT(0)

#define SL_LINK_CONFIG_PAUSE_MASK (SL_LINK_CONFIG_PAUSE_ASYM | \
				   SL_LINK_CONFIG_PAUSE_SYM)

#define SL_LINK_CONFIG_HPE_LINKTRAIN     BIT(18)  /* link train              */
#define SL_LINK_CONFIG_HPE_PRECODING     BIT(17)  /* precoding               */
#define SL_LINK_CONFIG_HPE_PCAL          BIT(16)  /* progressive calibration */
/* SWITCH versions */
#define SL_LINK_CONFIG_HPE_R3            BIT(10)
#define SL_LINK_CONFIG_HPE_R2            BIT(9)
#define SL_LINK_CONFIG_HPE_R1            BIT(8)
/* NIC versions */
#define SL_LINK_CONFIG_HPE_C3            BIT(6)
#define SL_LINK_CONFIG_HPE_C2            BIT(5)
#define SL_LINK_CONFIG_HPE_C1            BIT(4)
/* bit 3 used for credits */
/* bit 2 used for v1 */
/* bit 1 used for v1 */
#define SL_LINK_CONFIG_HPE_LLR           BIT(0)

#define SL_LINK_CONFIG_HPE_MASK (SL_LINK_CONFIG_HPE_LINKTRAIN | \
				 SL_LINK_CONFIG_HPE_PRECODING | \
				 SL_LINK_CONFIG_HPE_PCAL      | \
				 SL_LINK_CONFIG_HPE_R3        | \
				 SL_LINK_CONFIG_HPE_R2        | \
				 SL_LINK_CONFIG_HPE_R1        | \
				 SL_LINK_CONFIG_HPE_C3        | \
				 SL_LINK_CONFIG_HPE_C2        | \
				 SL_LINK_CONFIG_HPE_C1        | \
				 SL_LINK_CONFIG_HPE_LLR)

#define SL_LINK_CONFIG_MAGIC 0x6c6b6366
#define SL_LINK_CONFIG_VER   2
struct sl_link_config {
	u32 magic;
	u32 ver;
	u32 size;

	u32 link_up_timeout_ms;
	u32 link_up_tries_max;

	s32 fec_up_settle_wait_ms;
	s32 fec_up_check_wait_ms;
	s32 fec_up_ucw_limit;
	s32 fec_up_ccw_limit;

	u32 pml_rec_timeout_ms;
	u32 pml_rec_rate_limit_max_time_ms;
	u32 pml_rec_rate_limit_window_size_ms;

	u32 pause_map;
	u32 hpe_map;

	u32 options;
};

#define SL_LINK_CONFIG_OPT_AUTONEG_ENABLE            BIT(0) /* Autoneg                     */
#define SL_LINK_CONFIG_OPT_AUTONEG_CONTINUOUS_ENABLE BIT(1) /* Continuous autoneg attempts */
#define SL_LINK_CONFIG_OPT_ALD_ENABLE                BIT(4) /* Auto Lane Degrade           */
#define SL_LINK_CONFIG_OPT_LOS_LOL_UP_FAIL_HIDE      BIT(5) /* Hide los and lol reporting  */
#define SL_LINK_CONFIG_OPT_PML_REC_ENABLE            BIT(6) /* PML Recovery                */
/* BIT 30 Reserved */
/* BIT 31 Reserved */

#define SL_LINK_POLICY_MAGIC 0x6c6b706f
#define SL_LINK_POLICY_VER   2
struct sl_link_policy {
	u32 magic;
	u32 ver;
	u32 size;

	s32 fec_mon_ucw_down_limit;
	s32 fec_mon_ucw_warn_limit;
	s32 fec_mon_ccw_down_limit;
	s32 fec_mon_ccw_warn_limit;
	s32 fec_mon_period_ms;

	u32 options;
};

#define SL_LINK_ALD_INFO_MAGIC 0x0130bb03
#define SL_LINK_ALD_INFO_VER   2
struct sl_link_ald_info {
	u32  magic;
	u32  size;
	u32  ver;

	u16  tx_link_speed_gbps;
	u16  rx_link_speed_gbps;
	u8   tx_available_map;   /* Transmit lanes available after degrade */
	u8   rx_available_map;   /* Receive lanes available after degrade  */
};

#define SL_LINK_ALD_READY_INFO_MAGIC 0x414c4452 /* ALDR */
#define SL_LINK_ALD_READY_INFO_VER   1
struct sl_link_ald_ready_info {
	u32 magic;
	u32 size;
	u32 ver;

	u32 rx_fecl_health_good; /* RX FECL health good map read */
	u8  rx_pls_available;    /* RX physical lanes available map read */
	u8  lp_pls_available;    /* LP physical lanes available map read */
};

enum sl_link_pml_rec_counters {
	SL_LINK_PML_REC_ATTEMPTS,
	SL_LINK_PML_REC_SUCCESSES,
	// FIXME: the causes need to be named better
	SL_LINK_PML_REC_LINK_LOCAL_FAULT_CAUSE,
	SL_LINK_PML_REC_LINK_DOWN_CAUSE,
	SL_LINK_PML_REC_LINK_REMOTE_FAULT_CAUSE,
	SL_LINK_PML_REC_LINK_LOCAL_FAULT_FAILED_CAUSE,
	SL_LINK_PML_REC_LINK_DOWN_FAILED_CAUSE,
	SL_LINK_PML_REC_LINK_REMOTE_FAULT_FAILED_CAUSE,
	SL_LINK_PML_REC_RATE_LIMIT_EXCEEDED,

	SL_LINK_PML_REC_NUM_COUNTERS,
};

#define SL_LINK_PML_REC_MAGIC 0x013309a9
#define SL_LINK_PML_REC_VER   1
struct sl_link_pml_rec_info {
	u32      magic;
	u32      size;
	u32      ver;

	atomic_t pml_rec_counters[SL_LINK_PML_REC_NUM_COUNTERS];
};

#define SL_LINK_POLICY_OPT_KEEP_SERDES_UP            BIT(0) /* Keep serdes running when link is down                   */
#define SL_LINK_POLICY_OPT_USE_UNSUPPORTED_CABLE     BIT(1) /* Try to bring the link up even if cable is unsupported   */
#define SL_LINK_POLICY_OPT_IGNORE_MEDIA_ERROR        BIT(2) /* Try to bring the link up even if media has errors       */
#define SL_LINK_POLICY_OPT_USE_SUPPORTED_SS200_CABLE BIT(3) /* Bring the link up with supported SS200 cables           */
#define SL_LINK_POLICY_OPT_LINK_DOWN_REQ             BIT(4) /* Request link down from client                           */
/* BIT 30 Reserved */
/* BIT 31 Reserved */

#define SL_LINK_INFINITE_UP_TRIES ~0

enum sl_link_down_cause_bit {
	SL_LINK_DOWN_CAUSE_UCW_BIT = 0,
	SL_LINK_DOWN_CAUSE_LF_BIT,
	SL_LINK_DOWN_CAUSE_RF_BIT,
	SL_LINK_DOWN_CAUSE_DOWN_BIT,
	SL_LINK_DOWN_CAUSE_ALREADY_DOWN_BIT,
	SL_LINK_DOWN_CAUSE_UP_TRIES_BIT,
	SL_LINK_DOWN_CAUSE_AUTONEG_NOMATCH_BIT,
	SL_LINK_DOWN_CAUSE_AUTONEG_BIT,
	SL_LINK_DOWN_CAUSE_CONFIG_BIT,
	SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_INTR_ALD_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_TIMEOUT_BIT,
	SL_LINK_DOWN_CAUSE_CANCELED_BIT,
	SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE_BIT,
	SL_LINK_DOWN_CAUSE_COMMAND_BIT,
	SL_LINK_DOWN_CAUSE_DOWNSHIFT_BIT,
	SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX_BIT,
	SL_LINK_DOWN_CAUSE_UPSHIFT_BIT,
	SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG_BIT,
	SL_LINK_DOWN_CAUSE_PCS_FAULT_BIT,
	SL_LINK_DOWN_CAUSE_SERDES_PLL_BIT,
	SL_LINK_DOWN_CAUSE_SERDES_CONFIG_BIT,
	SL_LINK_DOWN_CAUSE_SERDES_SIGNAL_BIT,
	SL_LINK_DOWN_CAUSE_SERDES_QUALITY_BIT,
	SL_LINK_DOWN_CAUSE_NO_MEDIA_BIT,
	SL_LINK_DOWN_CAUSE_CCW_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_HOT_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_WARM_BIT,
	SL_LINK_DOWN_CAUSE_INTR_REGISTER_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_ERROR_BIT,
	SL_LINK_DOWN_CAUSE_UP_CANCELED_BIT,
	SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED_BIT,
	SL_LINK_DOWN_CAUSE_SS200_CABLE_BIT,
	SL_LINK_DOWN_CAUSE_TX_LOL_BIT,
	SL_LINK_DOWN_CAUSE_RX_LOL_BIT,
	SL_LINK_DOWN_CAUSE_TX_LOS_BIT,
	SL_LINK_DOWN_CAUSE_RX_LOS_BIT,
	SL_LINK_DOWN_CAUSE_FEC_CONFIG_BIT,
	SL_LINK_DOWN_CAUSE_LOOPBACK_IO_BIT,
	SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_BIT,
	SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_ON_BIT,
	SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_BIT,
	SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH_BIT,
	SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO_BIT,
	SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE_BIT,
	SL_LINK_DOWN_CAUSE_INVALID_STATE_BIT,
	SL_LINK_DOWN_CAUSE_ALD_ENABLE_BIT,
	SL_LINK_DOWN_CAUSE_ALD_RX_FAIL_BIT,
	SL_LINK_DOWN_CAUSE_ALD_TX_FAIL_BIT,

	SL_LINK_DOWN_RETRYABLE_BIT                         = 61,
	SL_LINK_DOWN_ORIGIN_ASYNC_BIT,
	SL_LINK_DOWN_ORIGIN_LINK_UP_BIT,
};

#define SL_LINK_DOWN_CAUSE_NONE                       0

#define SL_LINK_DOWN_CAUSE_UCW                        BIT(SL_LINK_DOWN_CAUSE_UCW_BIT)                        /* link up or fec mon UCW limit crossed       */
#define SL_LINK_DOWN_CAUSE_LF                         BIT(SL_LINK_DOWN_CAUSE_LF_BIT)                         /* link local fault                           */
#define SL_LINK_DOWN_CAUSE_RF                         BIT(SL_LINK_DOWN_CAUSE_RF_BIT)                         /* link remote fault                          */
#define SL_LINK_DOWN_CAUSE_DOWN                       BIT(SL_LINK_DOWN_CAUSE_DOWN_BIT)                       /* link down fault                            */
#define SL_LINK_DOWN_CAUSE_ALREADY_DOWN               BIT(SL_LINK_DOWN_CAUSE_ALREADY_DOWN_BIT)               /* link already down fault                    */
#define SL_LINK_DOWN_CAUSE_UP_TRIES                   BIT(SL_LINK_DOWN_CAUSE_UP_TRIES_BIT)                   /* link up tries exhausted                    */
#define SL_LINK_DOWN_CAUSE_AUTONEG_NOMATCH            BIT(SL_LINK_DOWN_CAUSE_AUTONEG_NOMATCH_BIT)            /* lp_caps autoneg no match                   */
#define SL_LINK_DOWN_CAUSE_AUTONEG                    BIT(SL_LINK_DOWN_CAUSE_AUTONEG_BIT)                    /* autoneg failure                            */
#define SL_LINK_DOWN_CAUSE_CONFIG                     BIT(SL_LINK_DOWN_CAUSE_CONFIG_BIT)                     /* link up bad config                         */
#define SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE             BIT(SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE_BIT)             /* link up intr up enable failure             */
#define SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE       BIT(SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE_BIT)       /* link up intr high serdes enable failure    */
#define SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE    BIT(SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE_BIT)    /* link up intr llr starved enable failure    */
#define SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE BIT(SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE_BIT) /* link up intr llr max starve enable failure */
#define SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE          BIT(SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE_BIT)          /* link up intr fault enable failure          */
#define SL_LINK_DOWN_CAUSE_INTR_ALD_ENABLE            BIT(SL_LINK_DOWN_CAUSE_INTR_ALD_ENABLE_BIT)            /* link up intr lane degrade enable failure   */
#define SL_LINK_DOWN_CAUSE_TIMEOUT                    BIT(SL_LINK_DOWN_CAUSE_TIMEOUT_BIT)                    /* link up timeout                            */
#define SL_LINK_DOWN_CAUSE_CANCELED                   BIT(SL_LINK_DOWN_CAUSE_CANCELED_BIT)                   /* link up cancelled                          */
#define SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE          BIT(SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE_BIT)          /* unsupported cable                          */
#define SL_LINK_DOWN_CAUSE_COMMAND                    BIT(SL_LINK_DOWN_CAUSE_COMMAND_BIT)                    /* client command                             */
#define SL_LINK_DOWN_CAUSE_DOWNSHIFT                  BIT(SL_LINK_DOWN_CAUSE_DOWNSHIFT_BIT)                  /* link up cable downshift failed             */
#define SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX             BIT(SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX_BIT)             /* LLR replay at max fault                    */
#define SL_LINK_DOWN_CAUSE_UPSHIFT                    BIT(SL_LINK_DOWN_CAUSE_UPSHIFT_BIT)                    /* link up cable upshift failed               */
#define SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG             BIT(SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG_BIT)             /* link up config after an failed             */
#define SL_LINK_DOWN_CAUSE_PCS_FAULT                  BIT(SL_LINK_DOWN_CAUSE_PCS_FAULT_BIT)                  /* link up PCS is not ok                      */
#define SL_LINK_DOWN_CAUSE_SERDES_PLL                 BIT(SL_LINK_DOWN_CAUSE_SERDES_PLL_BIT)                 /* link up serdes problems                    */
#define SL_LINK_DOWN_CAUSE_SERDES_CONFIG              BIT(SL_LINK_DOWN_CAUSE_SERDES_CONFIG_BIT)              /* link up serdes config problems             */
#define SL_LINK_DOWN_CAUSE_SERDES_SIGNAL              BIT(SL_LINK_DOWN_CAUSE_SERDES_SIGNAL_BIT)              /* link up serdes signal problems             */
#define SL_LINK_DOWN_CAUSE_SERDES_QUALITY             BIT(SL_LINK_DOWN_CAUSE_SERDES_QUALITY_BIT)             /* link up serdes quality problems            */
#define SL_LINK_DOWN_CAUSE_NO_MEDIA                   BIT(SL_LINK_DOWN_CAUSE_NO_MEDIA_BIT)                   /* no media present                           */
#define SL_LINK_DOWN_CAUSE_CCW                        BIT(SL_LINK_DOWN_CAUSE_CCW_BIT)                        /* link up or fec mon CCW limit crossed       */
#define SL_LINK_DOWN_CAUSE_MEDIA_HOT                  BIT(SL_LINK_DOWN_CAUSE_MEDIA_HOT_BIT)                  /* active cable hot                           */
#define SL_LINK_DOWN_CAUSE_MEDIA_WARM                 BIT(SL_LINK_DOWN_CAUSE_MEDIA_WARM_BIT)                 /* active cable warm                          */
#define SL_LINK_DOWN_CAUSE_INTR_REGISTER              BIT(SL_LINK_DOWN_CAUSE_INTR_REGISTER_BIT)              /* link up interrupt register failure         */
#define SL_LINK_DOWN_CAUSE_MEDIA_ERROR                BIT(SL_LINK_DOWN_CAUSE_MEDIA_ERROR_BIT)                /* media has errors                           */
#define SL_LINK_DOWN_CAUSE_UP_CANCELED                BIT(SL_LINK_DOWN_CAUSE_UP_CANCELED_BIT)                /* link up canceled, link down                */
#define SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED          BIT(SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED_BIT)          /* unsupported speed                          */
#define SL_LINK_DOWN_CAUSE_SS200_CABLE                BIT(SL_LINK_DOWN_CAUSE_SS200_CABLE_BIT)                /* SS200 cable                                */
#define SL_LINK_DOWN_CAUSE_TX_LOL                     BIT(SL_LINK_DOWN_CAUSE_TX_LOL_BIT)                     /* TX Loss of Lock                            */
#define SL_LINK_DOWN_CAUSE_RX_LOL                     BIT(SL_LINK_DOWN_CAUSE_RX_LOL_BIT)                     /* RX Loss of Lock                            */
#define SL_LINK_DOWN_CAUSE_TX_LOS                     BIT(SL_LINK_DOWN_CAUSE_TX_LOS_BIT)                     /* TX Loss of Signal                          */
#define SL_LINK_DOWN_CAUSE_RX_LOS                     BIT(SL_LINK_DOWN_CAUSE_RX_LOS_BIT)                     /* RX Loss of Signal                          */
#define SL_LINK_DOWN_CAUSE_FEC_CONFIG                 BIT(SL_LINK_DOWN_CAUSE_FEC_CONFIG_BIT)                 /* Invalid FEC configuration                  */
#define SL_LINK_DOWN_CAUSE_LOOPBACK_IO                BIT(SL_LINK_DOWN_CAUSE_LOOPBACK_IO_BIT)                /* IO error setting loopback in media         */
#define SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED       BIT(SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_BIT)       /* Loopback configuration not supported       */
#define SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_ON        BIT(SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_ON_BIT)        /* Forced down, partner in loopback           */
#define SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG            BIT(SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_BIT)            /* Invalid loopback configuration             */
#define SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH  BIT(SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH_BIT)  /* Partner loopback config mismatch           */
#define SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON          BIT(SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON_BIT)          /* Media in loopback link up impossible       */
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY      BIT(SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY_BIT)      /* Media cable not ready (low power)          */
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT          BIT(SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_BIT)          /* Media cable fault                          */
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION     BIT(SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION_BIT)     /* Media cable in power transition            */
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO             BIT(SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO_BIT)             /* Media cable IO error                       */
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE  BIT(SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE_BIT)  /* Media cable invalid state                  */
#define SL_LINK_DOWN_CAUSE_INVALID_STATE              BIT(SL_LINK_DOWN_CAUSE_INVALID_STATE_BIT)              /* invalid state                              */
#define SL_LINK_DOWN_CAUSE_ALD_ENABLE                 BIT(SL_LINK_DOWN_CAUSE_ALD_ENABLE_BIT)                 /* Lane degrade enable failure                */
#define SL_LINK_DOWN_CAUSE_ALD_RX_FAIL                BIT(SL_LINK_DOWN_CAUSE_ALD_RX_FAIL_BIT)                /* ALD RX failure                             */
#define SL_LINK_DOWN_CAUSE_ALD_TX_FAIL                BIT(SL_LINK_DOWN_CAUSE_ALD_TX_FAIL_BIT)                /* ALD TX failure                             */



#define SL_LINK_DOWN_RETRYABLE                        BIT(SL_LINK_DOWN_RETRYABLE_BIT)                        /* client retry possible */
#define SL_LINK_DOWN_ORIGIN_ASYNC                     BIT(SL_LINK_DOWN_ORIGIN_ASYNC_BIT)                     /* link down cause was asynchronous */
#define SL_LINK_DOWN_ORIGIN_LINK_UP                   BIT(SL_LINK_DOWN_ORIGIN_LINK_UP_BIT)                   /* link down before reaching up */

struct sl_link *sl_link_new(struct sl_lgrp *lgrp, u8 link_num, struct kobject *sysfs_parent);
int             sl_link_del(struct sl_link *link);

int sl_link_state_get(struct sl_link *link, u32 *state);

int sl_link_config_set(struct sl_link *link, struct sl_link_config *link_config);
int sl_link_policy_set(struct sl_link *link, struct sl_link_policy *link_policy);

int sl_link_an_lp_caps_get(struct sl_link *link, struct sl_link_caps *caps, u32 timeout_ms, u32 flags);
int sl_link_an_lp_caps_stop(struct sl_link *link);

int sl_link_up(struct sl_link *link);
int sl_link_down(struct sl_link *link);
int sl_link_reset(struct sl_link *link);

int sl_link_clocks_get(struct sl_link *link, u32 *up_count, s64 *up_time, s64 *total_time);

const char *sl_link_state_str(u32 state);
const char *sl_link_ald_state_str(u8 ald_state);
const char *sl_link_an_lp_caps_state_str(u32 lp_caps_state);
const char *sl_link_config_opt_str(u32 option);
const char *sl_link_policy_opt_str(u32 option);
int         sl_link_down_cause_map_str(u64 cause_map, char *cause_str, unsigned int cause_str_size);
int         sl_link_down_cause_map_with_info_str(u64 cause_map, char *cause_str, unsigned int cause_str_size);
int         sl_link_info_map_str(u64 info_map, char *info_map_str, unsigned int info_map_str_size);
const char *sl_link_config_pause_str(u32 config);
const char *sl_link_config_hpe_str(u32 config);

int sl_link_is_pml_rec_running(struct sl_link *link, bool *is_pml_rec_running);

#endif /* _LINUX_SL_LINK_H_ */
