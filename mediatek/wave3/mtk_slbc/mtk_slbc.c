// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#define SLBC_NAME_LEN 48
struct slbc_client { struct list_head node; char name[SLBC_NAME_LEN]; };
static LIST_HEAD(slbc_clients);
static DEFINE_MUTEX(slbc_lock);
int mtk_slbc_register_client(const char *name);
int mtk_slbc_unregister_client(const char *name);
unsigned int mtk_slbc_client_count(void);
int mtk_slbc_register_client(const char *name)
{
	struct slbc_client *entry, *item;
	if (!name || !*name || strnlen(name, SLBC_NAME_LEN) >= SLBC_NAME_LEN)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry) return -ENOMEM;
	strscpy(entry->name, name, sizeof(entry->name));
	mutex_lock(&slbc_lock);
	list_for_each_entry(item, &slbc_clients, node) {
		if (!strcmp(item->name, name)) {
			mutex_unlock(&slbc_lock); kfree(entry); return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &slbc_clients);
	mutex_unlock(&slbc_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_slbc_register_client);
int mtk_slbc_unregister_client(const char *name)
{
	struct slbc_client *item, *next;
	if (!name) return -EINVAL;
	mutex_lock(&slbc_lock);
	list_for_each_entry_safe(item, next, &slbc_clients, node) {
		if (!strcmp(item->name, name)) {
			list_del(&item->node); kfree(item); mutex_unlock(&slbc_lock); return 0;
		}
	}
	mutex_unlock(&slbc_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_slbc_unregister_client);
unsigned int mtk_slbc_client_count(void)
{
	struct slbc_client *item;
	unsigned int count = 0;
	mutex_lock(&slbc_lock);
	list_for_each_entry(item, &slbc_clients, node) count++;
	mutex_unlock(&slbc_lock);
	return count;
}
EXPORT_SYMBOL_GPL(mtk_slbc_client_count);
static int __init mtk_slbc_init(void) { return 0; }
static void __exit mtk_slbc_exit(void)
{
	struct slbc_client *item, *next;
	mutex_lock(&slbc_lock);
	list_for_each_entry_safe(item, next, &slbc_clients, node) { list_del(&item->node); kfree(item); }
	mutex_unlock(&slbc_lock);
}
module_init(mtk_slbc_init);
module_exit(mtk_slbc_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SLBC client registry core");
