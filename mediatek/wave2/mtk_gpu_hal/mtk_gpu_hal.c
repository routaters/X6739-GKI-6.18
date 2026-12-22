// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include "mtk_gpu_hal.h"

static DEFINE_MUTEX(gpu_hal_lock);
static const struct mtk_gpu_hal_ops *gpu_ops;
static int gpu_status_show(struct seq_file *m, void *v)
{
	unsigned int freq = 0, volt = 0;
	int ret_f = -ENODEV, ret_v = -ENODEV;
	mutex_lock(&gpu_hal_lock);
	if (gpu_ops && gpu_ops->get_cur_freq) ret_f = gpu_ops->get_cur_freq(&freq);
	if (gpu_ops && gpu_ops->get_cur_volt) ret_v = gpu_ops->get_cur_volt(&volt);
	mutex_unlock(&gpu_hal_lock);
	seq_printf(m, "freq=%u ret=%d volt=%u ret=%d\n", freq, ret_f, volt, ret_v);
	return 0;
}
static int gpu_status_open(struct inode *inode, struct file *file)
{ return single_open(file, gpu_status_show, NULL); }
static const struct proc_ops gpu_proc_ops = {
	.proc_open = gpu_status_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};
int mtk_gpu_hal_register_ops(const struct mtk_gpu_hal_ops *ops)
{
	int ret = 0;
	if (!ops) return -EINVAL;
	mutex_lock(&gpu_hal_lock);
	if (gpu_ops) ret = -EBUSY; else gpu_ops = ops;
	mutex_unlock(&gpu_hal_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_gpu_hal_register_ops);
int mtk_gpu_hal_unregister_ops(const struct mtk_gpu_hal_ops *ops)
{
	int ret = 0;
	mutex_lock(&gpu_hal_lock);
	if (gpu_ops != ops) ret = -ENOENT; else gpu_ops = NULL;
	mutex_unlock(&gpu_hal_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_gpu_hal_unregister_ops);
int mtk_gpu_hal_get_cur_freq(unsigned int *freq)
{
	int ret;
	if (!freq) return -EINVAL;
	mutex_lock(&gpu_hal_lock);
	ret = gpu_ops && gpu_ops->get_cur_freq ? gpu_ops->get_cur_freq(freq) : -ENODEV;
	mutex_unlock(&gpu_hal_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_gpu_hal_get_cur_freq);
int mtk_gpu_hal_get_cur_volt(unsigned int *volt)
{
	int ret;
	if (!volt) return -EINVAL;
	mutex_lock(&gpu_hal_lock);
	ret = gpu_ops && gpu_ops->get_cur_volt ? gpu_ops->get_cur_volt(volt) : -ENODEV;
	mutex_unlock(&gpu_hal_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_gpu_hal_get_cur_volt);
static struct proc_dir_entry *gpu_proc_entry;
static int __init mtk_gpu_hal_init(void)
{
	gpu_proc_entry = proc_create("mtk_gpu_hal", 0444, NULL, &gpu_proc_ops);
	return gpu_proc_entry ? 0 : -ENOMEM;
}
static void __exit mtk_gpu_hal_exit(void) { proc_remove(gpu_proc_entry); }
module_init(mtk_gpu_hal_init);
module_exit(mtk_gpu_hal_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek GPU HAL callback registry");
