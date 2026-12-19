/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _WAVE1_CLK_H
#define _WAVE1_CLK_H

#include <linux/clk.h>
#include <linux/types.h>

/* DTB Clock IDs and Register Bases for MT6893 (X6739) */
#define MT6893_INFRACFG_AO_BASE   0x10001000
#define MT6893_INFRACFG_MEM_BASE  0x10002000
#define MT6893_PERICFG_BASE       0x10003000

/* Fixed clock phandles from dtb_flat_0_64.dtb */
#define CLK_PHANDLE_CLK26M        0x0a
#define CLK_PHANDLE_CLK13M        0x4b
#define CLK_PHANDLE_CLK_NULL      0x156
#define CLK_PHANDLE_CLK32K        0x157
#define CLK_PHANDLE_ULPOSC        0x158

/* Linux 6.18 CCF helpers */
static inline int wave1_clk_enable_safe(struct clk *clk)
{
    if (!clk || IS_ERR(clk))
        return -EINVAL;
    return clk_prepare_enable(clk);
}

static inline void wave1_clk_disable_safe(struct clk *clk)
{
    if (clk && !IS_ERR(clk))
        clk_disable_unprepare(clk);
}

#endif /* _WAVE1_CLK_H */
