// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>

#define LOG_STORE_CAPACITY 128
#define LOG_STORE_ENTRY_LEN 192

struct log_store_entry {
	struct list_head link;
	char text[LOG_STORE_ENTRY_LEN];
};

static LIST_HEAD(log_store_entries);
static DEFINE_MUTEX(log_store_lock);
static unsigned int log_store_count;

int log_store_append(const char *text);

int log_store_append(const char *text)
{
	struct log_store_entry *entry, *oldest;

	if (!text || !*text)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	strscpy(entry->text, text, sizeof(entry->text));
	mutex_lock(&log_store_lock);
	if (log_store_count == LOG_STORE_CAPACITY) {
		oldest = list_first_entry(&log_store_entries,
					  struct log_store_entry, link);
		list_del(&oldest->link);
		kfree(oldest);
		log_store_count--;
	}
	list_add_tail(&entry->link, &log_store_entries);
	log_store_count++;
	mutex_unlock(&log_store_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(log_store_append);

static int __init log_store_init(void)
{
	return 0;
}

static void __exit log_store_exit(void)
{
	struct log_store_entry *entry, *next;

	mutex_lock(&log_store_lock);
	list_for_each_entry_safe(entry, next, &log_store_entries, link) {
		list_del(&entry->link);
		kfree(entry);
	}
	log_store_count = 0;
	mutex_unlock(&log_store_lock);
}

module_init(log_store_init);
module_exit(log_store_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Bounded in-memory boot log registry");
