// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define MMC_DEBUG_SLOTS 8
static DEFINE_MUTEX(mmc_dbg_lock);
static unsigned int mmc_dbg_count[MMC_DEBUG_SLOTS];
int mmc_dbg_record(unsigned int slot);
int mmc_dbg_get_count(unsigned int slot, unsigned int *count);
int mmc_dbg_record(unsigned int slot){if(slot>=MMC_DEBUG_SLOTS)return -EINVAL;mutex_lock(&mmc_dbg_lock);mmc_dbg_count[slot]++;mutex_unlock(&mmc_dbg_lock);return 0;}
EXPORT_SYMBOL_GPL(mmc_dbg_record);
int mmc_dbg_get_count(unsigned int slot,unsigned int *count){if(slot>=MMC_DEBUG_SLOTS||!count)return -EINVAL;mutex_lock(&mmc_dbg_lock);*count=mmc_dbg_count[slot];mutex_unlock(&mmc_dbg_lock);return 0;}
EXPORT_SYMBOL_GPL(mmc_dbg_get_count);
static int __init mtk_mmc_dbg_init(void){return 0;}
static void __exit mtk_mmc_dbg_exit(void){mutex_lock(&mmc_dbg_lock);memset(mmc_dbg_count,0,sizeof(mmc_dbg_count));mutex_unlock(&mmc_dbg_lock);}
module_init(mtk_mmc_dbg_init);module_exit(mtk_mmc_dbg_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory MMC diagnostic counters; no controller access");
