# Minimal PTP Implementation

This directory contains a minimal implementation of the Precision Time Protocol (PTP) that supports only the essential messages: Sync, Delay Request, and Delay Response.

## Overview

This implementation provides a simplified PTP stack focused on the core timing synchronization functionality. It's designed for testing and educational purposes, demonstrating the basic PTP message exchange between a master and slave clock.

## Features

- **Sync Messages**: Master sends periodic sync messages to announce its time
- **Delay Request/Response**: Slave measures network delay using delay request/response mechanism
- **UDP Transport**: Uses UDP multicast for message exchange
- **Basic Timing**: Implements fundamental PTP timing calculations
- **Local Testing**: Designed to run on different ports of the same machine

## Files

- `ptp_types.h` - Core data structures and message definitions
- `ptp_time.h` - Time handling utilities
- `ptp_net.h/.c` - Network socket management
- `ptp_messages.h/.c` - Message creation and parsing
- `ptp_master.c` - PTP Master implementation
- `ptp_slave.c` - PTP Slave implementation
- `Makefile` - Build configuration
- `test_ptp.sh` - Test script to run both master and slave

## Building

```bash
make all
```

This will create two executables:
- `ptp_master` - PTP Master clock
- `ptp_slave` - PTP Slave clock

## Running

### Option 1: Local Testing (Same Machine)
Terminal 1 - Start the Master:
```bash
./ptp_master
```

Terminal 2 - Start the Slave:
```bash
./ptp_slave
```

### Option 2: Network Testing (Different Machines)
For testing between two different machines, see [NETWORK_SETUP.md](NETWORK_SETUP.md) for detailed instructions.

**Quick start:**
```bash
# On master machine (IP: 192.168.1.100)
./ptp_master 192.168.1.101

# On slave machine (IP: 192.168.1.101)  
./ptp_slave 192.168.1.100
```

### Option 3: Automated Testing
Use the provided test script for local testing:
```bash
./test_ptp.sh
```

This script will start both master and slave automatically and stop them when you press Ctrl+C.

## How It Works

1. **Master Operation**:
   - Sends SYNC messages every second on UDP port 319
   - Listens for DELAY_REQ messages
   - Responds with DELAY_RESP messages on UDP port 320

2. **Slave Operation**:
   - Receives SYNC messages from master
   - Sends DELAY_REQ messages every 5 sync cycles
   - Receives DELAY_RESP messages
   - Calculates network delay using the four timestamps

3. **Delay Calculation**:
   ```
   delay = ((t2 - t1) + (t4 - t3)) / 2
   ```
   Where:
   - t1 = SYNC send time (from master)
   - t2 = SYNC receive time (at slave)
   - t3 = DELAY_REQ send time (from slave)
   - t4 = DELAY_REQ receive time (at master)

## Configuration

The implementation uses these default settings:
- Domain Number: 0
- Event Port: 319 (UDP)
- General Port: 320 (UDP)
- Multicast Address: 224.0.1.129
- Master Clock ID: 0xAAAAAAAAAAAAAAAA
- Slave Clock ID: 0xBBBBBBBBBBBBBBBB

## Limitations

This is a minimal implementation with several limitations:
- No hardware timestamping support
- No authentication
- No Best Master Clock Algorithm (BMCA)
- No clock adjustment/servo
- No management messages
- Simplified error handling
- No configuration file support

## Testing

The implementation is designed for local testing. You can run both master and slave on the same machine using different terminal windows. The programs will exchange PTP messages and display timing information.

## Stopping

Press Ctrl+C in either terminal to stop the programs gracefully.

## Dependencies

- Standard C library
- POSIX sockets
- Linux/Unix system

## License

This code is based on the linuxptp project and follows the same licensing terms.
