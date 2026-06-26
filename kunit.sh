#/bin/bash

set -e
set -x

./tools/testing/kunit/kunit.py run --arch x86_64 --kunitconfig kernel/time/ \
	--kconfig_add CONFIG_WERROR=y \
	--kconfig_add CONFIG_DEBUG_KERNEL=y \
	--kconfig_add CONFIG_PROVE_LOCKING=y \
	--kconfig_add CONFIG_DEBUG_INFO_DWARF5=y \
	auxclock
