/**
 * @file ptp_net.c
 * @brief Network implementation for minimal PTP
 */

#include "ptp_net.h"
#include "ptp_time.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
// #include <sys/ioctl.h>
// #include <net/if.h>

int ptp_socket_init(struct ptp_config *config, int *event_fd, int *general_fd)
{
    int sockfd;
    struct sockaddr_in addr;
    int opt = 1;
    
    /* Create event socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("event socket creation failed");
        return -1;
    }
    
    /* Set socket options */
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        close(sockfd);
        return -1;
    }
    
    /* Bind to event port */
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(config->eventPort);
    
    if (bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("event socket bind failed");
        close(sockfd);
        return -1;
    }
    
    *event_fd = sockfd;
    
    /* Create general socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("general socket creation failed");
        close(*event_fd);
        return -1;
    }
    
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        close(sockfd);
        close(*event_fd);
        return -1;
    }
    
    /* Bind to general port */
    addr.sin_port = htons(config->generalPort);
    if (bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("general socket bind failed");
        close(sockfd);
        close(*event_fd);
        return -1;
    }
    
    *general_fd = sockfd;
    
    return 0;
}

int ptp_send_message(int sockfd, const void *msg, size_t len, 
                    const struct sockaddr_in *dest_addr)
{
    ssize_t sent = sendto(sockfd, msg, len, 0, 
                          (struct sockaddr*)dest_addr, sizeof(*dest_addr));
    if (sent < 0) {
        perror("sendto failed");
        return -1;
    }
    return sent;
}

int ptp_receive_message(int sockfd, void *buffer, size_t buffer_size,
                       struct sockaddr_in *src_addr, struct ptp_time *recv_time)
{
    socklen_t addr_len = sizeof(*src_addr);
    ssize_t received;
    
    received = recvfrom(sockfd, buffer, buffer_size, MSG_DONTWAIT,
                       (struct sockaddr*)src_addr, &addr_len);
    
    if (received < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0; /* No data available */
        }
        perror("recvfrom failed");
        return -1;
    }
    
    /* Get receive timestamp */
    if (recv_time) {
        *recv_time = get_current_ptp_time();
    }
    
    return received;
}

int ptp_create_multicast_addr(const char *multicast_ip, uint16_t port, 
                             struct sockaddr_in *addr)
{
    memset(addr, 0, sizeof(*addr));
    addr->sin_family = AF_INET;
    addr->sin_port = htons(port);
    
    if (inet_pton(AF_INET, multicast_ip, &addr->sin_addr) <= 0) {
        fprintf(stderr, "Invalid multicast IP address: %s\n", multicast_ip);
        return -1;
    }
    
    return 0;
}

// Not currently used, but could be used to bind to a specific interface
// Would need to be implemented for non-Linux systems
/*
int ptp_bind_to_interface(int sockfd, const char *interface)
{
    if (!interface) {
        return 0; // No specific interface requested
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_BINDTODEVICE, 
                   interface, strlen(interface)) < 0) {
        perror("setsockopt SO_BINDTODEVICE failed");
        return -1;
    }
    
    return 0;
}
*/

int ptp_set_timestamping(int sockfd)
{
    /* Hardware timestamping not available on all platforms */
    /* For this minimal implementation, we'll use software timestamps */
    /* This is a placeholder - actual implementation would depend on platform */
    (void)sockfd; /* Suppress unused parameter warning */
    return 0;
}

void ptp_socket_cleanup(int sockfd)
{
    if (sockfd >= 0) {
        close(sockfd);
    }
}
