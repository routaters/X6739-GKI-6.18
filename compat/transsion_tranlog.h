/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _TRANSSION_TRANLOG_H
#define _TRANSSION_TRANLOG_H

#include <linux/compiler_attributes.h>

__printf(2, 3) int tranlog_write(const char *tag, const char *fmt, ...);

#endif /* _TRANSSION_TRANLOG_H */
