// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define MMPROFILE_COUNTERS 8
static DEFINE_MUTEX(mmprofile_lock);
static u64 mmprofile_counters[MMPROFILE_COUNTERS];
int mmprofile_add_event(unsigned int event, u64 value);
int mmprofile_read_event(unsigned int event, u64 *value);
int mmprofile_add_event(unsigned int event,u64 value){if(event>=MMPROFILE_COUNTERS)return -EINVAL;mutex_lock(&mmprofile_lock);mmprofile_counters[event]+=value;mutex_unlock(&mmprofile_lock);return 0;}
EXPORT_SYMBOL_GPL(mmprofile_add_event);
int mmprofile_read_event(unsigned int event,u64 *value){if(event>=MMPROFILE_COUNTERS||!value)return -EINVAL;mutex_lock(&mmprofile_lock);*value=mmprofile_counters[event];mutex_unlock(&mmprofile_lock);return 0;}
EXPORT_SYMBOL_GPL(mmprofile_read_event);
static int __init mmprofile_init(void){return 0;}
static void __exit mmprofile_exit(void){mutex_lock(&mmprofile_lock);memset(mmprofile_counters,0,sizeof(mmprofile_counters));mutex_unlock(&mmprofile_lock);}
module_init(mmprofile_init);module_exit(mmprofile_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory bounded MM profiling event counters");
