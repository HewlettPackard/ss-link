/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_CORE_HW_INTR_FLGS_LLR_H_
#define _SL_CORE_HW_INTR_FLGS_LLR_H_

#include <linux/types.h>

#include "sl_asic.h"
#include "sl_csr.h"

#ifdef SL_SS2
#include "sl_core_hw_intr_flgs_llr_ss2.h"
#endif /* SL_SS2 */

#ifdef SL_SS3
#include "sl_core_hw_intr_flgs_llr_ss3.h"
#endif /* SL_SS3 */

#endif /* _SL_CORE_HW_INTR_FLGS_LLR_H_ */
