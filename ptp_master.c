/**
 * @file ptp_master.c
 * @brief Minimal PTP Master implementation
 */

#include "ptp_types.h"
#include "ptp_net.h"
#include "ptp_messages.h"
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
    printf("Usage: %s [slave_ip]\n", program_name);
    printf("  slave_ip: IP address of the slave machine (default: %s)\n", DEFAULT_SLAVE_IP);
    printf("  Example: %s 192.168.1.101\n", program_name);
}

int main(int argc, char *argv[])
{
    struct ptp_config config;
    int event_fd = -1, general_fd = -1;
    struct sockaddr_in slave_event_addr;
    char buffer[1024];
    struct sockaddr_in src_addr;
    struct ptp_time recv_time;
    ssize_t received;
    uint8_t message_type;
    const char *slave_ip = DEFAULT_SLAVE_IP;
    struct delay_req_message delay_req;
    struct delay_resp_message delay_resp;
    struct sync_message sync_msg;
    struct ptp_stats stats = {0};
    
    /* Parse command line arguments */
    if (argc > 1) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        slave_ip = argv[1];
    }
    
    printf("PTP Master will send messages to slave at IP: %s\n", slave_ip);
    
    /* Initialize configuration */
    memset(&config, 0, sizeof(config));
    config.domainNumber = 0;
    config.eventPort = PTP_EVENT_PORT;
    config.generalPort = PTP_GENERAL_PORT;
    config.state = PTP_STATE_MASTER;
    config.sequenceId = 1;
    
    /* Set port identity */
    memset(config.portIdentity.clockIdentity, 0xAA, 8);
    config.portIdentity.portNumber = 1;
    
    /* Setup signal handler */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    printf("Starting PTP Master on ports %d (event) and %d (general)\n",
           config.eventPort, config.generalPort);
    
    /* Initialize sockets */
    if (ptp_socket_init(&config, &event_fd, &general_fd) < 0) {
        fprintf(stderr, "Failed to initialize sockets\n");
        return 1;
    }
    
    /* Create multicast address */
    // if (ptp_create_multicast_addr("224.0.1.129", config.eventPort, &multicast_addr) < 0) {
    //     fprintf(stderr, "Failed to create multicast address\n");
    /* Create address for sending SYNC messages to slave's event port */
    if (ptp_create_multicast_addr(slave_ip, PTP_SLAVE_EVENT_PORT, &slave_event_addr) < 0) {
        fprintf(stderr, "Failed to create slave event address\n");
        goto cleanup;
    }
    
    /* Create address for sending DELAY_RESP messages to slave's general port */
    struct sockaddr_in slave_general_addr;
    if (ptp_create_multicast_addr(slave_ip, PTP_SLAVE_GENERAL_PORT, &slave_general_addr) < 0) {
        fprintf(stderr, "Failed to create slave general address\n");
        goto cleanup;
    }
    
    printf("PTP Master running. Press Ctrl+C to stop.\n");
    
    while (running) {
        /* Send sync message periodically */
        if (ptp_create_sync_message(&sync_msg, &config) == 0) {
            if (ptp_send_message(event_fd, &sync_msg, sizeof(sync_msg), &slave_event_addr) > 0) {
                stats.sync_sent++;
                printf("Sent SYNC message (seq: %d)\n", config.sequenceId);
                config.sequenceId++;
            }
        }
        
        /* Check for incoming delay request messages */
        received = ptp_receive_message(event_fd, buffer, sizeof(buffer), &src_addr, &recv_time);
        if (received > 0) {
            if (ptp_parse_message(buffer, received, &message_type) == 0) {
                if (message_type == DELAY_REQ_MSG) {
                    stats.delay_req_received++;
                    printf("Received DELAY_REQ message\n");
                    
                    /* Create and send delay response */
                    memcpy(&delay_req, buffer, sizeof(delay_req));
                    if (ptp_create_delay_resp_message(&delay_resp, &config, &delay_req, &recv_time) == 0) {
                        /* Update slave's IP address from the received delay request */
                        slave_general_addr.sin_addr.s_addr = src_addr.sin_addr.s_addr;
                        
                        if (ptp_send_message(general_fd, &delay_resp, sizeof(delay_resp), &slave_general_addr) > 0) {
                            stats.delay_resp_sent++;
                            printf("Sent DELAY_RESP message\n");
                        }
                    }
                }
            }
        }
        
        /* Sleep for 1 second */
        sleep(1);
    }
    
    printf("\nPTP Master stopped.\n");
    printf("Statistics:\n");
    printf("  Sync messages sent: %llu\n", (unsigned long long)stats.sync_sent);
    printf("  Delay requests received: %llu\n", (unsigned long long)stats.delay_req_received);
    printf("  Delay responses sent: %llu\n", (unsigned long long)stats.delay_resp_sent);
    
cleanup:
    ptp_socket_cleanup(event_fd);
    ptp_socket_cleanup(general_fd);
    
    return 0;
}
