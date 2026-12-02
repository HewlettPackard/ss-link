/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2024-2026 Hewlett Packard Enterprise Development LP */

#ifndef _SL_MEDIA_TEST_STR_H_
#define _SL_MEDIA_TEST_STR_H_

int sl_media_test_type_from_str(const char *str, u32 *type);
int sl_media_test_cable_state_from_str(const char *str, u32 *state);
const char *sl_media_test_cable_state_str(u32 state);
void sl_media_test_cable_state_opts(char *buf, size_t size);

#endif /* _SL_MEDIA_TEST_STR_H_ */
