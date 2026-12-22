// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#define HANG_NAME_LEN 48
struct hang_record { struct list_head node; char name[HANG_NAME_LEN]; unsigned int reports; };
static LIST_HEAD(hang_records);
static DEFINE_MUTEX(hang_lock);
int aee_hangdet_report(const char *name);
unsigned int aee_hangdet_count(void);
int aee_hangdet_report(const char *name)
{
 struct hang_record *r,*it;
 if(!name||!*name||strnlen(name,HANG_NAME_LEN)>=HANG_NAME_LEN)return -EINVAL;
 mutex_lock(&hang_lock);
 list_for_each_entry(it,&hang_records,node)if(!strcmp(it->name,name)){it->reports++;mutex_unlock(&hang_lock);return 0;}
 r=kzalloc(sizeof(*r),GFP_KERNEL);if(!r){mutex_unlock(&hang_lock);return -ENOMEM;}
 strscpy(r->name,name,sizeof(r->name));r->reports=1;list_add_tail(&r->node,&hang_records);mutex_unlock(&hang_lock);return 0;
}
EXPORT_SYMBOL_GPL(aee_hangdet_report);
unsigned int aee_hangdet_count(void){struct hang_record *r;unsigned int n=0;mutex_lock(&hang_lock);list_for_each_entry(r,&hang_records,node)n+=r->reports;mutex_unlock(&hang_lock);return n;}
EXPORT_SYMBOL_GPL(aee_hangdet_count);
static int __init aee_hangdet_init(void){return 0;}
static void __exit aee_hangdet_exit(void){struct hang_record *r,*n;mutex_lock(&hang_lock);list_for_each_entry_safe(r,n,&hang_records,node){list_del(&r->node);kfree(r);}mutex_unlock(&hang_lock);}
module_init(aee_hangdet_init);module_exit(aee_hangdet_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory AEE hang report registry");
