#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>

#define DEVICE_NAME "fake_time"
#define CLASS_NAME "fake"

static int major;
static struct class* fake_class = NULL;
static struct device* fake_device = NULL;

static ssize_t dev_read(struct file *filep, char *buffer, size_t len, loff_t *offset)
{
    struct timespec64 ts;
    char msg[128];
    int msg_len;

    if (*offset > 0)
        return 0;

    ktime_get_real_ts64(&ts);

    msg_len = snprintf(msg, sizeof(msg),
        "Current kernel time: %lld.%09ld\n",
        (long long)ts.tv_sec,
        ts.tv_nsec);

    if (copy_to_user(buffer, msg, msg_len))
        return -EFAULT;

    *offset = msg_len;
    return msg_len;
}

static struct file_operations fops =
{
    .owner = THIS_MODULE,
    .read = dev_read,
};

static int __init fake_driver_init(void)
{
    printk(KERN_INFO "Fake Time Driver: Initializing\n");

    major = register_chrdev(0, DEVICE_NAME, &fops);
    if (major < 0)
    {
        printk(KERN_ALERT "Failed to register char device\n");
        return major;
    }

    fake_class = class_create(THIS_MODULE);
    if (IS_ERR(fake_class))
    {
        unregister_chrdev(major, DEVICE_NAME);
        return PTR_ERR(fake_class);
    }

    fake_device = device_create(fake_class, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    if (IS_ERR(fake_device))
    {
        class_destroy(fake_class);
        unregister_chrdev(major, DEVICE_NAME);
        return PTR_ERR(fake_device);
    }

    printk(KERN_INFO "Fake device created at /dev/%s\n", DEVICE_NAME);
    return 0;
}

static void __exit fake_driver_exit(void)
{
    device_destroy(fake_class, MKDEV(major, 0));
    class_unregister(fake_class);
    class_destroy(fake_class);
    unregister_chrdev(major, DEVICE_NAME);

    printk(KERN_INFO "Fake Time Driver: Removed\n");
}

module_init(fake_driver_init);
module_exit(fake_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Example");
MODULE_DESCRIPTION("Fake Device Driver that prints current kernel time");