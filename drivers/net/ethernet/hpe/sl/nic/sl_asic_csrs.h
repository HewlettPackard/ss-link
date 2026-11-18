/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2025-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_ASIC_CSRS_H_
#define _SL_ASIC_CSRS_H_

#define CSR_MASK(_type, _bitfield) \
	({                         \
	u64 mask = 0;              \
	union _type t = {0};       \
	t._bitfield = -1;          \
	mask = t.qw;               \
	mask;                      \
	})
#define CSR_WORD_MASK(_type, _bitfield, _word) \
	({                                     \
	u64 mask = 0;                          \
	union _type t = {0};                   \
	t._bitfield = -1;                      \
	mask = t.qw[_word];                    \
	mask;                                  \
	})
#define CSR_SHIFT(_type, _bitfield)        \
	({                                 \
	int lsb = 0;                       \
	union _type t = {0};               \
	t._bitfield = 1;                   \
	while (((t.qw >> lsb) & 1) == 0) { \
		lsb++;                     \
	}                                  \
	lsb;                               \
	})
#define CSR_WORD_SHIFT(_type, _bitfield, _word)     \
	({                                          \
	int lsb = 0;                                \
	union _type t = {0};                        \
	t._bitfield = 1;                            \
	while (((t.qw[_word] >> lsb) & 1) == 0) {   \
		lsb++;                              \
	}                                           \
	lsb;                                        \
	})

#define CSR_SET(value, _type, _bitfield) \
	((((unsigned long long)(value)) << CSR_SHIFT(_type, _bitfield)) & CSR_MASK(_type, _bitfield))
#define CSR_UPDATE(val, value, _type, _bitfield) \
	(((val) & (~CSR_MASK(_type, _bitfield))) | CSR_SET(value, _type, _bitfield))
#define CSR_GET(value, _type, _bitfield) \
	(((value) & CSR_MASK(_type, _bitfield)) >> CSR_SHIFT(_type, _bitfield))
#define CSR_WORD_GET(value, _type, _bitfield, _word) \
	(((value) & CSR_WORD_MASK(_type, _bitfield, _word)) >> CSR_WORD_SHIFT(_type, _bitfield, _word))

#ifdef SL_SS2
#include "sl_asic_csrs_ss2.h"
#endif /* SL_SS2 */

#ifdef SL_SS3
#include "sl_asic_csrs_ss3.h"
#endif /* SL_SS3 */

#endif /* _SL_ASIC_CSRS_H_ */
