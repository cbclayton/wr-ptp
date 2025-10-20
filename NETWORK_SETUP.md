# Network Setup Guide for PTP Master-Slave Communication

This guide explains how to run the PTP master and slave on different machines.

## Prerequisites

1. Two machines connected to the same network
2. Both machines have the PTP programs compiled
3. Network connectivity between the machines (ping should work)

## Step 1: Find IP Addresses

On each machine, find its IP address:

**Linux/macOS:**
```bash
ip addr show
# or
ifconfig
```

**Windows:**
```cmd
ipconfig
```

Look for the IP address of your network interface (usually something like `192.168.1.x` or `10.0.0.x`).

## Step 2: Configure Firewall (if needed)

Make sure the following ports are open on both machines:
- **Master**: Ports 319 (event) and 320 (general)
- **Slave**: Ports 321 (event) and 322 (general)

**Linux (using ufw):**
```bash
sudo ufw allow 319
sudo ufw allow 320
sudo ufw allow 321
sudo ufw allow 322
```

**macOS:**
```bash
# Check if firewall is enabled
sudo /usr/libexec/ApplicationFirewall/socketfilterfw --getglobalstate

# If enabled, you may need to allow the programs through System Preferences > Security & Privacy > Firewall
```

## Step 3: Run the Programs

### On the Master Machine (IP: 192.168.1.100)

```bash
# Compile the programs
make clean && make all

# Run master, specifying slave's IP address
./ptp_master 192.168.1.101
```

### On the Slave Machine (IP: 192.168.1.101)

```bash
# Compile the programs
make clean && make all

# Run slave, specifying master's IP address
./ptp_slave 192.168.1.100
```

## Step 4: Verify Communication

You should see output like:

**Master:**
```
PTP Master will send messages to slave at IP: 192.168.1.101
Starting PTP Master on ports 319 (event) and 320 (general)
PTP Master running. Press Ctrl+C to stop.
Sent SYNC message (seq: 1)
Received DELAY_REQ message
Sent DELAY_RESP message
```

**Slave:**
```
PTP Slave will send messages to master at IP: 192.168.1.100
Starting PTP Slave on ports 321 (event) and 322 (general)
PTP Slave running. Press Ctrl+C to stop.
Received SYNC message
Sent DELAY_REQ message (seq: 1)
Received DELAY_RESP message
Calculated delay: 0.000123456 nanoseconds
```

## Troubleshooting

### 1. "No route to host" error
- Check that both machines are on the same network
- Verify IP addresses are correct
- Test connectivity with `ping`

### 2. "Address already in use" error
- Make sure only one instance of each program is running
- Check if another program is using the ports

### 3. No messages received
- Check firewall settings
- Verify IP addresses in command line arguments
- Use `netstat -an | grep :319` to check if ports are listening

### 4. Network latency issues
- For best results, use wired Ethernet connection
- Avoid WiFi for precise timing measurements
- Consider using dedicated network for PTP traffic

## Default IP Addresses

The programs use these default IP addresses (defined in `ptp_types.h`):
- `DEFAULT_MASTER_IP`: 192.168.1.100
- `DEFAULT_SLAVE_IP`: 192.168.1.101

You can change these defaults by editing the constants in `ptp_types.h` and recompiling.

## Command Line Options

Both programs support help:
```bash
./ptp_master --help
./ptp_slave --help
```

## Port Configuration

- **Master Event Port**: 319 (receives DELAY_REQ)
- **Master General Port**: 320 (sends DELAY_RESP)
- **Slave Event Port**: 321 (receives SYNC, sends DELAY_REQ)
- **Slave General Port**: 322 (receives DELAY_RESP)

These can be changed in `ptp_types.h` if needed.
