#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
#
# Copyright 2026 Hewlett Packard Enterprise Development LP. All rights reserved.
#

brief="Verify a faulted active cable causes link-up-fail with media-cable-fault."

source "${SL_TEST_DIR}/sl_test_env.sh"

LINK_NOTIF_TIMEOUT=60000 # Timeout in milliseconds
settings="${SL_TEST_DIR}/systems/settings/bs200_x1.sh"
loopback_serdes=1
ldev_num=0
lgrp_nums=()
media_jack_nums=()
lgrp_setup_started=false

function find_active_cable {
	local -a active_lgrp_nums

	__sl_test_media_active_map_get "${ldev_num}" active_lgrp_nums
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "media_active_map_get failed [${rtn}]"
		return ${rtn}
	fi

	if [[ "${#active_lgrp_nums[@]}" -eq 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "No connected AOC, AEC, or ACC cable found"
		return 1
	fi

	lgrp_nums=("${active_lgrp_nums[0]}")
	sl_test_info_log "${FUNCNAME}" "(lgrp_num = ${lgrp_nums[0]})"

	return 0
}

function test_cleanup {
	local rtn
	local cleanup_rtn=0

	if [[ "${#media_jack_nums[@]}" -gt 0 ]]; then
		sl_test_media_cable_state_set "${ldev_num}" "${media_jack_nums[*]}" invalid
		rtn=$?
		if [[ "${rtn}" != 0 ]]; then
			sl_test_error_log "${FUNCNAME}" "cable state reset failed [${rtn}]"
			cleanup_rtn=${rtn}
		fi

		sl_test_feature_set media "${ldev_num}" "${media_jack_nums[*]}" cable_state off
		rtn=$?
		if [[ "${rtn}" != 0 ]]; then
			sl_test_error_log "${FUNCNAME}" "cable_state feature disable failed [${rtn}]"
			cleanup_rtn=${rtn}
		fi
	fi

	if [[ "${lgrp_setup_started}" == true ]]; then
		sl_test_lgrp_cleanup "${ldev_num}" "${lgrp_nums[*]}"
		rtn=$?
		if [[ "${rtn}" != 0 ]]; then
			sl_test_error_log "${FUNCNAME}" "lgrp_cleanup failed [${rtn}]"
			cleanup_rtn=${rtn}
		fi
	fi

	return ${cleanup_rtn}
}

function test_verify {
	local notif_data=$1

	sl_test_notif_verify_per_link "${ldev_num}" "${lgrp_nums[*]}" \
		"${notif_data}" "link-up-fail" 7 "up-tries" 8 "media-cable-fault" 9 "retryable" 10 "origin-up"
	return $?
}

function main {
	local rtn
	local lgrp_sysfs
	local furcation
	local physical_jack_num
	local jack_num
	local -a link_nums
	local -a media_jack_nums_unique
	local sl_test_notifs

	__sl_test_lgrp_sysfs_parent_set "${ldev_num}" lgrp_sysfs
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "lgrp_sysfs_parent_set failed [${rtn}]"
		return ${rtn}
	fi

	find_active_cable
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		return ${rtn}
	fi

	lgrp_setup_started=true
	sl_test_info_log "${FUNCNAME}" \
		"lgrp_setup (ldev_num = ${ldev_num}, lgrp_nums = (${lgrp_nums[*]}), settings = ${settings})"
	sl_test_lgrp_setup "${ldev_num}" "${lgrp_nums[*]}" "${settings}"
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "lgrp_setup failed [${rtn}]"
		return ${rtn}
	fi

	sl_test_lgrp_notifs_reg "${ldev_num}" "${lgrp_nums[*]}"
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "lgrp_notifs_reg failed [${rtn}]"
		return ${rtn}
	fi

	sleep 1
	sl_test_lgrp_notifs_remove "${ldev_num}" "${lgrp_nums[*]}"
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "lgrp_notifs_remove failed [${rtn}]"
		return ${rtn}
	fi

	for lgrp_num in "${lgrp_nums[@]}"; do
		physical_jack_num=$(cat "${lgrp_sysfs}/${lgrp_num}/media/jack_num")
		rtn=$?
		if [[ "${rtn}" != 0 ]]; then
			sl_test_error_log "${FUNCNAME}" \
				"jack_num read failed (lgrp_num = ${lgrp_num}) [${rtn}]"
			return ${rtn}
		fi
		if ! [[ "${physical_jack_num}" =~ ^[0-9]+$ ]] || (( physical_jack_num == 0 )); then
			sl_test_error_log "${FUNCNAME}" \
				"invalid physical jack number (lgrp_num = ${lgrp_num}, jack_num = ${physical_jack_num})"
			return 1
		fi

		# Convert the physical jack number to the zero-based debugfs jack index.
		jack_num=${physical_jack_num}
		if (( jack_num >= 201 )); then
			jack_num=$((jack_num - 177))
		elif (( jack_num >= 100 )); then
			jack_num=$((jack_num - 76))
		else
			jack_num=$((jack_num - 1))
		fi
		if (( jack_num < 0 || jack_num >= 32 )); then
			sl_test_error_log "${FUNCNAME}" \
				"physical jack number maps outside the supported jack range (jack_num = ${jack_num})"
			return 1
		fi
		sl_test_info_log "${FUNCNAME}" \
			"(lgrp_num = ${lgrp_num}, physical_jack_num = ${physical_jack_num}, jack_num = ${jack_num})"
		media_jack_nums_unique+=("${jack_num}")
	done

	mapfile -t media_jack_nums < <(printf '%s\n' "${media_jack_nums_unique[@]}" | sort -un)
	sl_test_media_cable_state_set "${ldev_num}" "${media_jack_nums[*]}" fault
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "fault cable state set failed [${rtn}]"
		return ${rtn}
	fi

	furcation=$(cat "${lgrp_sysfs}/${lgrp_nums[0]}/config/furcation")
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "furcation read failed [${rtn}]"
		return ${rtn}
	fi

	__sl_test_set_links_from_furcation "${furcation}" link_nums
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "set_links_from_furcation failed [${rtn}]"
		return ${rtn}
	fi

	sl_test_feature_set media "${ldev_num}" "${media_jack_nums[*]}" cable_state on
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "feature_set failed [${rtn}]"
		return ${rtn}
	fi

	sl_test_link_up "${ldev_num}" "${lgrp_nums[*]}" "${link_nums[*]}"
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "link_up failed [${rtn}]"
		return ${rtn}
	fi

	sl_test_lgrp_links_notif_wait "${ldev_num}" "${lgrp_nums[*]}" \
		"link-up-fail" "${LINK_NOTIF_TIMEOUT}" sl_test_notifs
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "link-up-fail notification wait failed [${rtn}]"
		return ${rtn}
	fi

	test_verify "${sl_test_notifs}"
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${FUNCNAME}" "notification verification failed [${rtn}]"
		return ${rtn}
	fi

	return 0
}

SCRIPT_NAME=$(basename "$0")

usage="Usage: ${SCRIPT_NAME} [-h | --help] [-b | --brief]"
description=$(cat <<-EOF
${brief}

Options:
-b, --brief Print the brief test description.
-h, --help  This message.
EOF
)

options=$(getopt -o "hb" --long "help,brief" -- "$@")
if [[ "$?" != 0 ]]; then
	sl_test_error_log "${SCRIPT_NAME}" "Incorrect number of arguments"
	echo "${usage}"
	echo "${description}"
	exit 1
fi

eval set -- "${options}"
while true; do
	case "$1" in
		-h | --help)
			echo "${usage}"
			echo "${description}"
			exit 0
			;;
		-b | --brief)
			echo "${brief}"
			exit 0
			;;
		--)
			shift
			break
			;;
		*)
			break
			;;
	esac
done

if [[ "$#" != 0 ]]; then
	sl_test_error_log "${SCRIPT_NAME}" "Incorrect number of arguments"
	echo "${usage}"
	exit 1
fi

sl_test_info_log "${SCRIPT_NAME}" "Starting"
main
main_rtn=$?

if [[ "${main_rtn}" == 0 ]]; then
	sl_test_info_log "${SCRIPT_NAME}" "cleanup"
	test_cleanup
	rtn=$?
	if [[ "${rtn}" != 0 ]]; then
		sl_test_error_log "${SCRIPT_NAME}" "test_cleanup failed [${rtn}]"
		main_rtn=${rtn}
	fi
fi

if [[ "${main_rtn}" != 0 ]]; then
	sl_test_error_log "${SCRIPT_NAME}" "failed [${main_rtn}]"
else
	sl_test_info_log "${SCRIPT_NAME}" "PASSED"
fi

sl_test_info_log "${SCRIPT_NAME}" "exit (main_rtn = ${main_rtn})"
exit "${main_rtn}"
