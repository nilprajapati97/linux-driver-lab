/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef LAB_H
#define LAB_H
#include <linux/ioctl.h>
#include <linux/types.h>
#define LAB_GET _IOR('L', 1, __u32)
#define LAB_CLEAR _IO('L', 2)

static inline unsigned int increment(unsigned int value)
{
	return value == ~0U ? value : value + 1;
}

/* TMP102, normal mode only. Round half a millidegree away from zero. */
static inline int temperature_mc(unsigned int msb, unsigned int lsb)
{
	int units = (msb << 4) | (lsb >> 4);

	if (units & 0x800)
		units -= 4096;
	return (units * 125 + (units < 0 ? -1 : 1)) / 2;
}
#endif
