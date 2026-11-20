#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
# Copyright 2026 Hewlett Packard Enterprise Development LP

set -eu

usr_dir=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source <(sed -n '/^function print_ald_state {/,/^}/p' "${usr_dir}/slstat")

test_dir=$(mktemp -d)
trap 'rm -rf -- "${test_dir}"' EXIT
LINK_PATH="${test_dir}/link"
cmd=slstat
mkdir -p "${LINK_PATH}/ald"

function assert_output {
        local expected=$1
        local actual
        actual=$(print_ald_state)
        if [ "${actual}" != "${expected}" ] ; then
                printf "Unexpected ALD output:\n%s\nExpected:\n%s\n" "${actual}" "${expected}" >&2
                exit 1
        fi
}

# Inactive states must not read history or the old live attributes.
for state in off no-link failed ; do
        printf "%s\n" "${state}" > "${LINK_PATH}/ald/state"
        assert_output "       ald | state           = ${state}"
done

printf "active\n" > "${LINK_PATH}/ald/state"
printf "none\n" > "${LINK_PATH}/ald/history"
assert_output '       ald | state           = active
           | history = no-history'

cat > "${LINK_PATH}/ald/history" <<'EOF'
0 2026-11-19 22:15:32 200 200 0x03 0x03 0x03 0x03 1
1 2026-11-19 22:14:08 400 200 0x00 0x03 0x03 0x0F 0
EOF
assert_output '       ald | state           = active
           | +-------+---------------------+----------------+------------------------+------------------+------------------+-----------------+
           | | entry | timestamp           | speed (tx/rx)  | degraded lanes (tx/rx) | rx pls available | lp pls available | degrade failure |
           | +-------+---------------------+----------------+------------------------+------------------+------------------+-----------------+
           | | [0]   | 2026-11-19 22:15:32 | 200/200        | 0x03/0x03              | 0x03             | 0x03             | yes             |
           | | [1]   | 2026-11-19 22:14:08 | 400/200        | 0x00/0x03              | 0x03             | 0x0F             | no              |
           | +-------+---------------------+----------------+------------------------+------------------+------------------+-----------------+'

printf "0 2026-11-19 22:15:32 error error error error 0x03 0x03 1\n" > "${LINK_PATH}/ald/history"
output=$(print_ald_state)
[[ "${output}" == *"error/error"*'0x03'*'yes'* ]]

printf "error\n" > "${LINK_PATH}/ald/history"
if print_ald_state > "${test_dir}/out" 2> "${test_dir}/err" ; then
        echo "Invalid history unexpectedly succeeded" >&2
        exit 1
fi
grep -q 'history = error' "${test_dir}/out"
grep -q 'invalid ALD history entry' "${test_dir}/err"

rm "${LINK_PATH}/ald/history"
if print_ald_state > "${test_dir}/out" 2> "${test_dir}/err" ; then
        echo "Missing history unexpectedly succeeded" >&2
        exit 1
fi
grep -q 'history = error' "${test_dir}/out"
test -s "${test_dir}/err"

echo "ALD display tests passed"
