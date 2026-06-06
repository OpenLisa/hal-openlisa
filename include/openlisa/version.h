/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_VERSION_H
#define OPENLISA_VERSION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_HAL_VERSION_MAJOR 0
#define OPENLISA_HAL_VERSION_MINOR 1
#define OPENLISA_HAL_VERSION_PATCH 0

struct openlisa_hal_version {
	uint16_t major;
	uint16_t minor;
	uint16_t patch;
};

struct openlisa_hal_version openlisa_hal_get_version(void);

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_VERSION_H */
