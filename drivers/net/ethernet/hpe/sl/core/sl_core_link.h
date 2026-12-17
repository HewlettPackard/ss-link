/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2021-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_LINK_H_
#define _SL_CORE_LINK_H_

#include <linux/spinlock.h>
#include <linux/ktime.h>

#include <linux/hpe/sl/sl_link.h>
#include <linux/hpe/sl/sl_lgrp.h>

#include "sl_common.h"
#include "sl_ctrl_link.h"
#include "sl_ctrl_link_fec_priv.h"
#include "sl_core_lgrp.h"
#include "sl_core_link_an.h"
#include "sl_core_link_fec.h"
#include "hw/sl_core_hw_ald.h"
#include "hw/sl_core_hw_intr.h"
#include "hw/sl_core_hw_serdes.h"
#include "hw/sl_core_hw_reset.h"
#include "base/sl_core_timer_link.h"
#include "base/sl_core_work_link.h"
#include "sl_media_jack.h"

struct work_struct;

#define SL_LINK_DOWN_CAUSE_SERDES_PLL_MAP (                     \
		SL_LINK_DOWN_CAUSE_SERDES_PLL                 | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_SERDES_CONFIG_MAP (                  \
		SL_LINK_DOWN_CAUSE_SERDES_CONFIG              | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_SERDES_SIGNAL_MAP (                  \
		SL_LINK_DOWN_CAUSE_SERDES_SIGNAL              | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_SERDES_QUALITY_MAP (                 \
		SL_LINK_DOWN_CAUSE_SERDES_QUALITY             | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE_MAP (                 \
		SL_LINK_DOWN_CAUSE_INTR_UP_ENABLE             | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE_MAP (           \
		SL_LINK_DOWN_CAUSE_INTR_HIGH_SER_ENABLE       | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE_MAP (        \
		SL_LINK_DOWN_CAUSE_INTR_LLR_STARVED_ENABLE    | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE_MAP (     \
		SL_LINK_DOWN_CAUSE_INTR_LLR_MAX_STARVE_ENABLE | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE_MAP (              \
		SL_LINK_DOWN_CAUSE_INTR_FAULT_ENABLE          | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INTR_ALD_ENABLE_MAP (                \
		SL_LINK_DOWN_CAUSE_INTR_ALD_ENABLE            | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_ALD_ENABLE_MAP (                     \
		SL_LINK_DOWN_CAUSE_ALD_ENABLE                 | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_AUTONEG_NOMATCH_MAP (                \
		SL_LINK_DOWN_CAUSE_AUTONEG_NOMATCH            | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_CONFIG_MAP (                         \
		SL_LINK_DOWN_CAUSE_CONFIG                     | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_AUTONEG_MAP (                        \
		SL_LINK_DOWN_CAUSE_AUTONEG                    | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_TIMEOUT_MAP (                        \
		SL_LINK_DOWN_CAUSE_TIMEOUT                    | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE_MAP (              \
		SL_LINK_DOWN_CAUSE_UNSUPPORTED_CABLE          | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_SS200_CABLE_MAP (                    \
		SL_LINK_DOWN_CAUSE_SS200_CABLE                | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_ERROR_MAP (                    \
		SL_LINK_DOWN_CAUSE_MEDIA_ERROR                | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED_MAP (              \
		SL_LINK_DOWN_CAUSE_UNSUPPORTED_SPEED          | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_DOWNSHIFT_MAP (                      \
		SL_LINK_DOWN_CAUSE_DOWNSHIFT                  | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_UPSHIFT_MAP (                        \
		SL_LINK_DOWN_CAUSE_UPSHIFT                    | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG_MAP (                 \
		SL_LINK_DOWN_CAUSE_AUTONEG_CONFIG             | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_PCS_FAULT_MAP (                      \
		SL_LINK_DOWN_CAUSE_PCS_FAULT                  | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_UCW_UP_CHECK_MAP (                   \
		SL_LINK_DOWN_CAUSE_UCW                        | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_CCW_UP_CHECK_MAP (                   \
		SL_LINK_DOWN_CAUSE_CCW                        | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_TX_LOL_UP_MAP (                      \
		SL_LINK_DOWN_CAUSE_TX_LOL                     | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_RX_LOL_UP_MAP (                      \
		SL_LINK_DOWN_CAUSE_RX_LOL                     | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_TX_LOS_UP_MAP (                      \
		SL_LINK_DOWN_CAUSE_TX_LOS                     | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_RX_LOS_UP_MAP (                      \
		SL_LINK_DOWN_CAUSE_RX_LOS                     | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_LF_MAP (                             \
		SL_LINK_DOWN_CAUSE_LF                         | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_RF_MAP (                             \
		SL_LINK_DOWN_CAUSE_RF                         | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_DOWN_MAP (                           \
		SL_LINK_DOWN_CAUSE_DOWN                       | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_ALREADY_DOWN_MAP (                   \
		SL_LINK_DOWN_CAUSE_ALREADY_DOWN               | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_ALD_RX_FAIL_MAP (                    \
		SL_LINK_DOWN_CAUSE_ALD_RX_FAIL                | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_ALD_TX_FAIL_MAP (                    \
		SL_LINK_DOWN_CAUSE_ALD_TX_FAIL                | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX_MAP (                 \
		SL_LINK_DOWN_CAUSE_LLR_REPLAY_MAX             | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_CANCELED_MAP (                       \
		SL_LINK_DOWN_CAUSE_CANCELED                   | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_UP_CANCELED_MAP (                    \
		SL_LINK_DOWN_CAUSE_UP_CANCELED                | \
		SL_LINK_DOWN_RETRYABLE                        | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_MEDIA_HOT_LINK_UP_MAP (              \
		SL_LINK_DOWN_CAUSE_MEDIA_HOT                  | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_MEDIA_WARM_LINK_UP_MAP (             \
		SL_LINK_DOWN_CAUSE_MEDIA_WARM                 | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_HOT_FAULT_MAP (                \
		SL_LINK_DOWN_CAUSE_MEDIA_HOT                  | \
		SL_LINK_DOWN_ORIGIN_ASYNC)
#define SL_LINK_DOWN_CAUSE_FEC_CONFIG_MAP (                     \
		SL_LINK_DOWN_CAUSE_FEC_CONFIG                 | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_LOOPBACK_IO_MAP (                    \
		SL_LINK_DOWN_CAUSE_LOOPBACK_IO                | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG_MAP (                \
		SL_LINK_DOWN_CAUSE_LOOPBACK_CONFIG            | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED_MAP (           \
		SL_LINK_DOWN_CAUSE_LOOPBACK_UNSUPPORTED       | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_ON_MAP (            \
		SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_ON        | \
		SL_LINK_DOWN_ORIGIN_ASYNC                     | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH_MAP (      \
		SL_LINK_DOWN_CAUSE_PARTNER_LOOPBACK_MISMATCH  | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON_MAP (              \
		SL_LINK_DOWN_CAUSE_LOOPBACK_MEDIA_ON          | \
		SL_LINK_DOWN_ORIGIN_LINK_UP)
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY_MAP (          \
		SL_LINK_DOWN_CAUSE_MEDIA_CABLE_NOT_READY      | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT_MAP (              \
		SL_LINK_DOWN_CAUSE_MEDIA_CABLE_FAULT          | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION_MAP (         \
		SL_LINK_DOWN_CAUSE_MEDIA_CABLE_TRANSITION     | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO_MAP (                 \
		SL_LINK_DOWN_CAUSE_MEDIA_CABLE_IO             | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE_MAP (      \
		SL_LINK_DOWN_CAUSE_MEDIA_CABLE_INVALID_STATE  | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)
#define SL_LINK_DOWN_CAUSE_INVALID_STATE_MAP (                  \
		SL_LINK_DOWN_CAUSE_INVALID_STATE              | \
		SL_LINK_DOWN_ORIGIN_LINK_UP                   | \
		SL_LINK_DOWN_RETRYABLE)

enum sl_link_ald_state {
	SL_LINK_ALD_STATE_INVALID    = 0,
	SL_LINK_ALD_STATE_ACTIVE,
	SL_LINK_ALD_STATE_INACTIVE,
};

enum sl_core_info_map_bits {
	/* Media */
	SL_CORE_INFO_MAP_MEDIA_CHECK,             /* link up process is checking media */
	SL_CORE_INFO_MAP_MEDIA_OK,                /* link up media check completed successfully */
	SL_CORE_INFO_MAP_MEDIA_TEMPERATURE_CHECK, /* link up process is checking media temperature */
	SL_CORE_INFO_MAP_MEDIA_TEMPERATURE_OK,    /* link up media temperature check completed successfully */

	/* SerDes */
	SL_CORE_INFO_MAP_SERDES_START,            /* SerDes is starting */
	SL_CORE_INFO_MAP_SERDES_CHECK,            /* SerDes is being checked */
	SL_CORE_INFO_MAP_SERDES_OK,               /* SerDes check is complete */

	/* loopback */
	SL_CORE_INFO_MAP_LOOPBACK_SERDES_ON,      /* loopback serdes is ON */
	SL_CORE_INFO_MAP_LOOPBACK_HOST_ON,        /* loopback host is ON */
	SL_CORE_INFO_MAP_LOOPBACK_MEDIA_ON,       /* loopback media is ON */

	/* PCS */
	SL_CORE_INFO_MAP_PCS_LOCAL_FAULT,         /* link is going down from a local fault interrupt */
	SL_CORE_INFO_MAP_PCS_REMOTE_FAULT,        /* link is going down from a remote fault interrupt */
	SL_CORE_INFO_MAP_PCS_LINK_DOWN,           /* link is going down from a link down interrupt */
	SL_CORE_INFO_MAP_PCS_CHECK,               /* PCS is being checked */
	SL_CORE_INFO_MAP_PCS_OK,                  /* PCS check is complete */

	/* Link Quality */
	SL_CORE_INFO_MAP_FEC_CHECK,               /* link up process is checking FEC */
	SL_CORE_INFO_MAP_FEC_OK,                  /* link up FEC check completed successfully */
	SL_CORE_INFO_MAP_LINK_ALD,                /* ALD interrupt work is running */
	SL_CORE_INFO_MAP_FEC_SETTLE_START,        /* link up FEC settle is starting */
	SL_CORE_INFO_MAP_FEC_SETTLE_DONE,         /* link up FEC settle is complete */

	/* Link Forward Progress */
	SL_CORE_INFO_MAP_LINK_DOWN,               /* link has been commanded down */
	SL_CORE_INFO_MAP_LINK_UP_CANCEL,          /* link up process has been canceled */
	SL_CORE_INFO_MAP_LINK_UP_TIMEOUT,         /* link up process has timed out */
	SL_CORE_INFO_MAP_LINK_UP_FAIL,            /* link up process has failed */
	SL_CORE_INFO_MAP_LINK_UP,                 /* link up process completed successfully */

	/* MAC */
	SL_CORE_INFO_MAP_MAC_RX_CONFIG,           /* MAC RX configuration is in progress */
	SL_CORE_INFO_MAP_MAC_TX_CONFIG,           /* MAC TX configuration is in progress */
	SL_CORE_INFO_MAP_MAC_RX,                  /* MAC RX is operational */
	SL_CORE_INFO_MAP_MAC_TX,                  /* MAC TX is operational */

	/* Autoneg */
	SL_CORE_INFO_MAP_AN_BASE_PAGE,            /* base page of autonegotiation is being sent */
	SL_CORE_INFO_MAP_AN_NEXT_PAGE,            /* next page of autonegotiation is being sent */
	SL_CORE_INFO_MAP_AN_ERROR,                /* autonegotiation error */
	SL_CORE_INFO_MAP_AN_DONE,                 /* autonegotiation completed successfully */

	/* LLR */
	SL_CORE_INFO_MAP_LLR_CONFIG,              /* LLR is being configured */
	SL_CORE_INFO_MAP_LLR_SETTING_UP,          /* LLR is setting up */
	SL_CORE_INFO_MAP_LLR_SETUP,               /* LLR setup completed successfully */
	SL_CORE_INFO_MAP_LLR_SETUP_TIMEOUT,       /* LLR setup has timed out */
	SL_CORE_INFO_MAP_LLR_STARTING,            /* LLR is starting */
	SL_CORE_INFO_MAP_LLR_RUNNING,             /* LLR is running */
	SL_CORE_INFO_MAP_LLR_START_TIMEOUT,       /* LLR start process timed out */
	SL_CORE_INFO_MAP_LLR_MAX_STARVATION,      /* LLR Max Starvation work started */
	SL_CORE_INFO_MAP_LLR_STARVED,             /* LLR starved work started */
	SL_CORE_INFO_MAP_LLR_REPLAY_MAX,          /* LLR replay at max */

	/* fault */
	SL_CORE_INFO_MAP_HIGH_SER,                /* High Symbol Error ratio work started */

	/* ALD */
	SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG,      /* ALD config */
	SL_CORE_INFO_MAP_LINK_UP_ALD_CONFIG_OK,   /* ALD config okay */

	/* Cable speed 200G */
	SL_CORE_INFO_MAP_CABLE_SPEED_200G_START,  /* Cable speed 200G starting */
	SL_CORE_INFO_MAP_CABLE_SPEED_200G_OK,     /* Cable speed set to 200G */

	/* Cable speed 400G */
	SL_CORE_INFO_MAP_CABLE_SPEED_400G_START,  /* Cable speed 400G starting */
	SL_CORE_INFO_MAP_CABLE_SPEED_400G_OK,     /* Cable speed set to 400G */

	/* ALD readiness */
	SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY_WAIT, /* waiting for RX lane availability and health */
	SL_CORE_INFO_MAP_LINK_UP_ALD_RX_READY,      /* RX readiness checks passed */
	SL_CORE_INFO_MAP_LINK_UP_ALD_LP_READY_WAIT, /* waiting for link partner lane availability */
	SL_CORE_INFO_MAP_LINK_UP_ALD_LP_READY,      /* link partner readiness check passed */
	SL_CORE_INFO_MAP_LINK_UP_ALD_OVERTURN,      /* overturning ALD configuration */
	SL_CORE_INFO_MAP_ALD_RX_FAIL,               /* ALD RX failure interrupt */
	SL_CORE_INFO_MAP_ALD_TX_FAIL,               /* ALD TX failure interrupt */
	SL_CORE_INFO_MAP_LINK_UP_ALD_NOT_READY,     /* ALD readiness check failed, continuing without ALD */

	SL_CORE_INFO_MAP_NUM_BITS                 /* must be last */
};

struct sl_core_link_up_info {
	u32 state;
	u64 cause_map;
	u64 info_map;
	u32 speed;
	u32 fec_mode;
	u32 fec_type;
};

typedef int (*sl_core_link_up_callback_t)(void *tag, struct sl_core_link_up_info *core_link_up_info);
typedef int (*sl_core_link_down_callback_t)(void *tag, u32 state, u64 cause_map, u64 info_map);
typedef int (*sl_core_link_fault_start_callback_t)(u8 ldev_num, u8 lgrp_num, u8 link_num);
typedef int (*sl_core_link_fault_callback_t)(void *tag, u32 state, u64 cause_map, u64 info_map);

// FIXME: think about doing link config better
#define SL_CORE_LINK_CONFIG_MAGIC 0x736c4C43
struct sl_core_link_config {
	u32                                 magic;

	u32                                 link_up_timeout_ms;
	sl_core_link_fault_start_callback_t fault_start_callback;
	sl_core_link_fault_callback_t       fault_callback;

	s32                                 fec_up_settle_wait_ms;
	s32                                 fec_up_check_wait_ms;
	s32                                 fec_up_ucw_limit;
	s32                                 fec_up_ccw_limit;

	u32                                 pml_rec_timeout_ms;
	u32                                 pml_rec_rate_limit_max_time_ms;     /* Max Recovery time per window */
	u32                                 pml_rec_rate_limit_window_size_ms;  /* Rate Limiter window */

	u32                                 pause_map;
	u32                                 hpe_map;

	u32                                 flags;
};

struct sl_core_link_policy {
	u32 options;
};

struct sl_core_serdes_settings {
	u16 osr;
	u16 encoding;
	u16 clocking;
	u16 width;
	u16 dfe;
	u16 scramble_dis;
	u16 tx_pll_bw;
};

struct sl_core_link_fecl_kobj {
	struct sl_core_link *core_link;
	u8                   lane_num;
	struct kobject       kobj;
};

#define PML_REC_DOWN_CAUSE_INVALID       0
#define PML_REC_DOWN_CAUSE_LINK_DOWN     BIT(1)
#define PML_REC_DOWN_CAUSE_LOCAL_FAULT   BIT(2)
#define PML_REC_DOWN_CAUSE_REMOTE_FAULT  BIT(3)

#define PML_REC_DOWN_CAUSE_STR_SIZE     128
#define PML_REC_DOWN_CAUSE_STR_SIZE_MIN 4

#define SL_CORE_LINK_ALD_HISTORY_NUM_RECORDS 10

struct sl_core_link_ald_history_record {
	time64_t                          timestamp;
	struct sl_core_hw_link_ald_status status;
	struct sl_link_ald_info           notif;
};

#define SL_CORE_LINK_MAGIC 0x736c4C4E
struct sl_core_link {
	u32                              magic;
	u8                               num;

	spinlock_t                       data_lock;
	struct sl_core_lgrp             *core_lgrp;
	struct sl_core_link_config       config;
	struct sl_core_link_policy       policy;
	u64                              info_map;

	struct kobject                   ald_kobj;
	struct {
		struct kobject                         history_kobj;
		struct sl_history                      history;
		struct sl_core_link_ald_history_record records[SL_CORE_LINK_ALD_HISTORY_NUM_RECORDS];
	} ald;

	spinlock_t                       irq_data_lock;

	struct {
		spinlock_t                            data_lock;
		spinlock_t                            state_lock; /* lock for state variable */
		u32                                   state;
		bool                                  is_last_down_new;
		u8                                    last_down_entry_num;
		u64                                   last_down_cause_map[SL_CTRL_LAST_DOWN_NUM_ENTRIES];
		time64_t                              last_down_time[SL_CTRL_LAST_DOWN_NUM_ENTRIES];
		bool                                  is_last_up_fail_new;
		u8                                    last_up_fail_entry_num;
		u64                                   last_up_fail_cause_map[SL_CTRL_LAST_UP_FAIL_NUM_ENTRIES];
		time64_t                              last_up_fail_time[SL_CTRL_LAST_UP_FAIL_NUM_ENTRIES];
		struct {
			void                         *up;
			void                         *down;
		} tags;
		struct {
			sl_core_link_up_callback_t    up;
			sl_core_link_down_callback_t  down;
		} callbacks;
		struct {
			u32                           up;
		} flags;
		bool                                  is_ccw_warn_limit_crossed;
		time64_t                              last_ccw_warn_limit_crossed_time;
		bool                                  is_ucw_warn_limit_crossed;
		time64_t                              last_ucw_warn_limit_crossed_time;
		time64_t                              high_ser_time;
		time64_t                              llr_max_starvation_time;
		time64_t                              llr_starved_time;
	} link;

	struct kobject			     pml_rec_kobj;
	// FIXME: because of the struct, these elements don't need the prefix
	struct {
		struct sl_link_pml_rec_info  pml_rec_info;
		atomic_t                     pml_rec_running;
		atomic_t                     pml_rec_rate_limit_exceeded;
		ktime_t                      pml_rec_window_start_time;
		ktime_t                      pml_rec_attempt_start_time;
		ktime_t                      pml_rec_attempts_total_time;
		ktime_t                      pml_rec_poll_start_time;
		u64                          pml_rec_last_down_cause_map;
		time64_t                     pml_rec_last_down_time;
		u64                          restart_lock_on_bad_cws_save;
		u64                          restart_lock_on_bad_ams_save;
	} pml_rec;

	struct {
		spinlock_t                            data_lock;
		u32                                   link_state;
		void                                 *tag;
		struct {
			sl_core_link_an_callback_t    lp_caps_get;
		} callbacks;
		struct sl_link_caps                   my_caps;
		struct sl_link_caps                   lp_caps;
		u32                                   lp_caps_state;
		u8                                    state;
		u32                                   fail_cause;
		time64_t                              fail_time;
		u8                                    page_num;
		u8                                    tx_count;
		u64                                   tx_pages[SL_CORE_LINK_AN_MAX_PAGES];
		u8                                    rx_count;
		u64                                   rx_pages[SL_CORE_LINK_AN_MAX_PAGES];
		bool                                  toggle;
		u32                                   done_work_num;
		struct sl_link_caps                   test_caps;
		bool                                  use_test_caps;
		u16                                   restart_sleep_ms;
		atomic_t                              retry_count;
	} an;

	struct {
		struct {
			u32     speed;
			u8      pcs_mode;
			u8      tx_cdc_ready_level;
			u8      tx_en_pk_bw_limiter;
			u8      tx_gearbox_credits;
			u8      rx_active_lanes;
			u16     rx_am_lock_lanes;
			u8      rs_mode;
			u16     clock_period;
			u8      mac_tx_credits;
			u8      underrun_clr;
			u8      cw_gap;
		} settings;
	} pcs;

	struct {
		u8                               lane_map;
		struct sl_media_serdes_settings  media_serdes_settings;
		struct sl_core_serdes_settings   core_serdes_settings;
		bool                             use_test_settings;
		spinlock_t                       data_lock;
		u8                               serdes_state;
		struct {
			/* media settings */
			s16 pre1;
			s16 pre2;
			s16 pre3;
			s16 cursor;
			s16 post1;
			s16 post2;
			u16 media;
			/* core settings */
			u16 osr;
			u16 encoding;
			u16 clocking;
			u16 width;
			u16 dfe;
			u16 scramble_dis;
			/* options */
			u32 options;
		} test_settings;
	} serdes;

	struct {
		struct kobject                up_check_kobj;
		struct kobject                current_kobj;
		struct kobject                current_lane_kobj;
		struct sl_core_link_fecl_kobj current_fecl_kobjs[SL_MAX_LANES];
		struct kobject                current_tail_kobj;

		struct {
			u32     mode;
			u32     type;
			u32     up_settle_wait_ms;
			u32     up_check_wait_ms;
			s32     up_ucw_limit;
			s32     up_ccw_limit;
		} settings;
		struct {
			struct sl_core_link_fec_cw_cntrs   cw;
			struct sl_core_link_fec_lane_cntrs lane;
			struct sl_core_link_fec_tail_cntrs tail;
		} up_cntrs_cache;
		struct {
			struct sl_core_link_fec_cw_cntrs   cw;
			struct sl_core_link_fec_lane_cntrs lane;
			struct sl_core_link_fec_tail_cntrs tail;
		} down_cntrs_cache;
	} fec;

	struct work_struct                            work[SL_CORE_WORK_LINK_COUNT];
	struct sl_core_timer_link_info                timers[SL_CORE_TIMER_LINK_COUNT];
	struct sl_core_hw_intr_info                   intrs[SL_CORE_HW_INTR_COUNT];
};

enum sl_core_link_state {
	SL_CORE_LINK_STATE_INVALID = 0,
	SL_CORE_LINK_STATE_UNCONFIGURED,
	SL_CORE_LINK_STATE_CONFIGURING,
	SL_CORE_LINK_STATE_CONFIGURED,
	SL_CORE_LINK_STATE_DOWN,
	SL_CORE_LINK_STATE_AN,
	SL_CORE_LINK_STATE_GOING_UP,
	SL_CORE_LINK_STATE_UP,
	SL_CORE_LINK_STATE_CANCELING,
	SL_CORE_LINK_STATE_GOING_DOWN,
	SL_CORE_LINK_STATE_TIMEOUT,
};

enum sl_core_link_ald_degrade_state {
	SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_200G = 0,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_100G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_200_50G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_400G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_200G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_400_100G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_NOT_DEGRADED_800G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_400G,
	SL_CORE_LINK_ALD_DEGRADE_STATE_DEGRADE_800G_200G,
};

int		     sl_core_link_new(u8 ldev_num, u8 lgrp_num, u8 link_num);
void		     sl_core_link_del(u8 ldev_num, u8 lgrp_num, u8 link_num);
struct sl_core_link *sl_core_link_get(u8 ldev_num, u8 lgrp_num, u8 link_num);

int sl_core_link_up(u8 ldev_num, u8 lgrp_num, u8 link_num,
		    sl_core_link_up_callback_t callback, void *tag);
int sl_core_link_up_fail(struct sl_core_link *core_link);
int sl_core_link_cancel(u8 ldev_num, u8 lgrp_num, u8 link_num,
		      sl_core_link_down_callback_t callback, void *tag);
int sl_core_link_down(u8 ldev_num, u8 lgrp_num, u8 link_num,
		      sl_core_link_down_callback_t callback, void *tag, u64 down_cause_map);
int sl_core_link_reset(u8 ldev_num, u8 lgrp_num, u8 link_num);

void sl_core_link_state_get(u8 ldev_num, u8 lgrp_num, u8 link_num, u32 *link_state);
u64  sl_core_link_info_map_get(u8 ldev_num, u8 lgrp_num, u8 link_num);
int  sl_core_info_map_get(u8 ldev_num, u8 lgrp_num, u8 link_num, u64 *info_map);
int  sl_core_link_config_set(u8 ldev_num, u8 lgrp_num, u8 link_num, struct sl_core_link_config *link_config);
int  sl_core_link_policy_set(u8 ldev_num, u8 lgrp_num, u8 link_num, struct sl_core_link_policy *link_policy);
int  sl_core_link_caps_get(u8 ldev_num, u8 lgrp_num, u8 link_num, struct sl_link_caps *link_caps);

bool sl_core_link_config_is_ald_enabled(struct sl_core_link *core_link);

bool sl_core_link_config_is_enable_pml_recovery_set(struct sl_core_link *core_link);
bool sl_core_link_is_pml_recovery_running(struct sl_core_link *core_link);

int  sl_core_link_is_pml_rec_running_get(u8 ldev_num, u8 lgrp_num, u8 link_num, bool *is_pml_rec_running);

int  sl_core_link_speed_get(u8 ldev_num, u8 lgrp_num, u8 link_num, u32 *link_speed);
int  sl_core_link_clocking_get(struct sl_core_link *core_link, u16 *clocking);

int  sl_core_link_last_down_cause_map_info_get(u8 ldev_num, u8 lgrp_num, u8 link_num, u8 entry_num,
					       u64 *down_cause_map, time64_t *down_time);
int  sl_core_link_last_up_fail_cause_map_info_get(u8 ldev_num, u8 lgrp_num, u8 link_num, u8 entry_num,
						  u64 *up_fail_cause_map, time64_t *up_fail_time);
void sl_core_link_last_up_fail_cause_map_set(u8 ldev_num, u8 lgrp_num, u8 link_num, u64 up_fail_cause_map);

int  sl_core_link_ucw_warn_limit_crossed_get(u8 ldev_num, u8 lgrp_num, u8 link_num, bool *is_limit_crossed,
					     time64_t *limit_crossed_time);
void sl_core_link_ucw_warn_limit_crossed_set(u8 ldev_num, u8 lgrp_num, u8 link_num, bool is_limit_crossed);
int  sl_core_link_ccw_warn_limit_crossed_get(u8 ldev_num, u8 lgrp_num, u8 link_num, bool *is_limit_crossed,
					     time64_t *limit_crossed_time);
void sl_core_link_ccw_warn_limit_crossed_set(u8 ldev_num, u8 lgrp_num, u8 link_num, bool is_limit_crossed);

bool sl_core_link_policy_is_keep_serdes_up_set(struct sl_core_link *core_link);
bool sl_core_link_policy_is_use_unsupported_cable_set(struct sl_core_link *core_link);
bool sl_core_link_policy_is_use_supported_ss200_cable_set(struct sl_core_link *core_link);
bool sl_core_link_policy_is_ignore_media_errors_set(struct sl_core_link *core_link);

struct sl_core_link_up_info *sl_core_link_up_info_get(struct sl_core_link *core_link,
						      struct sl_core_link_up_info *link_up_info);

int sl_core_link_high_ser_time_get(u8 ldev_num, u8 lgrp_num, u8 link_num, time64_t *high_ser_time);
int sl_core_link_llr_max_starvation_time_get(u8 ldev_num, u8 lgrp_num, u8 link_num,
					     time64_t *llr_max_starvation_time);
int sl_core_link_llr_starved_time_get(u8 ldev_num, u8 lgrp_num, u8 link_num, time64_t *llr_starved_time);

#endif /* _SL_CORE_LINK_H_ */
