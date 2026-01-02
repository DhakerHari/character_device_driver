#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>
#include "haridhaker_queue.h"

#define DRIVER_NAME "/dev/haridhaker"

int main(int argc, char *argv[]) {
    int fd, size, ret;
    
    if (argc != 2) {
        printf("Usage: %s <queue_size>\n", argv[0]);
        return -1;
    }
    
    size = atoi(argv[1]);
    if (size <= 0) {
        printf("Error: Queue size must be positive\n");
        return -1;
    }
    
    fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return -1;
    }
    
    ret = ioctl(fd, SET_SIZE_OF_QUEUE, &size);
    if (ret < 0) {
        perror("IOCTL SET_SIZE_OF_QUEUE failed");
        close(fd);
        return -1;
    }
    
    printf("Queue size set to %d successfully\n", size);
    
    close(fd);
    return 0;
}
