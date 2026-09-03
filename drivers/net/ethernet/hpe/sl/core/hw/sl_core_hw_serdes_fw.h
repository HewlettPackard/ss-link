/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_SERDES_FW_H_
#define _SL_CORE_HW_SERDES_FW_H_

/* SS2 */

#define SL_HW_SERDES_FW_FILE_R2          "sl_fw_ss2_octet_3.08.bin"
#define SL_HW_SERDES_FW_IMAGE_CRC_R2     0x39AA /* from the ucode file */
#define SL_HW_SERDES_FW_STACK_SIZE_R2    0x13F2 /* from the ucode file */

#define SL_HW_SERDES_FW_FILE_C2          "sl_fw_ss2_quad_3.04.bin"
#define SL_HW_SERDES_FW_IMAGE_CRC_C2     0xA744 /* from the ucode file */
#define SL_HW_SERDES_FW_STACK_SIZE_C2    0x13E4 /* from the ucode file */

/* SS3 */

#define SL_HW_SERDES_FW_FILE_R3          "sl_fw_ss3_1.00.bin"
#define SL_HW_SERDES_FW_IMAGE_CRC_R3     0x73EC /* from the ucode file */
#define SL_HW_SERDES_FW_STACK_SIZE_R3    0x0EF0 /* from the ucode file */

#define SL_HW_SERDES_FW_FILE_C3          "sl_fw_ss3_1.00.bin"
#define SL_HW_SERDES_FW_IMAGE_CRC_C3     0x73EC /* from the ucode file */
#define SL_HW_SERDES_FW_STACK_SIZE_C3    0x0EF0 /* from the ucode file */

struct sl_core_lgrp;

int sl_core_hw_serdes_fw_setup(struct sl_core_lgrp *core_lgrp);
int sl_core_hw_serdes_fw_write(struct sl_core_lgrp *core_lgrp);
int sl_core_hw_serdes_fw_finish(struct sl_core_lgrp *core_lgrp);

#endif /* _SL_CORE_HW_SERDES_FW_H_ */
