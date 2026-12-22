// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#define PRINTK_CTRL_LEVEL_MAX 15
static DEFINE_MUTEX(printk_ctrl_lock);
static unsigned int printk_ctrl_level = 7;
static unsigned int printk_ctrl_lines = 8;
int printk_ctrl_set_level(unsigned int level);
int printk_ctrl_set_lines(unsigned int lines);
unsigned int printk_ctrl_get_level(void);
unsigned int printk_ctrl_get_lines(void);
int printk_ctrl_set_level(unsigned int level)
{
 if(level>PRINTK_CTRL_LEVEL_MAX)return -EINVAL;
 mutex_lock(&printk_ctrl_lock);printk_ctrl_level=level;mutex_unlock(&printk_ctrl_lock);return 0;
}
EXPORT_SYMBOL_GPL(printk_ctrl_set_level);
int printk_ctrl_set_lines(unsigned int lines)
{
 if(lines>64)return -EINVAL;
 mutex_lock(&printk_ctrl_lock);printk_ctrl_lines=lines;mutex_unlock(&printk_ctrl_lock);return 0;
}
EXPORT_SYMBOL_GPL(printk_ctrl_set_lines);
unsigned int printk_ctrl_get_level(void){unsigned int v;mutex_lock(&printk_ctrl_lock);v=printk_ctrl_level;mutex_unlock(&printk_ctrl_lock);return v;}
EXPORT_SYMBOL_GPL(printk_ctrl_get_level);
unsigned int printk_ctrl_get_lines(void){unsigned int v;mutex_lock(&printk_ctrl_lock);v=printk_ctrl_lines;mutex_unlock(&printk_ctrl_lock);return v;}
EXPORT_SYMBOL_GPL(printk_ctrl_get_lines);
static int __init printk_ctrl_init(void){return 0;}
static void __exit printk_ctrl_exit(void){mutex_lock(&printk_ctrl_lock);printk_ctrl_level=7;printk_ctrl_lines=8;mutex_unlock(&printk_ctrl_lock);}
module_init(printk_ctrl_init);module_exit(printk_ctrl_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory printk policy state helper");
