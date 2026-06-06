/* SPDX-License-Identifier: Apache-2.0 */

#ifndef OPENLISA_TYPES_H
#define OPENLISA_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPENLISA_OK 0
#define OPENLISA_ERROR -1
#define OPENLISA_ERROR_BUSY -2
#define OPENLISA_ERROR_TIMEOUT -3
#define OPENLISA_ERROR_UNSUPPORTED -4
#define OPENLISA_ERROR_PARAMETER -5
#define OPENLISA_ERROR_SPECIFIC -6

enum openlisa_power_state {
	OPENLISA_POWER_OFF,
	OPENLISA_POWER_LOW,
	OPENLISA_POWER_FULL,
};

struct openlisa_version {
	uint16_t api;
	uint16_t driver;
};

#define OPENLISA_VERSION_MAJOR_MINOR(major, minor) \
	((((uint16_t)(major)) << 8) | ((uint16_t)(minor)))

#ifdef __cplusplus
}
#endif

#endif /* OPENLISA_TYPES_H */
