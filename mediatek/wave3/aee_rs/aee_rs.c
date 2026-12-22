// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define AEE_RS_REASON_LEN 96
static DEFINE_MUTEX(aee_rs_lock);
static char aee_rs_reason[AEE_RS_REASON_LEN] = "none";
int aee_rs_set_reason(const char *reason);
int aee_rs_get_reason(char *buffer, size_t length);
int aee_rs_set_reason(const char *reason)
{
 if(!reason||!*reason||strnlen(reason,AEE_RS_REASON_LEN)>=AEE_RS_REASON_LEN)return -EINVAL;
 mutex_lock(&aee_rs_lock);strscpy(aee_rs_reason,reason,sizeof(aee_rs_reason));mutex_unlock(&aee_rs_lock);return 0;
}
EXPORT_SYMBOL_GPL(aee_rs_set_reason);
int aee_rs_get_reason(char *buffer,size_t length)
{
 if(!buffer||!length)return -EINVAL;
 mutex_lock(&aee_rs_lock);strscpy(buffer,aee_rs_reason,length);mutex_unlock(&aee_rs_lock);return 0;
}
EXPORT_SYMBOL_GPL(aee_rs_get_reason);
static int __init aee_rs_init(void){return 0;}
static void __exit aee_rs_exit(void){mutex_lock(&aee_rs_lock);strscpy(aee_rs_reason,"none",sizeof(aee_rs_reason));mutex_unlock(&aee_rs_lock);}
module_init(aee_rs_init);module_exit(aee_rs_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("AEE restart reason in-memory helper");
