/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _MTK_DISP_NOTIFY_H
#define _MTK_DISP_NOTIFY_H

#include <linux/notifier.h>

#define MTK_DISP_EARLY_EVENT_BLANK 0x00
#define MTK_DISP_EVENT_BLANK       0x01
#define MTK_DISP_BLANK_UNBLANK     0x00
#define MTK_DISP_BLANK_POWERDOWN   0x01

int mtk_disp_notifier_register(const char *source, struct notifier_block *nb);
int mtk_disp_notifier_unregister(struct notifier_block *nb);
int mtk_disp_notifier_call_chain(unsigned long val, void *v);
int mtk_disp_sub_notifier_register(const char *source, struct notifier_block *nb);
int mtk_disp_sub_notifier_unregister(struct notifier_block *nb);
int mtk_disp_sub_notifier_call_chain(unsigned long val, void *v);

#endif /* _MTK_DISP_NOTIFY_H */
