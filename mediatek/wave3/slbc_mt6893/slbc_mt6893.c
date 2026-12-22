// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/string.h>
static const char slbc_mt6893_name[] = "mt6893-slbc-helper";
const char *slbc_mt6893_get_name(void);
int slbc_mt6893_validate_client_id(unsigned int id);
const char *slbc_mt6893_get_name(void) { return slbc_mt6893_name; }
EXPORT_SYMBOL_GPL(slbc_mt6893_get_name);
int slbc_mt6893_validate_client_id(unsigned int id) { return id < 64 ? 0 : -EINVAL; }
EXPORT_SYMBOL_GPL(slbc_mt6893_validate_client_id);
static int __init slbc_mt6893_init(void) { return 0; }
static void __exit slbc_mt6893_exit(void) { }
module_init(slbc_mt6893_init);
module_exit(slbc_mt6893_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MT6893 SLBC helper operations interface");
