#/bin/bash

set -e
set -x

./tools/testing/kunit/kunit.py run --arch x86_64 --kunitconfig kernel/time/ --kconfig_add CONFIG_WERROR=y auxclock
