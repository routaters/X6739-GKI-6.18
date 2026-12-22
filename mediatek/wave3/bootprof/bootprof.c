// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>

#define BOOTPROF_CAPACITY 128
#define BOOTPROF_EVENT_LEN 64

struct bootprof_record {
	struct list_head link;
	u64 timestamp_ns;
	char event[BOOTPROF_EVENT_LEN];
};

static LIST_HEAD(bootprof_records);
static DEFINE_MUTEX(bootprof_lock);
static unsigned int bootprof_count;

int bootprof_record_event(const char *event);

int bootprof_record_event(const char *event)
{
	struct bootprof_record *record, *oldest;

	if (!event || !*event)
		return -EINVAL;
	record = kzalloc(sizeof(*record), GFP_KERNEL);
	if (!record)
		return -ENOMEM;
	strscpy(record->event, event, sizeof(record->event));
	record->timestamp_ns = ktime_get_boottime_ns();
	mutex_lock(&bootprof_lock);
	if (bootprof_count == BOOTPROF_CAPACITY) {
		oldest = list_first_entry(&bootprof_records,
					  struct bootprof_record, link);
		list_del(&oldest->link);
		kfree(oldest);
		bootprof_count--;
	}
	list_add_tail(&record->link, &bootprof_records);
	bootprof_count++;
	mutex_unlock(&bootprof_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(bootprof_record_event);

static int __init bootprof_init(void)
{
	return 0;
}

static void __exit bootprof_exit(void)
{
	struct bootprof_record *record, *next;

	mutex_lock(&bootprof_lock);
	list_for_each_entry_safe(record, next, &bootprof_records, link) {
		list_del(&record->link);
		kfree(record);
	}
	bootprof_count = 0;
	mutex_unlock(&bootprof_lock);
}

module_init(bootprof_init);
module_exit(bootprof_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 boot event ring-buffer profiler");
