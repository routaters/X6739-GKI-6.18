// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define MMSRAM_SLOTS 16
static DEFINE_MUTEX(mmsram_lock);
static unsigned int mmsram_users[MMSRAM_SLOTS];
int mmsram_region_get(unsigned int region);
int mmsram_region_put(unsigned int region);
unsigned int mmsram_region_users(unsigned int region);
int mmsram_region_get(unsigned int region){if(region>=MMSRAM_SLOTS)return -EINVAL;mutex_lock(&mmsram_lock);mmsram_users[region]++;mutex_unlock(&mmsram_lock);return 0;}
EXPORT_SYMBOL_GPL(mmsram_region_get);
int mmsram_region_put(unsigned int region){if(region>=MMSRAM_SLOTS)return -EINVAL;mutex_lock(&mmsram_lock);if(!mmsram_users[region]){mutex_unlock(&mmsram_lock);return -ENOENT;}mmsram_users[region]--;mutex_unlock(&mmsram_lock);return 0;}
EXPORT_SYMBOL_GPL(mmsram_region_put);
unsigned int mmsram_region_users(unsigned int region){unsigned int n;if(region>=MMSRAM_SLOTS)return 0;mutex_lock(&mmsram_lock);n=mmsram_users[region];mutex_unlock(&mmsram_lock);return n;}
EXPORT_SYMBOL_GPL(mmsram_region_users);
static int __init mmsram_init(void){return 0;}
static void __exit mmsram_exit(void){mutex_lock(&mmsram_lock);memset(mmsram_users,0,sizeof(mmsram_users));mutex_unlock(&mmsram_lock);}
module_init(mmsram_init);module_exit(mmsram_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory MMSRAM region usage registry; no memory access");
