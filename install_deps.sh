#!/bin/bash

# Script to install dependencies for kernel module development

echo "=== Installing Dependencies ==="

# Detect distribution
if [ -f /etc/redhat-release ]; then
    echo "Detected RHEL/CentOS/Rocky/AlmaLinux"
    sudo dnf install -y epel-release
    sudo dnf install -y kernel-devel kernel-headers gcc make elfutils-libelf-devel
    
elif [ -f /etc/debian_version ]; then
    echo "Detected Debian/Ubuntu"
    sudo apt update
    sudo apt install -y linux-headers-$(uname -r) build-essential
    
elif [ -f /etc/fedora-release ]; then
    echo "Detected Fedora"
    sudo dnf install -y kernel-devel kernel-headers gcc make
    
else
    echo "Unknown distribution. Trying common package managers..."
    # Try yum (older RHEL/CentOS)
    if command -v yum &> /dev/null; then
        sudo yum install -y kernel-devel kernel-headers gcc make
    # Try apt (Debian/Ubuntu)
    elif command -v apt &> /dev/null; then
        sudo apt update
        sudo apt install -y linux-headers-$(uname -r) build-essential
    fi
fi

echo "=== Checking Installation ==="

# Check kernel headers
if [ -d "/lib/modules/$(uname -r)/build" ]; then
    echo "✓ Kernel headers found at /lib/modules/$(uname -r)/build"
elif [ -d "/usr/src/kernels/$(uname -r)" ]; then
    echo "✓ Kernel headers found at /usr/src/kernels/$(uname -r)"
elif [ -d "/usr/src/linux-headers-$(uname -r)" ]; then
    echo "✓ Kernel headers found at /usr/src/linux-headers-$(uname -r)"
else
    echo "✗ Kernel headers not found for version: $(uname -r)"
    echo "Please install kernel-devel/kernel-headers package for your kernel"
    exit 1
fi

echo "=== Dependencies installed successfully ==="
