#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <linux/mutex.h>
#include "haridhaker_queue.h"

#define DEVICE_NAME "haridhaker"
#define CLASS_NAME "haridhaker_class"
#define MAX_DEVICES 1

static int major_number;
static struct class *haridhaker_class = NULL;
static struct device *haridhaker_device = NULL;
static struct cdev haridhaker_cdev;

// Single device instance
static struct circular_queue *queue = NULL;

struct circular_queue {
    char *buffer;      // Circular buffer
    int size;          // Maximum capacity
    int front;         // Read index
    int rear;          // Write index
    int count;         // Current number of elements
    struct mutex lock; // Mutex for synchronization
    wait_queue_head_t read_queue;  // Wait queue for readers
    wait_queue_head_t write_queue; // Wait queue for writers
};

// Initialize queue with given size
static int init_queue(int size)
{
    if (queue) {
        kfree(queue->buffer);
        kfree(queue);
    }
    
    queue = kmalloc(sizeof(struct circular_queue), GFP_KERNEL);
    if (!queue)
        return -ENOMEM;
    
    queue->buffer = kmalloc(size, GFP_KERNEL);
    if (!queue->buffer) {
        kfree(queue);
        return -ENOMEM;
    }
    
    queue->size = size;
    queue->front = 0;
    queue->rear = 0;
    queue->count = 0;
    mutex_init(&queue->lock);
    init_waitqueue_head(&queue->read_queue);
    init_waitqueue_head(&queue->write_queue);
    
    printk(KERN_INFO "Haridhaker Queue: Initialized with size %d\n", size);
    return 0;
}

// Check if queue is empty
static inline int is_empty(void)
{
    return (queue->count == 0);
}

// Check if queue is full
static inline int is_full(void)
{
    return (queue->count == queue->size);
}

// Push data to queue (blocking if full)
// Push data to queue (blocking if full)
static int push_data(const char *user_data, int length)
{
    int i = 0;
    char ch;
    
    mutex_lock(&queue->lock);
    
    // Copy data to circular buffer (handle wrap-around properly)
    for (i = 0; i < length; i++) {
        // Wait if queue is full
        while (is_full()) {
            mutex_unlock(&queue->lock);
            if (wait_event_interruptible(queue->write_queue, !is_full()))
                return -ERESTARTSYS;
            mutex_lock(&queue->lock);
        }
        
        // Copy one byte at a time
        if (copy_from_user(&ch, &user_data[i], 1)) {
            mutex_unlock(&queue->lock);
            return -EFAULT;
        }
        
        queue->buffer[queue->rear] = ch;
        queue->rear = (queue->rear + 1) % queue->size;
        queue->count++;
    }
    
    mutex_unlock(&queue->lock);
    
    // Wake up waiting readers
    wake_up_interruptible(&queue->read_queue);
    
    printk(KERN_INFO "Haridhaker Queue: Pushed %d bytes\n", length);
    return 0;
}

// Pop data from queue (blocking if empty)
static int pop_data(char *user_data, int length)
{
    int i = 0;
    
    mutex_lock(&queue->lock);
    
    // Wait until there's data in queue
    while (is_empty()) {
        mutex_unlock(&queue->lock);
        if (wait_event_interruptible(queue->read_queue, !is_empty()))
            return -ERESTARTSYS;
        mutex_lock(&queue->lock);
    }
    
    // Read data from circular buffer (handle wrap-around properly)
    while (i < length && !is_empty()) {
        if (copy_to_user(&user_data[i], &queue->buffer[queue->front], 1)) {
            mutex_unlock(&queue->lock);
            return -EFAULT;
        }
        queue->front = (queue->front + 1) % queue->size;
        queue->count--;
        i++;
    }
    
    mutex_unlock(&queue->lock);
    
    // Wake up waiting writers
    wake_up_interruptible(&queue->write_queue);
    
    printk(KERN_INFO "Haridhaker Queue: Popped %d bytes\n", i);
    return i; // Return actual bytes read
}

static int device_open(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "Haridhaker Queue: Device opened\n");
    return 0;
}

static int device_release(struct inode *inode, struct file *file)
{
    printk(KERN_INFO "Haridhaker Queue: Device closed\n");
    return 0;
}

