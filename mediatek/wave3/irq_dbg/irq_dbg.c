// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/string.h>
#define IRQ_LABEL_LEN 48
static DEFINE_MUTEX(irq_dbg_lock);
static unsigned int irq_dbg_events;
static char irq_dbg_label[IRQ_LABEL_LEN] = "none";
int irq_dbg_record(unsigned int irq, const char *label);
unsigned int irq_dbg_event_count(void);
int irq_dbg_record(unsigned int irq, const char *label)
{
 if(irq>4095||!label||strnlen(label,IRQ_LABEL_LEN)>=IRQ_LABEL_LEN)return -EINVAL;
 mutex_lock(&irq_dbg_lock);strscpy(irq_dbg_label,label,sizeof(irq_dbg_label));irq_dbg_events++;mutex_unlock(&irq_dbg_lock);return 0;
}
EXPORT_SYMBOL_GPL(irq_dbg_record);
unsigned int irq_dbg_event_count(void){unsigned int n;mutex_lock(&irq_dbg_lock);n=irq_dbg_events;mutex_unlock(&irq_dbg_lock);return n;}
EXPORT_SYMBOL_GPL(irq_dbg_event_count);
static int __init irq_dbg_init(void){return 0;}
static void __exit irq_dbg_exit(void){mutex_lock(&irq_dbg_lock);irq_dbg_events=0;strscpy(irq_dbg_label,"none",sizeof(irq_dbg_label));mutex_unlock(&irq_dbg_lock);}
module_init(irq_dbg_init);module_exit(irq_dbg_exit);
MODULE_LICENSE("GPL");MODULE_DESCRIPTION("In-memory IRQ diagnostic helper");
