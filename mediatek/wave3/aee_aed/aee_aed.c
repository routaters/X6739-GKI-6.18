// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#define AEE_EVENT_LEN 128
struct aee_event { struct list_head node; char text[AEE_EVENT_LEN]; };
static LIST_HEAD(aee_events);
static DEFINE_MUTEX(aee_lock);
int aee_aed_record(const char *text);
unsigned int aee_aed_count(void);
int aee_aed_record(const char *text)
{
 struct aee_event *e,*it; unsigned int n=0;
 if(!text||!*text)return -EINVAL;
 e=kzalloc(sizeof(*e),GFP_KERNEL);if(!e)return -ENOMEM;strscpy(e->text,text,sizeof(e->text));
 mutex_lock(&aee_lock);list_for_each_entry(it,&aee_events,node)n++;
 if(n>=64){it=list_first_entry(&aee_events,struct aee_event,node);list_del(&it->node);kfree(it);}
 list_add_tail(&e->node,&aee_events);mutex_unlock(&aee_lock);return 0;
}
EXPORT_SYMBOL_GPL(aee_aed_record);
unsigned int aee_aed_count(void){struct aee_event *e;unsigned int n=0;mutex_lock(&aee_lock);list_for_each_entry(e,&aee_events,node)n++;mutex_unlock(&aee_lock);return n;}
EXPORT_SYMBOL_GPL(aee_aed_count);
static int __init aed_init(void){return 0;}
static void __exit aed_exit(void){struct aee_event *e,*n;mutex_lock(&aee_lock);list_for_each_entry_safe(e,n,&aee_events,node){list_del(&e->node);kfree(e);}mutex_unlock(&aee_lock);}
module_init(aed_init);module_exit(aed_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("Bounded in-memory AEE event registry");
