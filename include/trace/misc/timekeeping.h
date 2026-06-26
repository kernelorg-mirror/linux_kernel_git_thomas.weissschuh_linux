/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Display helpers for timekeeping structures
 */

#include <uapi/linux/time.h>

TRACE_DEFINE_SYM_LIST(clockid,						\
		{ CLOCK_REALTIME,	"CLOCK_REALTIME"	},	\
		{ CLOCK_MONOTONIC,	"CLOCK_MONOTONIC"	},	\
		{ CLOCK_BOOTTIME,	"CLOCK_BOOTTIME"	},	\
		{ CLOCK_TAI,		"CLOCK_TAI"		},	\
);
#define decode_clockid(_clockid)	__print_sym(_clockid, clockid)
