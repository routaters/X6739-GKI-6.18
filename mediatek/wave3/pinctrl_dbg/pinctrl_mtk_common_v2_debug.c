// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define PINCTRL_GROUP_SLOTS 64
static DEFINE_MUTEX(pinctrl_dbg_lock);
static unsigned int pinctrl_dbg_counts[PINCTRL_GROUP_SLOTS];
int pinctrl_dbg_record_group(unsigned int group);
int pinctrl_dbg_get_count(unsigned int group, unsigned int *count);
int pinctrl_dbg_record_group(unsigned int group){if(group>=PINCTRL_GROUP_SLOTS)return -EINVAL;mutex_lock(&pinctrl_dbg_lock);pinctrl_dbg_counts[group]++;mutex_unlock(&pinctrl_dbg_lock);return 0;}
EXPORT_SYMBOL_GPL(pinctrl_dbg_record_group);
int pinctrl_dbg_get_count(unsigned int group,unsigned int *count){if(group>=PINCTRL_GROUP_SLOTS||!count)return -EINVAL;mutex_lock(&pinctrl_dbg_lock);*count=pinctrl_dbg_counts[group];mutex_unlock(&pinctrl_dbg_lock);return 0;}
EXPORT_SYMBOL_GPL(pinctrl_dbg_get_count);
static int __init pinctrl_dbg_init(void){return 0;}
static void __exit pinctrl_dbg_exit(void){mutex_lock(&pinctrl_dbg_lock);memset(pinctrl_dbg_counts,0,sizeof(pinctrl_dbg_counts));mutex_unlock(&pinctrl_dbg_lock);}
module_init(pinctrl_dbg_init);module_exit(pinctrl_dbg_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory pinctrl diagnostic counters; no register access");
