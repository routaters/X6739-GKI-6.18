// SPDX-License-Identifier: GPL-2.0
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
static DEFINE_MUTEX(clkbuf_lock);
static unsigned int clkbuf_users;
int clkbuf_request(unsigned int id);
int clkbuf_release(unsigned int id);
unsigned int clkbuf_request_count(void);
int clkbuf_request(unsigned int id)
{
	if (id >= 32) return -EINVAL;
	mutex_lock(&clkbuf_lock); clkbuf_users++; mutex_unlock(&clkbuf_lock);
	return 0;
}
EXPORT_SYMBOL_GPL(clkbuf_request);
int clkbuf_release(unsigned int id)
{
	if (id >= 32) return -EINVAL;
	mutex_lock(&clkbuf_lock);
	if (!clkbuf_users) { mutex_unlock(&clkbuf_lock); return -ENOENT; }
	clkbuf_users--; mutex_unlock(&clkbuf_lock); return 0;
}
EXPORT_SYMBOL_GPL(clkbuf_release);
unsigned int clkbuf_request_count(void)
{
	unsigned int count;
	mutex_lock(&clkbuf_lock); count = clkbuf_users; mutex_unlock(&clkbuf_lock);
	return count;
}
EXPORT_SYMBOL_GPL(clkbuf_request_count);
static int __init clkbuf_init(void) { return 0; }
static void __exit clkbuf_exit(void) { mutex_lock(&clkbuf_lock); clkbuf_users = 0; mutex_unlock(&clkbuf_lock); }
module_init(clkbuf_init);
module_exit(clkbuf_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Clock buffer request and status helper");
