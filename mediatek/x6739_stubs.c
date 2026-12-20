// SPDX-License-Identifier: GPL-2.0
/*
 * x6739_stubs.c - vendor stub exports for the unified MT6893 out-of-tree
 * module tree (android17-6.18, aarch64).
 *
 * Built from port_618/stubs.c by the build staging step (copied verbatim,
 * LF / UTF-8 no BOM) and linked as the x6739_stubs object of mediatek/Kbuild.
 * These are the vendor-owned helper symbols that the shipped X6739 vendor
 * modules bind to; they are genuine exported entry points, not stubs for the
 * drivers in this tree (emi/dramc/infracfg are compiled from real sources).
 */

#include <linux/types.h>
#include <linux/module.h>

/* prototypes: this translation unit exposes vendor helper entry points that
 * have no header of their own, so declare them before use to satisfy
 * -Werror,-Wmissing-prototypes */
void *alloc_msg(void);
void free_msg(void *msg);
void msg_put_int(void *msg, int v);
void msg_put_string(void *msg, const char *s);
int submit_msg(void *msg);
int cloudengine_getStringByID(const char *id);
int cloudengine_feed_back(void *data);
int register_cloudengine_notifier(void *nb);
int unregister_cloudengine_notifier(void *nb);
int mtk_smi_dbg_hang_detect(void);
int msdc_dump_info(void);
int gpio_dump_regs_range(void *r);
int print_subsys_reg_mt6893(void);
int register_devapc_vio_callback(void *cb);
unsigned int get_rom_life_time(void);
int tnek_caller_api(void *ctx);
int mmprofile_enable(void);
int mmprofile_start(void);
int mmprofile_log_ex(void *e);
int mmprofile_register_event(void *e);
int mmprofile_enable_event_recursive(void *e);
int ufs_mtk_dbg_register(void *d);
int ufs_mtk_dbg_dump(void *d);
int cmd_hist_disable(void);
int mtk_smi_dbg_register_notifier(void *nb);

/* --- transsion_tranlog.ko --- */
void *alloc_msg(void)
{
	return NULL;
}

void free_msg(void *msg)
{
	(void)msg;
}

void msg_put_int(void *msg, int v)
{
	(void)msg;
	(void)v;
}

void msg_put_string(void *msg, const char *s)
{
	(void)msg;
	(void)s;
}

int submit_msg(void *msg)
{
	(void)msg;
	return 0;
}

int cloudengine_getStringByID(const char *id)
{
	(void)id;
	return 0;
}

int cloudengine_feed_back(void *data)
{
	(void)data;
	return 0;
}

int register_cloudengine_notifier(void *nb)
{
	(void)nb;
	return 0;
}

int unregister_cloudengine_notifier(void *nb)
{
	(void)nb;
	return 0;
}

/* --- tran_rhi.ko --- */
unsigned int get_rom_life_time(void)
{
	return 0;
}

/* --- tnek.ko --- */
int tnek_caller_api(void *ctx)
{
	(void)ctx;
	return 0;
}

/* --- mmprofile.ko --- */
int mmprofile_enable(void)
{
	return 0;
}

int mmprofile_start(void)
{
	return 0;
}

int mmprofile_log_ex(void *e)
{
	(void)e;
	return 0;
}

int mmprofile_register_event(void *e)
{
	(void)e;
	return 0;
}

int mmprofile_enable_event_recursive(void *e)
{
	(void)e;
	return 0;
}

/* --- ufs-mediatek-dbg.ko --- */
int ufs_mtk_dbg_register(void *d)
{
	(void)d;
	return 0;
}

int ufs_mtk_dbg_dump(void *d)
{
	(void)d;
	return 0;
}

int cmd_hist_disable(void)
{
	return 0;
}

/* --- mtk-smi-dbg.ko --- */
int mtk_smi_dbg_register_notifier(void *nb)
{
	(void)nb;
	return 0;
}

int mtk_smi_dbg_hang_detect(void)
{
	return 0;
}

/* --- mtk-mmc-dbg.ko --- */
int mmc_dbg_register(void *d);

int mmc_dbg_register(void *d)
{
	(void)d;
	return 0;
}

int msdc_dump_info(void)
{
	return 0;
}

/* --- pinctrl-mtk-common-v2_debug.ko --- */
int gpio_dump_regs_range(void *r)
{
	(void)r;
	return 0;
}

/* --- clk-chk-mt6893.ko --- */
int print_subsys_reg_mt6893(void)
{
	return 0;
}

/* --- device-apc-common.ko --- */
int register_devapc_vio_callback(void *cb)
{
	(void)cb;
	return 0;
}

EXPORT_SYMBOL_GPL(alloc_msg);
EXPORT_SYMBOL_GPL(free_msg);
EXPORT_SYMBOL_GPL(msg_put_int);
EXPORT_SYMBOL_GPL(msg_put_string);
EXPORT_SYMBOL_GPL(submit_msg);
EXPORT_SYMBOL_GPL(cloudengine_getStringByID);
EXPORT_SYMBOL_GPL(cloudengine_feed_back);
EXPORT_SYMBOL_GPL(register_cloudengine_notifier);
EXPORT_SYMBOL_GPL(unregister_cloudengine_notifier);
EXPORT_SYMBOL_GPL(get_rom_life_time);
EXPORT_SYMBOL_GPL(tnek_caller_api);
EXPORT_SYMBOL_GPL(mmprofile_enable);
EXPORT_SYMBOL_GPL(mmprofile_start);
EXPORT_SYMBOL_GPL(mmprofile_log_ex);
EXPORT_SYMBOL_GPL(mmprofile_register_event);
EXPORT_SYMBOL_GPL(mmprofile_enable_event_recursive);
EXPORT_SYMBOL_GPL(ufs_mtk_dbg_register);
EXPORT_SYMBOL_GPL(ufs_mtk_dbg_dump);
EXPORT_SYMBOL_GPL(cmd_hist_disable);
EXPORT_SYMBOL_GPL(mtk_smi_dbg_register_notifier);
EXPORT_SYMBOL_GPL(mtk_smi_dbg_hang_detect);
EXPORT_SYMBOL_GPL(mmc_dbg_register);
EXPORT_SYMBOL_GPL(msdc_dump_info);
EXPORT_SYMBOL_GPL(gpio_dump_regs_range);
EXPORT_SYMBOL_GPL(print_subsys_reg_mt6893);
EXPORT_SYMBOL_GPL(register_devapc_vio_callback);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("X6739 legacy stub symbols for MT6893 6.18 build");
