#undef TRACE_SYSTEM
#define TRACE_SYSTEM schedux

#if !defined(_BINDER_TRACE_H) || defined(TRACE_HEADER_MULTI_READ)
#define _BINDER_TRACE_H

#include <linux/tracepoint.h>

#define BINDER_TRACE_MSG_LEN 32

TRACE_EVENT(binder_print,

	TP_PROTO(const char *buf, int num),

	TP_ARGS(buf, num),

	TP_STRUCT__entry(
		__field(int,	id)
		__array(char,	comm, BINDER_TRACE_MSG_LEN)),

	TP_fast_assign(
		__entry->id			= num;
		memcpy(__entry->comm, buf, BINDER_TRACE_MSG_LEN);),

	TP_printk("%s %d", __entry->comm, __entry->id)
);

#endif

#undef TRACE_INCLUDE_PATH
#define TRACE_INCLUDE_PATH .
#undef TRACE_INCLUDE_FILE
#define TRACE_INCLUDE_FILE binder_trace

#include <trace/define_trace.h>
