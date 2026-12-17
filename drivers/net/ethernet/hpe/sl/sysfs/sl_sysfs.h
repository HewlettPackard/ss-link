/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2023,2024,2025,2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_SYSFS_H_
#define _SL_SYSFS_H_

#include <linux/kobject.h>

#define SL_SYSFS_STR_CALCULATED         "calculated"
#define SL_SYSFS_STR_DISABLED           "disabled"
#define SL_SYSFS_STR_EDGE               "edge"
#define SL_SYSFS_STR_ENABLED            "enabled"
#define SL_SYSFS_STR_EMPTY              "empty"
#define SL_SYSFS_STR_ERROR              "error"
#define SL_SYSFS_STR_FABRIC             "fabric"
#define SL_SYSFS_STR_INACTIVE           "inactive"
#define SL_SYSFS_STR_INFINITE           "infinite"
#define SL_SYSFS_STR_LONG               "long"
#define SL_SYSFS_STR_NO                 "no"
#define SL_SYSFS_STR_NONE               "none"
#define SL_SYSFS_STR_SET                "set"
#define SL_SYSFS_STR_SHORT              "short"
#define SL_SYSFS_STR_YES                "yes"
#define SL_SYSFS_STR_IO_ERROR           "io-error"
#define SL_SYSFS_STR_NO_CABLE           "no-cable"
#define SL_SYSFS_STR_NO_CACHE           "no-cache"
#define SL_SYSFS_STR_NO_FAIL            "no-fail"
#define SL_SYSFS_STR_NO_FAULT           "no-fault"
#define SL_SYSFS_STR_NO_LANE            "no-lane"
#define SL_SYSFS_STR_NO_LINK            "no-link"
#define SL_SYSFS_STR_NO_MAC             "no-mac"
#define SL_SYSFS_STR_NO_SERDES          "no-serdes"
#define SL_SYSFS_STR_NOT_ACTIVE         "not-active"
#define SL_SYSFS_STR_NOT_OPTICAL        "not-optical"
#define SL_SYSFS_STR_NOT_CROSSED        "not-crossed"
#define SL_SYSFS_STR_NOT_MONITORING     "not-monitoring"
#define SL_SYSFS_STR_NOT_SET            "not-set"
#define SL_SYSFS_STR_ENABLED_CONTINUOUS "enabled-continuous"
#define SL_SYSFS_STR_UNSUPPORTED_FORMAT "unsupported-format"
#define SL_SYSFS_STR_UNSUPPORTED        "unsupported"

struct sl_core_link;
struct sl_core_llr;
struct sl_ctrl_ldev;
struct sl_ctrl_lgrp;
struct sl_ctrl_link;
struct sl_ctrl_llr;
struct sl_ctrl_mac;

u8 lane_num_to_link_num(struct sl_ctrl_lgrp *ctrl_lgrp, u8 lane_num);

int  sl_sysfs_ldev_create(u8 ldev_num, struct kobject *parent_kobj);
void sl_sysfs_ldev_delete(struct sl_ctrl_ldev *ctrl_ldev);

int  sl_sysfs_lgrp_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_lgrp_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_lgrp_config_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_lgrp_config_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_lgrp_policy_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_lgrp_policy_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_serdes_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_serdes_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_media_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_media_delete(struct sl_ctrl_lgrp *ctrl_lgrp);
int  sl_sysfs_media_speeds_create(u8 ldev_num, u8 lgrp_num);

int  sl_sysfs_pmi_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_pmi_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_pmi_rd_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_pmi_rd_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_pmi_wr_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_pmi_wr_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_sbus_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_rd_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_sbus_rd_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_wr_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_sbus_wr_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_rst_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_sbus_rst_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_pmi_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_sbus_pmi_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_pmi_rd_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_sbus_pmi_rd_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_sbus_pmi_wr_create(struct sl_ctrl_lgrp *ctrl_lgrp, struct kobject *parent_kobj);
void sl_sysfs_sbus_pmi_wr_delete(struct sl_ctrl_lgrp *ctrl_lgrp);

int  sl_sysfs_link_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_link_config_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_config_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_link_policy_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_policy_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_link_ald_create(struct sl_core_link *core_link, struct kobject *parent_kobj);
void sl_sysfs_link_ald_delete(struct sl_core_link *core_link);

int  sl_sysfs_link_pml_rec_create(struct sl_core_link *core_link, struct kobject *parent_kobj);
void sl_sysfs_link_pml_rec_delete(struct sl_core_link *core_link);

int  sl_sysfs_link_fec_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_fec_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_link_caps_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_caps_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_link_counters_create(struct sl_ctrl_link *ctrl_link);
void sl_sysfs_link_counters_delete(struct sl_ctrl_link *ctrl_link);

int  sl_sysfs_llr_create(struct sl_ctrl_llr *ctrl_llr);
void sl_sysfs_llr_delete(struct sl_ctrl_llr *ctrl_llr);

int  sl_sysfs_llr_counters_create(struct sl_ctrl_llr *ctrl_llr, struct kobject *parent_kobj);
void sl_sysfs_llr_counters_delete(struct sl_ctrl_llr *ctrl_llr);

int sl_sysfs_llr_config_create(struct sl_ctrl_llr *ctrl_llr, struct kobject *parent_kobj);
void sl_sysfs_llr_config_delete(struct sl_ctrl_llr *ctrl_llr);

int  sl_sysfs_llr_policy_create(struct sl_core_llr *core_llr, struct kobject *parent_kobj);
void sl_sysfs_llr_policy_delete(struct sl_core_llr *core_llr);

int  sl_sysfs_llr_loop_time_create(struct sl_core_llr *core_llr, struct kobject *parent_kobj);
void sl_sysfs_llr_loop_time_delete(struct sl_core_llr *core_llr);

int  sl_sysfs_mac_create(struct sl_ctrl_mac *ctrl_mac);
void sl_sysfs_mac_delete(struct sl_ctrl_mac *ctrl_mac);

int  sl_sysfs_mac_counters_create(struct sl_ctrl_mac *ctrl_mac);
void sl_sysfs_mac_counters_delete(struct sl_ctrl_mac *ctrl_mac);

int  sl_sysfs_media_counters_create(struct sl_ctrl_lgrp *ctrl_lgrp);
void sl_sysfs_media_counters_delete(struct sl_ctrl_lgrp *ctrl_lgrp);
#endif /* _SL_SYSFS_H_ */
