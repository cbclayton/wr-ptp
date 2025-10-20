#!/bin/bash

# Test script for minimal PTP implementation
# This script demonstrates running master and slave on different ports

echo "Minimal PTP Test Script"
echo "======================"
echo ""

# Check if executables exist
if [ ! -f "./ptp_master" ] || [ ! -f "./ptp_slave" ]; then
    echo "Error: Executables not found. Please run 'make all' first."
    exit 1
fi

echo "Starting PTP Master in background..."
./ptp_master &
MASTER_PID=$!

# Wait a moment for master to start
sleep 2

echo "Starting PTP Slave..."
echo "Press Ctrl+C to stop both programs"
echo ""

# Start slave in foreground
./ptp_slave &
SLAVE_PID=$!

# Wait for user to stop
wait $SLAVE_PID

echo ""
echo "Stopping PTP Master..."
kill $MASTER_PID 2>/dev/null

echo "Test completed."

