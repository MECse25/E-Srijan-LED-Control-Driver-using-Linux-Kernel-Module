/*
 * led_driver.c
 *
 * E-Srijan LED Control Driver using Linux Kernel Module
 *
 * Controls LEDs on the eSrijan DDK v2.1 board via serial communication.
 * Demonstrates: /proc interface, workqueue, kernel timer, delays, serial I/O.
 *
 * Authors:
 *   Manas Patidar       - 251100610001
 *   Saumya Srivastava  - 251100610019
 *   Jinendra Jain      - 251100610027
 *   Athish Sabarish    - 251100610036
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/fcntl.h>

#define PROC_NAME   "led_control"
#define SERIAL_PORT "/dev/ttyUSB0"
#define BUFFER_SIZE 100

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Manas Patidar, Saumya Srivastava, Jinendra Jain, Athish Sabarish");
MODULE_DESCRIPTION("E-Srijan LED Control Driver using Linux Kernel Module");
MODULE_VERSION("1.0");

static struct proc_dir_entry  *proc_entry;
static char                    command_buffer[BUFFER_SIZE];
static struct workqueue_struct *led_wq;
static struct work_struct      led_work;
static struct timer_list       led_timer;
static char                    led_state[8] = "OFF";

/* ── Work handler: runs deferred in kernel thread ── */
static void led_work_function(struct work_struct *work)
{
    struct file *serial_file;
    loff_t pos = 0;

    printk(KERN_INFO "led_ctrl: Processing command: %s\n", command_buffer);

    /* Settle delay before sending */
    msleep(50);

    if (strncmp(command_buffer, "ON", 2) == 0) {
        serial_file = filp_open(SERIAL_PORT, O_WRONLY | O_NOCTTY, 0);
        if (!IS_ERR(serial_file)) {
            kernel_write(serial_file, "ON\n", 3, &pos);
            filp_close(serial_file, NULL);
            strncpy(led_state, "ON", sizeof(led_state) - 1);
            printk(KERN_INFO "led_ctrl: Sent ON to %s\n", SERIAL_PORT);
        } else {
            printk(KERN_ERR "led_ctrl: Failed to open %s\n", SERIAL_PORT);
        }
    } else if (strncmp(command_buffer, "OFF", 3) == 0) {
        serial_file = filp_open(SERIAL_PORT, O_WRONLY | O_NOCTTY, 0);
        if (!IS_ERR(serial_file)) {
            kernel_write(serial_file, "OFF\n", 4, &pos);
            filp_close(serial_file, NULL);
            strncpy(led_state, "OFF", sizeof(led_state) - 1);
            printk(KERN_INFO "led_ctrl: Sent OFF to %s\n", SERIAL_PORT);
        } else {
            printk(KERN_ERR "led_ctrl: Failed to open %s\n", SERIAL_PORT);
        }
    } else {
        printk(KERN_INFO "led_ctrl: Unknown command\n");
    }

    msleep(500);
}

/* ── Timer callback: fires every 5 seconds ── */
static void timer_callback(struct timer_list *t)
{
    printk(KERN_INFO "led_ctrl: [TIMER] Monitoring LED — state=%s\n", led_state);
    mod_timer(&led_timer, jiffies + msecs_to_jiffies(5000));
}

/* ── /proc write: user sends ON or OFF ── */
static ssize_t proc_write(struct file *file, const char __user *buffer,
                           size_t count, loff_t *pos)
{
    if (count > BUFFER_SIZE - 1)
        count = BUFFER_SIZE - 1;
    if (copy_from_user(command_buffer, buffer, count))
        return -EFAULT;
    command_buffer[count] = '\0';
    if (count > 0 && command_buffer[count - 1] == '\n')
        command_buffer[count - 1] = '\0';
    printk(KERN_INFO "led_ctrl: /proc write received: %s\n", command_buffer);
    queue_work(led_wq, &led_work);
    return count;
}

/* ── /proc read: returns current LED state ── */
static ssize_t proc_read(struct file *file, char __user *buffer,
                          size_t count, loff_t *pos)
{
    char status[64];
    int  len = snprintf(status, sizeof(status),
                        "LED State: %s\nSerial Port: %s\n",
                        led_state, SERIAL_PORT);
    return simple_read_from_buffer(buffer, count, pos, status, len);
}

static const struct proc_ops proc_fops = {
    .proc_read  = proc_read,
    .proc_write = proc_write,
};

/* ── Module init ── */
static int __init led_driver_init(void)
{
    printk(KERN_INFO "led_ctrl: LED Driver Loaded\n");

    proc_entry = proc_create(PROC_NAME, 0666, NULL, &proc_fops);
    if (!proc_entry) {
        printk(KERN_ERR "led_ctrl: Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }

    led_wq = create_singlethread_workqueue("led_wq");
    if (!led_wq) {
        remove_proc_entry(PROC_NAME, NULL);
        return -ENOMEM;
    }
    INIT_WORK(&led_work, led_work_function);

    timer_setup(&led_timer, timer_callback, 0);
    mod_timer(&led_timer, jiffies + msecs_to_jiffies(5000));

    printk(KERN_INFO "led_ctrl: /proc/%s ready\n", PROC_NAME);
    printk(KERN_INFO "led_ctrl: Usage: echo ON > /proc/%s\n", PROC_NAME);
    return 0;
}

/* ── Module exit ── */
static void __exit led_driver_exit(void)
{
    timer_delete_sync(&led_timer);
    flush_workqueue(led_wq);
    destroy_workqueue(led_wq);
    remove_proc_entry(PROC_NAME, NULL);
    printk(KERN_INFO "led_ctrl: LED Driver Removed\n");
}

module_init(led_driver_init);
module_exit(led_driver_exit);
