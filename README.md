# Haridhaker Dynamic Circular Queue Character Device Driver

A Linux kernel module implementing a dynamic circular queue character device with blocking IOCTL operations.

## 📋 Overview

This project implements a Linux character device driver (`/dev/haridhaker`) that provides a dynamic circular queue (ring buffer) accessible through IOCTL system calls. The driver supports three operations: setting queue size, pushing data, and popping data with blocking behavior.

## ✨ Features

- **Dynamic Circular Queue**: Resizable queue implemented as a ring buffer
- **Blocking Operations**: Reader waits when queue is empty, writer waits when queue is full
- **Thread-Safe**: Proper synchronization using mutexes and wait queues
- **IOCTL Interface**: Three simple IOCTL commands for all operations
- **Kernel Module**: Loadable/unloadable without rebooting
- **User Space Tools**: Example programs to demonstrate usage


## 📁 File Structure
haridhaker_queue_driver/
 ├── haridhaker_queue.c # Kernel module source
 ├── haridhaker_queue.h # IOCTL definitions header
 ├── Makefile # Build configuration
 ├── configurator.c # Set queue size
 ├── filler.c # Push data to queue
 ├── reader.c # Pop data from queue
 ├── install_deps.sh # Dependency installer
 ├── test_runner.sh # Comprehensive test script
 └── README.md # This file

## 🚀 Quick Start

### Prerequisites

```bash
# RHEL 9 / CentOS Stream 9 / Rocky Linux 9 / AlmaLinux 9
sudo dnf install kernel-devel kernel-headers gcc make

# Ubuntu/Debian
sudo apt update
sudo apt install linux-headers-$(uname -r) build-essential
Installation & Testing
bash
# Clone the repository
git clone https://github.com/your-username/haridhaker_queue_driver.git
cd haridhaker_queue_driver

# Make everything executable
chmod +x *.sh

# Install dependencies
sudo ./install_deps.sh

# Run comprehensive test
sudo ./test_runner.sh
🛠️ Manual Build & Test
1. Build the Kernel Module
bash
make clean
make
2. Load the Module
bash
sudo insmod haridhaker_queue.ko
3. Create Device Node
bash
# Get major number
MAJOR=$(grep haridhaker /proc/devices | awk '{print $1}')

# Create device
sudo mknod /dev/haridhaker c $MAJOR 0
sudo chmod 666 /dev/haridhaker
4. Compile Test Programs
bash
gcc -o configurator configurator.c
gcc -o filler filler.c
gcc -o reader reader.c
5. Test the Driver
bash
# Set queue size
./configurator 100

# Push data
./filler "Hello World"

# Pop data
./reader 11

```

📖 IOCTL API Reference Data Structure
struct queue_data {
    int length;     // Length of data
    char *data;     // Pointer to data buffer
};


IOCTL Commands
Command	             Type        Argument        Description
SET_SIZE_OF_QUEUE	  _IOW	       int	           Set queue size (in bytes)
PUSH_DATA	_IOW	    struct       queue_data	   Push data to queue
POP_DATA	_IOR	    struct       queue_data      Pop data from queue
