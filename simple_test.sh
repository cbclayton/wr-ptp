#!/bin/bash

# Simple test script for minimal PTP implementation
# This script tests the programs individually

echo "Minimal PTP Test Script"
echo "======================"
echo ""

# Check if executables exist
if [ ! -f "./ptp_master" ] || [ ! -f "./ptp_slave" ]; then
    echo "Error: Executables not found. Please run 'make all' first."
    exit 1
fi

echo "Testing PTP Master (will run for 5 seconds)..."
timeout 5s ./ptp_master || echo "Master test completed"

echo ""
echo "Testing PTP Slave (will run for 5 seconds)..."
timeout 5s ./ptp_slave || echo "Slave test completed"

echo ""
echo "Test completed."
