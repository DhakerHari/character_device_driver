#ifndef _HARIDHAKER_QUEUE_H
#define _HARIDHAKER_QUEUE_H

#include <linux/ioctl.h>

// IOCTL Commands
#define HARIDHAKER_IOCTL_MAGIC 'H'

#define SET_SIZE_OF_QUEUE _IOW(HARIDHAKER_IOCTL_MAGIC, 1, int)
#define PUSH_DATA         _IOW(HARIDHAKER_IOCTL_MAGIC, 2, struct queue_data)
#define POP_DATA          _IOR(HARIDHAKER_IOCTL_MAGIC, 3, struct queue_data)

// Data structure for queue operations
struct queue_data {
    int length;
    char *data;
};

#endif /* _HARIDHAKER_QUEUE_H */
