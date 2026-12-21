/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_CHARGER_FRAMEWORK_H
#define _MTK_CHARGER_FRAMEWORK_H

#include <linux/notifier.h>

int mtk_charger_notify(unsigned long event, void *data);
int mtk_charger_register_notifier(struct notifier_block *nb);
int mtk_charger_unregister_notifier(struct notifier_block *nb);

#endif /* _MTK_CHARGER_FRAMEWORK_H */
