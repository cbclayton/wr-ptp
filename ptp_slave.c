/**
 * @file ptp_slave.c
 * @brief Minimal PTP Slave implementation
 */

#include "ptp_types.h"
#include "ptp_net.h"
#include "ptp_messages.h"
#include "ptp_time.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>

static volatile int running = 1;

void signal_handler(int sig __attribute__((unused)))
{
    running = 0;
}

void print_usage(const char *program_name)
{
    printf("Usage: %s [master_ip]\n", program_name);
    printf("  master_ip: IP address of the master machine (default: %s)\n", DEFAULT_MASTER_IP);
    printf("  Example: %s 192.168.1.100\n", program_name);
}

int main(int argc, char *argv[])
{
    struct ptp_config config;
    int event_fd = -1, general_fd = -1;
    struct sockaddr_in master_event_addr;
    char buffer[1024];
    struct sockaddr_in src_addr;
    struct ptp_time recv_time, send_time;
    ssize_t received;
    uint8_t message_type;
    const char *master_ip = DEFAULT_MASTER_IP;
    struct sync_message sync_msg;
    struct delay_req_message delay_req;
    struct delay_resp_message delay_resp;
    struct ptp_stats stats = {0};
    struct ptp_time delay;
    int delay_req_counter = 0;
    
    /* Parse command line arguments */
    if (argc > 1) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        master_ip = argv[1];
    }
    
    printf("PTP Slave will send messages to master at IP: %s\n", master_ip);
    
    /* Initialize configuration */
    memset(&config, 0, sizeof(config));
    config.domainNumber = 0;
    config.eventPort = PTP_SLAVE_EVENT_PORT;      /* Use different ports for slave */
    config.generalPort = PTP_SLAVE_GENERAL_PORT;  /* Use different ports for slave */
    config.state = PTP_STATE_SLAVE;
    config.sequenceId = 1;
    
    /* Set port identity */
    memset(config.portIdentity.clockIdentity, 0xBB, 8);
    config.portIdentity.portNumber = 2;
    
    /* Setup signal handler */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    printf("Starting PTP Slave on ports %d (event) and %d (general)\n",
           config.eventPort, config.generalPort);
    
    /* Initialize sockets */
    if (ptp_socket_init(&config, &event_fd, &general_fd) < 0) {
        fprintf(stderr, "Failed to initialize sockets\n");
        return 1;
    }
    
    /* Create address for sending DELAY_REQ messages to master's event port */
    if (ptp_create_multicast_addr(master_ip, PTP_EVENT_PORT, &master_event_addr) < 0) {
        fprintf(stderr, "Failed to create master event address\n");
        goto cleanup;
    }
    
    printf("PTP Slave running. Press Ctrl+C to stop.\n");
    
    while (running) {
        /* Check for incoming sync messages from master */
        received = ptp_receive_message(event_fd, buffer, sizeof(buffer), &src_addr, &recv_time);
        if (received > 0) {
            if (ptp_parse_message(buffer, received, &message_type) == 0) {
                if (message_type == SYNC_MSG) {
                    stats.sync_received++;
                    memcpy(&sync_msg, buffer, sizeof(sync_msg));
                    printf("Received SYNC message (seq: %d)\n", ntohs(sync_msg.header.sequenceId));
                    
                    /* Send delay request every 5 sync messages */
                    delay_req_counter++;
                    if (delay_req_counter >= 5) {
                        delay_req_counter = 0;
                        
                        if (ptp_create_delay_req_message(&delay_req, &config) == 0) {
                            send_time = get_current_ptp_time();
                            if (ptp_send_message(event_fd, &delay_req, sizeof(delay_req), &master_event_addr) > 0) {
                                stats.delay_req_sent++;
                                printf("Sent DELAY_REQ message (seq: %d)\n", config.sequenceId);
                                config.sequenceId++;
                            }
                        }
                    }
                }
            }
        }
        
        /* Check for incoming delay response messages from master */
        received = ptp_receive_message(general_fd, buffer, sizeof(buffer), &src_addr, &recv_time);
        if (received > 0) {
            if (ptp_parse_message(buffer, received, &message_type) == 0) {
                if (message_type == DELAY_RESP_MSG) {
                    stats.delay_resp_received++;
                    memcpy(&delay_resp, buffer, sizeof(delay_resp));
                    printf("Received DELAY_RESP message\n");
                    
                    /* Calculate delay */
                    delay = ptp_calculate_delay(&sync_msg, &delay_req, &delay_resp, 
                                               &recv_time, &send_time);
                    printf("Calculated delay: %lld.%09lld nanoseconds\n",
                           (long long)(delay.nanoseconds / NS_PER_SEC),
                           (long long)(delay.nanoseconds % NS_PER_SEC));
                }
            }
        }
        
        /* Sleep for 100ms */
        usleep(100000);
    }
    
    printf("\nPTP Slave stopped.\n");
    printf("Statistics:\n");
    printf("  Sync messages received: %llu\n", (unsigned long long)stats.sync_received);
    printf("  Delay requests sent: %llu\n", (unsigned long long)stats.delay_req_sent);
    printf("  Delay responses received: %llu\n", (unsigned long long)stats.delay_resp_received);
    
cleanup:
    ptp_socket_cleanup(event_fd);
    ptp_socket_cleanup(general_fd);
    
    return 0;
}
