// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#define SWPM_COUNTERS 16
static DEFINE_MUTEX(swpm_lock);
static u64 swpm_values[SWPM_COUNTERS];
int swpm_pmu_counter_add(unsigned int counter, u64 value);
int swpm_pmu_counter_read(unsigned int counter, u64 *value);
int swpm_pmu_counter_add(unsigned int counter, u64 value)
{
	if (counter >= SWPM_COUNTERS) return -EINVAL;
	mutex_lock(&swpm_lock); swpm_values[counter] += value; mutex_unlock(&swpm_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(swpm_pmu_counter_add);
int swpm_pmu_counter_read(unsigned int counter, u64 *value)
{
	if (counter >= SWPM_COUNTERS || !value) return -EINVAL;
	mutex_lock(&swpm_lock); *value = swpm_values[counter]; mutex_unlock(&swpm_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(swpm_pmu_counter_read);
static int __init mtk_swpm_pmu_init(void) { return 0; }
static void __exit mtk_swpm_pmu_exit(void) { }
module_init(mtk_swpm_pmu_init);
module_exit(mtk_swpm_pmu_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("SWPM ARM PMU software counter registry; no PMU access");
