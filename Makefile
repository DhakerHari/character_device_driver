obj-m += haridhaker_queue.o

# Use the running kernel version
KERNEL_VERSION ?= $(shell uname -r)
KDIR ?= /lib/modules/$(KERNEL_VERSION)/build

# Alternative path for some distributions
KERNEL_SRC ?= /usr/src/kernels/$(KERNEL_VERSION)
KERNEL_SRC2 ?= /usr/src/linux-headers-$(KERNEL_VERSION)

# Check which kernel source directory exists
ifeq ($(wildcard $(KDIR)/*),)
    ifeq ($(wildcard $(KERNEL_SRC)/*),)
        KDIR = $(KERNEL_SRC2)
    else
        KDIR = $(KERNEL_SRC)
    endif
endif

PWD := $(shell pwd)

all:
	@echo "Building for kernel: $(KERNEL_VERSION)"
	@echo "Using kernel directory: $(KDIR)"
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f configurator filler reader test_comprehensive

install:
	sudo insmod haridhaker_queue.ko
	@MAJOR=$$(grep haridhaker /proc/devices | awk '{print $$1}'); \
	if [ -n "$$MAJOR" ]; then \
		sudo mknod /dev/haridhaker c $$MAJOR 0; \
		sudo chmod 666 /dev/haridhaker; \
		echo "Device created: /dev/haridhaker with major $$MAJOR"; \
	else \
		echo "Error: Could not get major number"; \
	fi

uninstall:
	sudo rmmod haridhaker_queue 2>/dev/null || true
	sudo rm -f /dev/haridhaker

test: all
	gcc -o configurator configurator.c
	gcc -o filler filler.c
	gcc -o reader reader.c
	gcc -o test_comprehensive test_comprehensive.c -lpthread
