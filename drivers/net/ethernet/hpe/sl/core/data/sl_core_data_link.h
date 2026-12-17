/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2022-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_DATA_LINK_H_
#define _SL_CORE_DATA_LINK_H_

#include <linux/types.h>
#include <linux/time64.h>

#include "sl_core_link.h"

struct sl_core_link_config;

int		     sl_core_data_link_new(u8 ldev_num, u8 lgrp_num, u8 link_num);
void		     sl_core_data_link_del(u8 ldev_num, u8 lgrp_num, u8 link_num);
struct sl_core_link *sl_core_data_link_get(u8 ldev_num, u8 lgrp_num, u8 link_num);

void sl_core_data_link_config_set(struct sl_core_link *core_link,
				  struct sl_core_link_config *link_config);
int  sl_core_data_link_settings(struct sl_core_link *core_link);
u16  sl_core_data_link_clock_period_get(void);
void sl_core_data_link_timeouts(struct sl_core_link *core_link);

void sl_core_data_link_state_set(struct sl_core_link *core_link, u32 link_state);
void sl_core_data_link_state_get(struct sl_core_link *core_link, u32 *link_state);
bool sl_core_data_link_is_state_canceling_or_timeout(struct sl_core_link *core_link);
bool sl_core_data_is_link_state_going_up(struct sl_core_link *core_link);

int  sl_core_data_link_speed_get(struct sl_core_link *core_link, u32 *link_speed);
u16  sl_core_data_link_clocking_get(struct sl_core_link *core_link);

void sl_core_data_link_info_map_clr(struct sl_core_link *core_link, u32 bit_num);
void sl_core_data_link_info_map_set(struct sl_core_link *core_link, u32 bit_num);
u64  sl_core_data_link_info_map_get(struct sl_core_link *core_link);

void sl_core_data_link_is_last_down_new_set(struct sl_core_link *core_link, bool is_last_down_new);
void sl_core_data_link_last_down_cause_map_set(struct sl_core_link *core_link, u64 down_cause_map);
int  sl_core_data_link_last_down_cause_map_info_get(struct sl_core_link *core_link, u8 entry_num,
						    u64 *down_cause_map, time64_t *down_time);
u64  sl_core_data_link_last_down_cause_map_get(struct sl_core_link *core_link);

void sl_core_data_link_is_last_up_fail_new_set(struct sl_core_link *core_link, bool is_last_up_fail_new);
void sl_core_data_link_last_up_fail_cause_map_set(struct sl_core_link *core_link, u64 up_fail_cause_map);
int  sl_core_data_link_last_up_fail_cause_map_info_get(struct sl_core_link *core_link, u8 entry_num,
						       u64 *up_fail_cause_map, time64_t *up_fail_time);
u64  sl_core_data_link_last_up_fail_cause_map_get(struct sl_core_link *core_link);

void sl_core_data_link_ccw_warn_limit_crossed_set(struct sl_core_link *core_link, bool is_limit_crossed);
int  sl_core_data_link_ccw_warn_limit_crossed_get(struct sl_core_link *core_link, bool *is_limit_crossed,
						  time64_t *limit_crossed_time);
void sl_core_data_link_ucw_warn_limit_crossed_set(struct sl_core_link *core_link, bool is_limit_crossed);
int  sl_core_data_link_ucw_warn_limit_crossed_get(struct sl_core_link *core_link, bool *is_limit_crossed,
						  time64_t *limit_crossed_time);

u32 sl_core_data_link_fec_mode_get(struct sl_core_link *core_link);
u32 sl_core_data_link_fec_type_get(struct sl_core_link *core_link);

u32  sl_core_data_link_an_lp_caps_state_get(struct sl_core_link *core_link);
void sl_core_data_link_an_lp_caps_state_set(struct sl_core_link *core_link, u32 lp_caps_state);

int  sl_core_data_link_an_fail_cause_get(struct sl_core_link *core_link, u32 *fail_cause, time64_t *fail_time);
void sl_core_data_link_an_fail_cause_set(struct sl_core_link *core_link, u32 fail_cause);

u32 sl_core_data_link_an_retry_count_get(struct sl_core_link *core_link);
u32 sl_core_data_link_config_flags_get(struct sl_core_link *core_link);

