// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define KPD_KEY_SLOTS 64
static DEFINE_MUTEX(kpd_lock);
static unsigned int kpd_press[KPD_KEY_SLOTS];
int kpd_record_key(unsigned int key, bool pressed);
unsigned int kpd_key_press_count(unsigned int key);
int kpd_record_key(unsigned int key,bool pressed){if(key>=KPD_KEY_SLOTS)return -EINVAL;if(pressed){mutex_lock(&kpd_lock);kpd_press[key]++;mutex_unlock(&kpd_lock);}return 0;}
EXPORT_SYMBOL_GPL(kpd_record_key);
unsigned int kpd_key_press_count(unsigned int key){unsigned int n;if(key>=KPD_KEY_SLOTS)return 0;mutex_lock(&kpd_lock);n=kpd_press[key];mutex_unlock(&kpd_lock);return n;}
EXPORT_SYMBOL_GPL(kpd_key_press_count);
static int __init kpd_init(void){return 0;}
static void __exit kpd_exit(void){mutex_lock(&kpd_lock);memset(kpd_press,0,sizeof(kpd_press));mutex_unlock(&kpd_lock);}
module_init(kpd_init);module_exit(kpd_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory keypad event counter helper");
