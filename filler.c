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
    
    if (argc != 2) {
        printf("Usage: %s <data_to_push>\n", argv[0]);
        return -1;
    }
    
    d.length = strlen(argv[1]); // do not Include null terminator
    d.data = malloc(d.length);
    if (!d.data) {
        perror("malloc failed");
        return -1;
    }
    memcpy(d.data, argv[1], d.length); 
    
    fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        free(d.data);
        return -1;
    }
    
    ret = ioctl(fd, PUSH_DATA, &d);
    if (ret < 0) {
        perror("IOCTL PUSH_DATA failed");
    } else {
        printf("Pushed '%s' (%d bytes) to queue\n", d.data, d.length);
    }
    
    free(d.data);
    close(fd);
    return ret;
}
