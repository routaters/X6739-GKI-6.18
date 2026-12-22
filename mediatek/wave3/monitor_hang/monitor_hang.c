// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define HANG_REPORT_LEN 128
static DEFINE_MUTEX(monitor_hang_lock);
static char monitor_hang_report[HANG_REPORT_LEN] = "no report";
static unsigned int monitor_hang_count;
int monitor_hang_record(const char *report);
int monitor_hang_get(char *buffer, size_t length, unsigned int *count);
int monitor_hang_record(const char *report)
{
 if(!report||!*report||strnlen(report,HANG_REPORT_LEN)>=HANG_REPORT_LEN)return -EINVAL;
 mutex_lock(&monitor_hang_lock);strscpy(monitor_hang_report,report,sizeof(monitor_hang_report));monitor_hang_count++;mutex_unlock(&monitor_hang_lock);return 0;
}
EXPORT_SYMBOL_GPL(monitor_hang_record);
int monitor_hang_get(char *buffer,size_t length,unsigned int *count)
{
 if(!buffer||!length||!count)return -EINVAL;
 mutex_lock(&monitor_hang_lock);strscpy(buffer,monitor_hang_report,length);*count=monitor_hang_count;mutex_unlock(&monitor_hang_lock);return 0;
}
EXPORT_SYMBOL_GPL(monitor_hang_get);
static int __init monitor_hang_init(void){return 0;}
static void __exit monitor_hang_exit(void){mutex_lock(&monitor_hang_lock);strscpy(monitor_hang_report,"no report",sizeof(monitor_hang_report));monitor_hang_count=0;mutex_unlock(&monitor_hang_lock);}
module_init(monitor_hang_init);module_exit(monitor_hang_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory hang monitor report helper");
