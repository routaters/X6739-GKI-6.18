// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#define ATS_PROFILE_NAME_LEN 48
struct ats_profile { struct list_head node; char name[ATS_PROFILE_NAME_LEN]; int threshold; };
static LIST_HEAD(ats_profiles);
static DEFINE_MUTEX(ats_lock);
int adaptive_ts_profile_set(const char *name, int threshold);
int adaptive_ts_profile_get(const char *name, int *threshold);
int adaptive_ts_profile_set(const char *name, int threshold)
{
	struct ats_profile *p;
	if (!name || !*name || strnlen(name, ATS_PROFILE_NAME_LEN) >= ATS_PROFILE_NAME_LEN || threshold < 0 || threshold > 1000) return -EINVAL;
	mutex_lock(&ats_lock);
	list_for_each_entry(p, &ats_profiles, node) {
		if (!strcmp(p->name, name)) { p->threshold = threshold; mutex_unlock(&ats_lock); return 0; }
	}
	p = kzalloc(sizeof(*p), GFP_KERNEL);
	if (!p) { mutex_unlock(&ats_lock); return -ENOMEM; }
	strscpy(p->name, name, sizeof(p->name)); p->threshold = threshold;
	list_add_tail(&p->node, &ats_profiles); mutex_unlock(&ats_lock); return 0;
}
EXPORT_SYMBOL_GPL(adaptive_ts_profile_set);
int adaptive_ts_profile_get(const char *name, int *threshold)
{
	struct ats_profile *p;
	if (!name || !threshold) return -EINVAL;
	mutex_lock(&ats_lock);
	list_for_each_entry(p, &ats_profiles, node) {
		if (!strcmp(p->name, name)) { *threshold = p->threshold; mutex_unlock(&ats_lock); return 0; }
	}
	mutex_unlock(&ats_lock); return -ENOENT;
}
EXPORT_SYMBOL_GPL(adaptive_ts_profile_get);
static int __init adaptive_ts_init(void) { return 0; }
static void __exit adaptive_ts_exit(void)
{
	struct ats_profile *p, *next;
	mutex_lock(&ats_lock);
	list_for_each_entry_safe(p, next, &ats_profiles, node) { list_del(&p->node); kfree(p); }
	mutex_unlock(&ats_lock);
}
module_init(adaptive_ts_init);
module_exit(adaptive_ts_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Adaptive touch profile registry helper");
