#!/bin/bash

echo "=== Enhanced Haridhaker Queue Test ==="

# Build and install
make clean
make
sudo rmmod haridhaker_queue 2>/dev/null || true
sudo insmod haridhaker_queue.ko

# Get major and create device
MAJOR=$(grep haridhaker /proc/devices | awk '{print $1}')
sudo rm -f /dev/haridhaker
sudo mknod /dev/haridhaker c $MAJOR 0
sudo chmod 666 /dev/haridhaker

# Compile with fixes
gcc -o configurator configurator.c
gcc -o filler filler.c
gcc -o reader reader.c

echo ""
echo "Test 1: Basic push/pop"
./configurator 20
./filler "HelloWorld"
./reader 10

echo ""
echo "Test 2: Multiple pushes"
./configurator 30
./filler "FirstMessage"
./filler "SecondMsg"
./filler "Third"
./reader 25

echo ""
echo "Test 3: Blocking test (run in background)"
./reader 15 &
READER_PID=$!
echo "Reader started in background (PID: $READER_PID)"
sleep 2
echo "Now pushing data to unblock..."
./filler "DataForBlockedReader"
wait $READER_PID

echo ""
echo "Test 4: Exact buffer size"
./configurator 10
./filler "123456789"
./reader 9
./filler "ABCDEFGHI"
./reader 9

echo ""
echo "=== Test Complete ==="
echo "Kernel logs:"
sudo dmesg | grep "Haridhaker" | tail -20

# Cleanup
sudo rmmod haridhaker_queue
sudo rm -f /dev/haridhaker
