#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>
#include "haridhaker_queue.h"

#define DRIVER_NAME "/dev/haridhaker"

int main(int argc, char *argv[]) {
    int fd, ret;
    struct queue_data d;
    int bytes_to_read;
    
    if (argc != 2) {
        printf("Usage: %s <bytes_to_read>\n", argv[0]);
        return -1;
    }
    
    bytes_to_read = atoi(argv[1]);
    if (bytes_to_read <= 0) {
        printf("Error: Bytes to read must be positive\n");
        return -1;
    }
    
    d.length = bytes_to_read;
    d.data = malloc(bytes_to_read);
    if (!d.data) {
        perror("malloc failed");
        return -1;
    }
    
    memset(d.data, 0, bytes_to_read);
    
    fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        free(d.data);
        return -1;
    }
    
    ret = ioctl(fd, POP_DATA, &d);
    if (ret < 0) {
        perror("IOCTL POP_DATA failed");
    } else {
        printf("Popped %d bytes from queue: '", d.length);
        fwrite(d.data, 1, d.length, stdout);
        printf("'\n");
    }
    
    free(d.data);
    close(fd);
    return (ret < 0) ? -1 : 0;
}
