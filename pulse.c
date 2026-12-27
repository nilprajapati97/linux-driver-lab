// SPDX-License-Identifier: GPL-2.0-only
/* Each successful one-byte write records a pulse. */
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/compat.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>
#include "lab.h"

static DEFINE_MUTEX(lock);
static __u32 pulses;

static ssize_t record(struct file *file, const char __user *buf,
		      size_t n, loff_t *offset)
{
	char event;

	if (!n)
		return 0;
	if (n != 1)
		return -EINVAL;
	if (get_user(event, buf))
		return -EFAULT;
	if (event != '+')
		return -EINVAL;
	mutex_lock(&lock);
	pulses = increment(pulses);
	mutex_unlock(&lock);
	return 1;
}

static long control(struct file *file, unsigned int cmd, unsigned long arg)
{
	__u32 snapshot;

	switch (cmd) {
	case LAB_GET:
		mutex_lock(&lock);
		snapshot = pulses;
		mutex_unlock(&lock);
		return put_user(snapshot, (__u32 __user *)arg);
	case LAB_CLEAR:
		if (!(file->f_mode & FMODE_WRITE))
			return -EBADF;
		mutex_lock(&lock);
		pulses = 0;
		mutex_unlock(&lock);
		return 0;
	default:
		return -ENOTTY;
	}
}

static const struct file_operations ops = {
	.owner = THIS_MODULE,
	.write = record,
	.unlocked_ioctl = control,
#ifdef CONFIG_COMPAT
	.compat_ioctl = compat_ptr_ioctl,
#endif
};
static struct miscdevice pulse = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "lab-pulse",
	.fops = &ops,
	.mode = 0600,
};
module_misc_device(pulse);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Bounded pulse counter with an ioctl snapshot");
