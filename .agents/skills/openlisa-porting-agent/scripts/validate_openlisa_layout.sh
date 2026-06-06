# SPDX-License-Identifier: Apache-2.0

set -eu

root="${1:-$(pwd)}"

required="
CMakeLists.txt
Kconfig
include/openlisa/hal.h
include/openlisa/platform.h
soc/arcs/Kconfig
soc/venusa/Kconfig
port/zephyr/CMakeLists.txt
zephyr/module.yml
"

for path in $required; do
	if [ ! -e "$root/$path" ]; then
		echo "missing: $path" >&2
		exit 1
	fi
done

if grep -R '#include <zephyr/' "$root/include" "$root/src" "$root/soc" >/dev/null 2>&1; then
	echo "RTOS-neutral HAL includes Zephyr headers" >&2
	exit 1
fi

echo "openlisa layout ok"
