#!/bin/sh

# SPDX-License-Identifier: GPL-2.0
#
# Install git hooks
#

scriptname="${0##*/}"

set -e

BASE_REPO_DIR="$(git rev-parse --show-toplevel 2>/dev/null)"
if [ $? -ne 0 ]
then
	printf '%s: Error! not in a git clone or repo.\n'  "${scriptname}"
	exit 1
fi
GIT_DIR=$(git rev-parse --git-common-dir 2>/dev/null)
if [ ! -d "${GIT_DIR}/hooks" ]
then
	printf '%s: Error! %s/hooks/ not found.\n'  "${scriptname}" "${GIT_DIR}"
	exit 1
fi

cat >"${GIT_DIR}/hooks/pre-commit" <<'EOI'
#!/bin/sh

scriptname="${0##*/}"

errval=0

./contrib/style.sh
if [ $? -ne 0 ] ; then
	errval=1
fi

[ ${errval} -ne 0 ] && exit ${errval}

./contrib/update_package_version.sh
if [ $? -ne 0 ] ; then
	errval=1
fi

exit ${errval}
EOI
chmod +x "${GIT_DIR}/hooks/pre-commit"

printf '%s: The pre-commit git hook was installed successfully.\n'\
	"${scriptname}"
exit 0