int sl_core_data_link_fec_up_settle_wait_ms_get(struct sl_core_link *core_link, u32 *fec_settle_wait_ms);
int sl_core_data_link_fec_up_check_wait_ms_get(struct sl_core_link *core_link, u32 *fec_check_wait_ms);
int sl_core_data_link_fec_up_ucw_limit_get(struct sl_core_link *core_link, s32 *fec_up_ucw_limit);
int sl_core_data_link_fec_up_ccw_limit_get(struct sl_core_link *core_link, s32 *fec_up_ccw_limit);

__must_check int sl_core_data_link_ald_speed_decode(struct sl_core_link *core_link, u8 state, u16 *speed_gbps);
__must_check int sl_core_data_link_ald_is_degraded(struct sl_core_link *core_link, u8 state, bool *is_degraded);
__must_check int sl_core_data_link_ald_tx_available_map_decode(struct sl_core_link *core_link,
							       u8 state, u8 tx_lane, u8 *available_map);
__must_check int sl_core_data_link_ald_tx_link_speed_get(struct sl_core_link *core_link, u16 *tx_link_speed_gbps);
__must_check int sl_core_data_link_ald_rx_link_speed_get(struct sl_core_link *core_link, u16 *rx_link_speed_gbps);
__must_check int sl_core_data_link_ald_is_tx_degraded(struct sl_core_link *core_link, bool *is_degraded);
__must_check int sl_core_data_link_ald_is_rx_degraded(struct sl_core_link *core_link, bool *is_degraded);
__must_check int sl_core_data_link_ald_tx_available_map_get(struct sl_core_link *core_link, u8 *tx_available_map);
void sl_core_data_link_ald_rx_available_map_get(struct sl_core_link *core_link, u8 *rx_available_map);

int sl_core_data_link_pml_rec_attempts_get(struct sl_core_link *core_link, int *attempts);
int sl_core_data_link_pml_rec_successes_get(struct sl_core_link *core_link, int *successes);
int sl_core_data_link_pml_rec_link_fault_cause_get(struct sl_core_link *core_link, int *fault_cause);
int sl_core_data_link_pml_rec_link_down_cause_get(struct sl_core_link *core_link, int *down_cause);
int sl_core_data_link_pml_rec_link_remote_fault_cause_get(struct sl_core_link *core_link, int *remote_fault_cause);
int sl_core_data_link_pml_rec_link_fault_failed_cause_get(struct sl_core_link *core_link, int *fault_failed_cause);
int sl_core_data_link_pml_rec_link_down_failed_cause_get(struct sl_core_link *core_link, int *down_failed_cause);
int sl_core_data_link_pml_rec_link_remote_fault_failed_cause_get(struct sl_core_link *core_link, int *remote_fault_failed_cause);
int sl_core_data_link_pml_rec_rate_limit_exceeded_get(struct sl_core_link *core_link, int *rate_limit_exceeded);

void sl_core_data_link_pml_rec_last_down_cause_map_set(struct sl_core_link *core_link, u64 bit_num);
int  sl_core_data_link_pml_rec_last_down_cause_map_get(struct sl_core_link *core_link,
						       u64 *pml_rec_last_down_cause_map);
int  sl_core_data_link_pml_rec_last_down_cause_map_info_get(struct sl_core_link *core_link,
							    u64 *pml_rec_last_down_cause_map,
							    time64_t *pml_rec_last_down_time);
void sl_core_data_link_pml_rec_last_down_cause_cntr_inc(struct sl_core_link *core_link);
int  sl_core_data_link_pml_rec_down_cause_map_str(unsigned long cause_map, char *cause_str,
						  unsigned int cause_str_size);

void sl_core_data_link_high_ser_time_set(struct sl_core_link *core_link);
void sl_core_data_link_high_ser_time_clr(struct sl_core_link *core_link);
int  sl_core_data_link_high_ser_time_get(struct sl_core_link *core_link, time64_t *high_ser_time);

void sl_core_data_link_llr_max_starvation_time_set(struct sl_core_link *core_link);
void sl_core_data_link_llr_max_starvation_time_clr(struct sl_core_link *core_link);
int  sl_core_data_link_llr_max_starvation_time_get(struct sl_core_link *core_link, time64_t *llr_max_starvation_time);

void sl_core_data_link_llr_starved_time_set(struct sl_core_link *core_link);
void sl_core_data_link_llr_starved_time_clr(struct sl_core_link *core_link);
int  sl_core_data_link_llr_starved_time_get(struct sl_core_link *core_link, time64_t *llr_starved_time);

#endif /* _SL_CORE_DATA_LINK_H_ */
