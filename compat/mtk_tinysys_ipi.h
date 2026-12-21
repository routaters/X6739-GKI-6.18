/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_TINYSYS_IPI_H
#define _MTK_TINYSYS_IPI_H

#include <linux/list.h>
#include <linux/notifier.h>
#include <linux/types.h>

struct mtk_ipi_device {
	const char *name;
	int channel;
	struct list_head node;
	void *priv;
	int (*send)(struct mtk_ipi_device *ipi, const void *data, size_t len);
	int (*recv)(struct mtk_ipi_device *ipi, void *data, size_t len);
	struct blocking_notifier_head recv_nh;
};

int mtk_ipi_register(struct mtk_ipi_device *ipi);
void mtk_ipi_unregister(struct mtk_ipi_device *ipi);
int mtk_ipi_send(struct mtk_ipi_device *ipi, const void *data, size_t len);
int mtk_ipi_recv_match(struct mtk_ipi_device *ipi, void *data, size_t len);

#endif /* _MTK_TINYSYS_IPI_H */
