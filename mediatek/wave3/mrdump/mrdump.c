// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define MRDUMP_REASON_LEN 96
static DEFINE_MUTEX(mrdump_lock);
static char mrdump_reason[MRDUMP_REASON_LEN] = "none";
static unsigned int mrdump_requests;
int mrdump_record_request(const char *reason);
unsigned int mrdump_request_count(void);
int mrdump_record_request(const char *reason)
{
 if(!reason||!*reason||strnlen(reason,MRDUMP_REASON_LEN)>=MRDUMP_REASON_LEN)return -EINVAL;
 mutex_lock(&mrdump_lock);strscpy(mrdump_reason,reason,sizeof(mrdump_reason));mrdump_requests++;mutex_unlock(&mrdump_lock);return 0;
}
EXPORT_SYMBOL_GPL(mrdump_record_request);
unsigned int mrdump_request_count(void){unsigned int count;mutex_lock(&mrdump_lock);count=mrdump_requests;mutex_unlock(&mrdump_lock);return count;}
EXPORT_SYMBOL_GPL(mrdump_request_count);
static int __init mrdump_init(void){return 0;}
static void __exit mrdump_exit(void){mutex_lock(&mrdump_lock);strscpy(mrdump_reason,"none",sizeof(mrdump_reason));mrdump_requests=0;mutex_unlock(&mrdump_lock);}
module_init(mrdump_init);module_exit(mrdump_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory dump request registry; no raw memory access");
