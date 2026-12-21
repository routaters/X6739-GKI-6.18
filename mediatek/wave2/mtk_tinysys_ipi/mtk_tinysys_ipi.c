// SPDX-License-Identifier: GPL-2.0-only
#include <linux/errno.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>

#include "mtk_tinysys_ipi.h"

static LIST_HEAD(ipi_devices);
static DEFINE_MUTEX(ipi_devices_lock);

int mtk_ipi_register(struct mtk_ipi_device *ipi)
{
	struct mtk_ipi_device *entry;

	if (!ipi || !ipi->name || ipi->channel < 0)
		return -EINVAL;
	INIT_LIST_HEAD(&ipi->node);
	BLOCKING_INIT_NOTIFIER_HEAD(&ipi->recv_nh);
	mutex_lock(&ipi_devices_lock);
	list_for_each_entry(entry, &ipi_devices, node) {
		if (entry->channel == ipi->channel) {
			mutex_unlock(&ipi_devices_lock);
			return -EBUSY;
		}
	}
	if (!ipi->send || !ipi->recv) {
		mutex_unlock(&ipi_devices_lock);
		return -ENODEV;
	}
	list_add_tail(&ipi->node, &ipi_devices);
	mutex_unlock(&ipi_devices_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(mtk_ipi_register);

void mtk_ipi_unregister(struct mtk_ipi_device *ipi)
{
	if (!ipi)
		return;
	mutex_lock(&ipi_devices_lock);
	if (!list_empty(&ipi->node))
		list_del_init(&ipi->node);
	mutex_unlock(&ipi_devices_lock);
}
EXPORT_SYMBOL_GPL(mtk_ipi_unregister);

int mtk_ipi_send(struct mtk_ipi_device *ipi, const void *data, size_t len)
{
	if (!ipi || (!data && len))
		return -EINVAL;
	if (!ipi->send)
		return -ENODEV;
	return ipi->send(ipi, data, len);
}
EXPORT_SYMBOL_GPL(mtk_ipi_send);

int mtk_ipi_recv_match(struct mtk_ipi_device *ipi, void *data, size_t len)
{
	if (!ipi || (!data && len))
		return -EINVAL;
	if (!ipi->recv)
		return -ENODEV;
	return ipi->recv(ipi, data, len);
}
EXPORT_SYMBOL_GPL(mtk_ipi_recv_match);

static int __init mtk_tinysys_ipi_init(void)
{
	return 0;
}

static void __exit mtk_tinysys_ipi_exit(void)
{
}

module_init(mtk_tinysys_ipi_init);
module_exit(mtk_tinysys_ipi_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("MediaTek");
MODULE_DESCRIPTION("MediaTek TinySys IPI channel registry");
