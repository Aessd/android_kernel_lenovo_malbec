// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2024, The Linux Foundation. All rights reserved.
 * Copyright (c) 2024, Lenovo. All rights reserved.
 */

#include "lenovo_hypersched.h"
#include <linux/version.h>
#include <linux/list.h>
#include <drivers/android/binder_internal.h>
#include <trace/hooks/binder.h>

#define CREATE_TRACE_POINTS
#include "binder_trace.h"

/* Derived from drivers/android/binder.c, it needs to be consistent.*/
enum {
	BINDER_LOOPER_STATE_REGISTERED  = 0x01,
	BINDER_LOOPER_STATE_ENTERED     = 0x02,
	BINDER_LOOPER_STATE_EXITED      = 0x04,
	BINDER_LOOPER_STATE_INVALID     = 0x08,
	BINDER_LOOPER_STATE_WAITING     = 0x10,
	BINDER_LOOPER_STATE_POLL        = 0x20,
};

#define LOOPER_STATE_RUN (BINDER_LOOPER_STATE_ENTERED | BINDER_LOOPER_STATE_REGISTERED)

/* The function is to find the thread.
 * We chose the first from the process.
 * Maybe we can chose the thread with least work */
static struct task_struct *get_current_async_thread(struct binder_proc *proc)
{
	struct rb_node *n = NULL;
	struct binder_thread *thread = NULL;
	struct task_struct *ret_task = NULL;

	if (unlikely(proc->max_threads <= 0))
		return NULL;

	for (n = rb_first(&proc->threads); n != NULL; n = rb_next(n)) {
		thread = rb_entry(n, struct binder_thread, rb_node);
		if ((thread->looper & LOOPER_STATE_RUN) &&
			thread->task && thread->task->__state == TASK_RUNNING) {
			if (ret_task == NULL) {
				ret_task = thread->task;
			}
			if (list_empty(&thread->todo)){
				ret_task = thread->task;
				break;
			}
		}
	}
	return ret_task;
}

static void probe_android_vh_binder_proc_transaction(void *unused, struct task_struct *from,
	struct task_struct *proc_task, struct task_struct *thread_task,
	int debug_id, struct binder_transaction *t, bool pending_async)
{
	bool sync = !(t->flags & TF_ONE_WAY);
	if (unlikely(!hyper_sched_enable))
		return;

	/* oneway */
	if (sync || !t->to_proc)
		return;

	if (test_task_hyper(from)) {
		/* Use binder_proc->android_oem_data1 to count the number of ux async binder.
			It has concurrency issues, so atomic_t is needed. */
		atomic_t *ux_async_count = (atomic_t *)&t->to_proc->android_oem_data1;
		/* Use binder_work->android_oem_data1 to record whether it is ux work. */
		bool *is_ux_work = (bool *)&t->work.android_oem_data1;
		struct lenovo_task_struct *from_ltsk = get_lenovo_task_struct(from);
		if (unlikely(!from_ltsk || !from_ltsk->lsa))
			return;

		atomic_inc(ux_async_count);
		*is_ux_work = true;
		trace_binder_print("ux_async_count++", atomic_read(ux_async_count));

		if (thread_task) {
			if (!test_dynamic_hyper(thread_task, DYNAMIC_HYPER_BINDER_ASYNC)) {
				dynamic_hyper_enqueue(thread_task, DYNAMIC_HYPER_BINDER_ASYNC,
							from_ltsk->lsa->hyper_ux_depth);
				trace_binder_print("async thread todo enqueue", thread_task->pid);
			}
		} else if (atomic_read(ux_async_count) <= 1) {
			/* If there is no thread to do work for async, we will find a thread.
				And set the ux flag on it, so that it can running faster. */
			struct task_struct *todo_task = get_current_async_thread(t->to_proc);
			if (todo_task && !test_dynamic_hyper(todo_task, DYNAMIC_HYPER_BINDER_ASYNC))
			{
				dynamic_hyper_enqueue(todo_task, DYNAMIC_HYPER_BINDER_ASYNC,
							from_ltsk->lsa->hyper_ux_depth);
				trace_binder_print("binder async enqueue", todo_task->pid);
			}
		}
	}
}

static void probe_android_vh_free_oem_binder_struct(void *unused,
	struct binder_transaction *t)
{
	bool *is_ux_work = (bool *)&t->work.android_oem_data1;

	if (unlikely(!hyper_sched_enable))
		return;

	if (*is_ux_work) {
		atomic_t *ux_async_count = NULL;

		*is_ux_work = false;
		if (!t->to_proc)
			return;
		ux_async_count = (atomic_t *)&t->to_proc->android_oem_data1;
		if (atomic_read(ux_async_count)) {
			atomic_dec(ux_async_count);
			trace_binder_print("ux_async_count--", atomic_read(ux_async_count));
		}
	}
}

static void probe_android_vh_binder_buffer_release(void *unused,
	struct binder_proc *proc, struct binder_thread *thread,
	struct binder_buffer *buffer, bool has_transaction)
{
	atomic_t *ux_async_count = NULL;
	if (unlikely(!hyper_sched_enable))
		return;

	if (!proc || !thread)
		return;

	ux_async_count = (atomic_t *)&proc->android_oem_data1;
	if (atomic_read(ux_async_count) == 0) {
		if (test_dynamic_hyper(thread->task, DYNAMIC_HYPER_BINDER_ASYNC)) {
			trace_binder_print("binder async dequeue", thread->task->pid);
			dynamic_hyper_dequeue(thread->task, DYNAMIC_HYPER_BINDER_ASYNC);
		}
	}
}

static void probe_trace_android_vh_binder_wait_for_work(void *unused,
	bool do_proc_work, struct binder_thread *thread, struct binder_proc *proc)
{
	if (unlikely(!hyper_sched_enable))
		return;

	if (!do_proc_work)
		return;

	if (test_dynamic_hyper(thread->task, DYNAMIC_HYPER_BINDER_ASYNC)) {
		trace_binder_print("wait async dequeue", thread->task->pid);
		dynamic_hyper_dequeue(thread->task, DYNAMIC_HYPER_BINDER_ASYNC);
	}
}

int lenovo_hypersched_binder_init(void)
{
	int ret;

	ret = register_trace_android_vh_binder_proc_transaction(
		probe_android_vh_binder_proc_transaction, NULL);
	if (ret)
		goto failed;

	ret = register_trace_android_vh_free_oem_binder_struct(
		probe_android_vh_free_oem_binder_struct, NULL);
	if (ret)
		goto failed;

	ret = register_trace_android_vh_binder_buffer_release(
		probe_android_vh_binder_buffer_release, NULL);
	if (ret)
		goto failed;

	ret = register_trace_android_vh_binder_wait_for_work(
		probe_trace_android_vh_binder_wait_for_work, NULL);
	if (ret)
		goto failed;

	return 0;

failed:
	if (ret)
		printk(KERN_ERR
		       "register lenovo binder schedule hooks failed\n");
	return -EFAULT;
}
