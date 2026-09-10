/* SPDX-License-Identifier: GPL-2.0 */
#undef TRACE_SYSTEM
#define TRACE_SYSTEM timekeeping

#if !defined(_TRACE_TIMEKEEPING_H) || defined(TRACE_HEADER_MULTI_READ)
#define _TRACE_TIMEKEEPING_H

#include <linux/tracepoint.h>
#include <linux/timekeeping_types.h>
#include <trace/misc/timekeeping.h>

#if defined(CONFIG_POSIX_AUX_CLOCKS)

TRACE_EVENT(timekeeping_auxclock_deviation,

	TP_PROTO(clockid_t clock, ktime_t deviation),

	TP_ARGS(clock, deviation),

	TP_STRUCT__entry(
		__field( clockid_t,	clock		)
		__field( ktime_t,	deviation	)
	),

	TP_fast_assign(
		__entry->clock		= clock;
		__entry->deviation	= deviation;
	),

	TP_printk("clock=%s deviation=%lldns",
		  decode_clockid(__entry->clock), __entry->deviation)
);

TRACE_EVENT(timekeeping_auxclock_conversion_update,

	TP_PROTO(clockid_t clock, bool clock_valid,
		 ktime_t mono_base, ktime_t aux_base,
		 u32 mono_mult, u32 aux_mult),

	TP_ARGS(clock, clock_valid, mono_base, aux_base, mono_mult, aux_mult),

	TP_STRUCT__entry(
		__field(	clockid_t,			clock		)
		__field(	bool,				clock_valid	)
		__field(	ktime_t,			mono_base	)
		__field(	ktime_t,			aux_base	)
		__field(	u32,				mono_mult	)
		__field(	u32,				aux_mult	)
	),

	TP_fast_assign(
		__entry->clock		= clock;
		__entry->clock_valid	= clock_valid;
		__entry->mono_base	= mono_base;
		__entry->aux_base	= aux_base;
		__entry->mono_mult	= mono_mult;
		__entry->aux_mult	= aux_mult;
	),

	TP_printk("clock=%s valid=%d mono_base=%lld aux_base=%lld mono_mult=%u aux_mult=%u",
		  decode_clockid(__entry->clock), __entry->clock_valid, __entry->mono_base,
		  __entry->aux_base, __entry->mono_mult, __entry->aux_mult)
);

#endif /* CONFIG_POSIX_AUX_CLOCKS */

#endif /*  _TRACE_TIMEKEEPING_H */

/* This part must be outside protection */
#include <trace/define_trace.h>