static long device_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    int ret = 0;
    int size;
    struct queue_data user_data;
    char *kernel_buffer = NULL;

    switch (cmd) {
        case SET_SIZE_OF_QUEUE:
            if (copy_from_user(&size, (int *)arg, sizeof(int)))
                return -EFAULT;

            if (size <= 0)
                return -EINVAL;

            ret = init_queue(size);
            break;

        case PUSH_DATA:
            if (!queue)
                return -ENOMEM;

            if (copy_from_user(&user_data, (struct queue_data *)arg, sizeof(struct queue_data)))
                return -EFAULT;

            if (user_data.length <= 0 || user_data.length > queue->size)
                return -EINVAL;

            kernel_buffer = kmalloc(user_data.length, GFP_KERNEL);
            if (!kernel_buffer)
                return -ENOMEM;

            if (copy_from_user(kernel_buffer, user_data.data, user_data.length)) {
                kfree(kernel_buffer);
                return -EFAULT;
            }

            ret = push_data(kernel_buffer, user_data.length);
            kfree(kernel_buffer);
            break;

        case POP_DATA:
            if (!queue)
                return -ENOMEM;

            if (copy_from_user(&user_data, (struct queue_data *)arg, sizeof(struct queue_data)))
                return -EFAULT;

            if (user_data.length <= 0)
                return -EINVAL;

            kernel_buffer = kmalloc(user_data.length, GFP_KERNEL);
            if (!kernel_buffer)
                return -ENOMEM;

            memset(kernel_buffer, 0, user_data.length);
            ret = pop_data(kernel_buffer, user_data.length);

            if (ret > 0) {
                if (copy_to_user(user_data.data, kernel_buffer, ret))
                    ret = -EFAULT;
            }

            // Update length with actual bytes read
            if (copy_to_user(&((struct queue_data *)arg)->length, &ret, sizeof(int)))
                ret = -EFAULT;

            kfree(kernel_buffer);
            break;

        default:
            return -ENOTTY;
    }

    return ret;
}

static struct file_operations fops = {
    .owner = THIS_MODULE,
    .open = device_open,
    .release = device_release,
    .unlocked_ioctl = device_ioctl,
};


static int __init haridhaker_init(void)
{
    dev_t dev_num;
    int ret;

    // Allocate major number
    ret = alloc_chrdev_region(&dev_num, 0, MAX_DEVICES, DEVICE_NAME);
    if (ret < 0) {
        printk(KERN_ALERT "Haridhaker Queue: Failed to allocate major number\n");
        return ret;
    }
    major_number = MAJOR(dev_num);

    // Create character device
    cdev_init(&haridhaker_cdev, &fops);
    haridhaker_cdev.owner = THIS_MODULE;

    ret = cdev_add(&haridhaker_cdev, dev_num, 1);
    if (ret < 0) {
        printk(KERN_ALERT "Haridhaker Queue: Failed to add cdev\n");
        unregister_chrdev_region(dev_num, MAX_DEVICES);
        return ret;
    }

    // Create device class
    haridhaker_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(haridhaker_class)) {
        cdev_del(&haridhaker_cdev);
        unregister_chrdev_region(dev_num, MAX_DEVICES);
        return PTR_ERR(haridhaker_class);
    }

    // Create device node
    haridhaker_device = device_create(haridhaker_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(haridhaker_device)) {
        class_destroy(haridhaker_class);
        cdev_del(&haridhaker_cdev);
        unregister_chrdev_region(dev_num, MAX_DEVICES);
        return PTR_ERR(haridhaker_device);
    }

    // Initialize queue with default size
    init_queue(1024);

    printk(KERN_INFO "Haridhaker Queue: Driver loaded with major number %d\n", major_number);
    return 0;
}

static void __exit haridhaker_exit(void)
{
    dev_t dev_num = MKDEV(major_number, 0);

    // Cleanup queue
    if (queue) {
        if (queue->buffer)
            kfree(queue->buffer);
        kfree(queue);
    }

    // Remove device
    device_destroy(haridhaker_class, dev_num);
    class_destroy(haridhaker_class);
    cdev_del(&haridhaker_cdev);
    unregister_chrdev_region(dev_num, MAX_DEVICES);

    printk(KERN_INFO "Haridhaker Queue: Driver unloaded\n");
}

module_init(haridhaker_init);
module_exit(haridhaker_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Haridhaker");
MODULE_DESCRIPTION("Dynamic Circular Queue Char Device Driver for Haridhaker");
MODULE_VERSION("1.0");
