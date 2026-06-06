/* SPDX-License-Identifier: Apache-2.0 */

#include <stddef.h>

void *memcpy(void *dest, const void *src, size_t n)
{
	unsigned char *d = dest;
	const unsigned char *s = src;

	for (size_t i = 0; i < n; i++) {
		d[i] = s[i];
	}

	return dest;
}

void *memmove(void *dest, const void *src, size_t n)
{
	unsigned char *d = dest;
	const unsigned char *s = src;

	if ((d == s) || (n == 0U)) {
		return dest;
	}

	if (d < s) {
		for (size_t i = 0; i < n; i++) {
			d[i] = s[i];
		}
	} else {
		for (size_t i = n; i > 0U; i--) {
			d[i - 1U] = s[i - 1U];
		}
	}

	return dest;
}

void *memset(void *dest, int c, size_t n)
{
	unsigned char *d = dest;

	for (size_t i = 0; i < n; i++) {
		d[i] = (unsigned char)c;
	}

	return dest;
}
