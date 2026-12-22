// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/string.h>
#include "mdp_drv_mt6893.h"

struct mdp_mt6893_entry {
	struct list_head node;
	const struct mtk_mdp_mt6893_pipeline *pipeline;
};

static DEFINE_MUTEX(mdp_mt6893_lock);
static LIST_HEAD(mdp_mt6893_pipelines);

int mtk_mdp_mt6893_pipeline_register(const struct mtk_mdp_mt6893_pipeline *pipeline)
{
	struct mdp_mt6893_entry *entry, *iter;

	if (!pipeline || !pipeline->name || !pipeline->configure || !pipeline->run)
		return -EINVAL;
	entry = kzalloc(sizeof(*entry), GFP_KERNEL);
	if (!entry)
		return -ENOMEM;
	entry->pipeline = pipeline;
	mutex_lock(&mdp_mt6893_lock);
	list_for_each_entry(iter, &mdp_mt6893_pipelines, node) {
		if (!strcmp(iter->pipeline->name, pipeline->name)) {
			mutex_unlock(&mdp_mt6893_lock);
			kfree(entry);
			return -EEXIST;
		}
	}
	list_add_tail(&entry->node, &mdp_mt6893_pipelines);
	mutex_unlock(&mdp_mt6893_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_mdp_mt6893_pipeline_register);

int mtk_mdp_mt6893_pipeline_unregister(const struct mtk_mdp_mt6893_pipeline *pipeline)
{
	struct mdp_mt6893_entry *entry;

	if (!pipeline)
		return -EINVAL;
	mutex_lock(&mdp_mt6893_lock);
	list_for_each_entry(entry, &mdp_mt6893_pipelines, node) {
		if (entry->pipeline == pipeline) {
			list_del(&entry->node);
			mutex_unlock(&mdp_mt6893_lock);
			kfree(entry);
			return 0;
		}
	}
	mutex_unlock(&mdp_mt6893_lock);
	return -ENOENT;
}
EXPORT_SYMBOL_GPL(mtk_mdp_mt6893_pipeline_unregister);

int mtk_mdp_mt6893_pipeline_query(const char *name,
				  const struct mtk_mdp_mt6893_pipeline **pipeline)
{
	struct mdp_mt6893_entry *entry;
	int ret = -ENODEV;

	if (!name || !pipeline)
		return -EINVAL;
	*pipeline = NULL;
	mutex_lock(&mdp_mt6893_lock);
	list_for_each_entry(entry, &mdp_mt6893_pipelines, node) {
		if (!strcmp(entry->pipeline->name, name)) {
			*pipeline = entry->pipeline;
			ret = 0;
			break;
		}
	}
	mutex_unlock(&mdp_mt6893_lock);
	return ret;
}
EXPORT_SYMBOL_GPL(mtk_mdp_mt6893_pipeline_query);

static int __init mdp_drv_mt6893_init(void)
{
	return 0;
}

static void __exit mdp_drv_mt6893_exit(void)
{
	struct mdp_mt6893_entry *entry, *next;

	mutex_lock(&mdp_mt6893_lock);
	list_for_each_entry_safe(entry, next, &mdp_mt6893_pipelines, node) {
		list_del(&entry->node);
		kfree(entry);
	}
	mutex_unlock(&mdp_mt6893_lock);
}
module_init(mdp_drv_mt6893_init);
module_exit(mdp_drv_mt6893_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 MDP pipeline callback registry interface");
