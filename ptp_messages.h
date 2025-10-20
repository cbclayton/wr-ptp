/**
 * @file ptp_messages.h
 * @brief PTP message creation and handling functions
 */

#ifndef PTP_MESSAGES_H
#define PTP_MESSAGES_H

#include "ptp_types.h"

/* Initialize PTP header */
void ptp_init_header(struct ptp_header *header, uint8_t message_type, 
                    const struct ptp_config *config);

/* Create sync message */
int ptp_create_sync_message(struct sync_message *msg, 
                           const struct ptp_config *config);

/* Create delay request message */
int ptp_create_delay_req_message(struct delay_req_message *msg, 
                                const struct ptp_config *config);

/* Create delay response message */
int ptp_create_delay_resp_message(struct delay_resp_message *msg, 
                                 const struct ptp_config *config,
                                 const struct delay_req_message *req_msg,
                                 const struct ptp_time *recv_time);

/* Parse received message */
int ptp_parse_message(const void *buffer, size_t len, uint8_t *message_type);

/* Print message information */
void ptp_print_message_info(const void *msg, uint8_t message_type);

/* Calculate delay from sync and delay response */
struct ptp_time ptp_calculate_delay(const struct sync_message *sync,
                                   const struct delay_req_message *delay_req,
                                   const struct delay_resp_message *delay_resp,
                                   const struct ptp_time *sync_recv_time,
                                   const struct ptp_time *delay_req_send_time);

#endif /* PTP_MESSAGES_H */

