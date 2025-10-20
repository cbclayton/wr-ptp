/**
 * @file ptp_net.h
 * @brief Network handling for minimal PTP implementation
 */

#ifndef PTP_NET_H
#define PTP_NET_H

#include "ptp_types.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

/* Initialize UDP socket for PTP */
int ptp_socket_init(struct ptp_config *config, int *event_fd, int *general_fd);

/* Send PTP message */
int ptp_send_message(int sockfd, const void *msg, size_t len, 
                    const struct sockaddr_in *dest_addr);

/* Receive PTP message */
int ptp_receive_message(int sockfd, void *buffer, size_t buffer_size,
                       struct sockaddr_in *src_addr, struct ptp_time *recv_time);

/* Create multicast address */
int ptp_create_multicast_addr(const char *multicast_ip, uint16_t port, 
                             struct sockaddr_in *addr);

/* Bind socket to interface */
int ptp_bind_to_interface(int sockfd, const char *interface);

/* Set socket options for timestamping */
int ptp_set_timestamping(int sockfd);

/* Cleanup socket */
void ptp_socket_cleanup(int sockfd);

#endif /* PTP_NET_H */

