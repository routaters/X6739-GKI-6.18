/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _CCCI_UTIL_LIB_H
#define _CCCI_UTIL_LIB_H

#include <linux/notifier.h>

int ccci_util_fo_get_md_enable(int md_id);
int ccci_util_get_md_state(int md_id);
int ccci_util_set_md_state(int md_id, int state);
void ccci_util_log_msg(int md_id, const char *fmt, ...);
int ccci_util_register_notifier(struct notifier_block *nb);
int ccci_util_unregister_notifier(struct notifier_block *nb);

#endif
