/**
 * @file ptp_messages.c
 * @brief PTP message implementation
 */

#include "ptp_messages.h"
#include "ptp_time.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void ptp_init_header(struct ptp_header *header, uint8_t message_type, 
                    const struct ptp_config *config)
{
    memset(header, 0, sizeof(*header));
    
    header->tsmt = message_type;
    header->ver = PTP_VERSION;
    header->domainNumber = config->domainNumber;
    header->sequenceId = config->sequenceId;
    
    /* Set source port identity */
    memcpy(header->sourcePortIdentity, config->portIdentity.clockIdentity, 8);
    header->sourcePortIdentity[8] = (config->portIdentity.portNumber >> 8) & 0xFF;
    header->sourcePortIdentity[9] = config->portIdentity.portNumber & 0xFF;
}

int ptp_create_sync_message(struct sync_message *msg, 
                           const struct ptp_config *config)
{
    struct ptp_time current_time;
    
    ptp_init_header(&msg->header, SYNC_MSG, config);
    msg->header.messageLength = sizeof(struct sync_message);
    msg->header.logMessageInterval = 0x7f; /* Log interval */
    
    /* Set origin timestamp */
    current_time = get_current_ptp_time();
    msg->originTimestamp = ptp_time_to_timestamp(current_time);
    
    return 0;
}

int ptp_create_delay_req_message(struct delay_req_message *msg, 
                                const struct ptp_config *config)
{
    struct ptp_time current_time;
    
    ptp_init_header(&msg->header, DELAY_REQ_MSG, config);
    msg->header.messageLength = sizeof(struct delay_req_message);
    msg->header.logMessageInterval = 0x7f;
    
    /* Set origin timestamp */
    current_time = get_current_ptp_time();
    msg->originTimestamp = ptp_time_to_timestamp(current_time);
    
    return 0;
}

int ptp_create_delay_resp_message(struct delay_resp_message *msg, 
                                 const struct ptp_config *config,
                                 const struct delay_req_message *req_msg,
                                 const struct ptp_time *recv_time)
{
    ptp_init_header(&msg->header, DELAY_RESP_MSG, config);
    msg->header.messageLength = sizeof(struct delay_resp_message);
    msg->header.sequenceId = req_msg->header.sequenceId;
    msg->header.logMessageInterval = 0x7f;
    
    /* Set receive timestamp */
    msg->receiveTimestamp = ptp_time_to_timestamp(*recv_time);
    
    /* Set requesting port identity */
    memcpy(msg->requestingPortIdentity.clockIdentity, 
           req_msg->header.sourcePortIdentity, 8);
    msg->requestingPortIdentity.portNumber = 
        (req_msg->header.sourcePortIdentity[8] << 8) | 
        req_msg->header.sourcePortIdentity[9];
    
    return 0;
}

int ptp_parse_message(const void *buffer, size_t len, uint8_t *message_type)
{
    const struct ptp_header *header = (const struct ptp_header*)buffer;
    
    if (len < sizeof(struct ptp_header)) {
        return -1; /* Message too short */
    }
    
    *message_type = header->tsmt & 0x0F; /* Extract message type */
    
    return 0;
}

void ptp_print_message_info(const void *msg, uint8_t message_type)
{
    const struct ptp_header *header = (const struct ptp_header*)msg;
    struct ptp_time timestamp;
    
    printf("PTP Message Type: %d\n", message_type);
    printf("Sequence ID: %d\n", ntohs(header->sequenceId));
    printf("Domain Number: %d\n", header->domainNumber);
    
    switch (message_type) {
        case SYNC_MSG: {
            const struct sync_message *sync = (const struct sync_message*)msg;
            timestamp = timestamp_to_ptp_time(sync->originTimestamp);
            printf("Origin Timestamp: %lld.%09lld\n", 
                   (long long)(timestamp.nanoseconds / NS_PER_SEC),
                   (long long)(timestamp.nanoseconds % NS_PER_SEC));
            break;
        }
        case DELAY_REQ_MSG: {
            const struct delay_req_message *delay_req = (const struct delay_req_message*)msg;
            timestamp = timestamp_to_ptp_time(delay_req->originTimestamp);
            printf("Origin Timestamp: %lld.%09lld\n", 
                   (long long)(timestamp.nanoseconds / NS_PER_SEC),
                   (long long)(timestamp.nanoseconds % NS_PER_SEC));
            break;
        }
        case DELAY_RESP_MSG: {
            const struct delay_resp_message *delay_resp = (const struct delay_resp_message*)msg;
            timestamp = timestamp_to_ptp_time(delay_resp->receiveTimestamp);
            printf("Receive Timestamp: %lld.%09lld\n", 
                   (long long)(timestamp.nanoseconds / NS_PER_SEC),
                   (long long)(timestamp.nanoseconds % NS_PER_SEC));
            printf("Requesting Port ID: %d\n", ntohs(delay_resp->requestingPortIdentity.portNumber));
            break;
        }
    }
}

struct ptp_time ptp_calculate_delay(const struct sync_message *sync,
                                   const struct delay_req_message *delay_req __attribute__((unused)),
                                   const struct delay_resp_message *delay_resp,
                                   const struct ptp_time *sync_recv_time,
                                   const struct ptp_time *delay_req_send_time)
{
    struct ptp_time sync_send_time, delay_req_recv_time;
    struct ptp_time delay1, delay2, total_delay;
    
    /* Extract timestamps */
    sync_send_time = timestamp_to_ptp_time(sync->originTimestamp);
    delay_req_recv_time = timestamp_to_ptp_time(delay_resp->receiveTimestamp);
    
    /* Calculate delays */
    delay1 = ptp_time_sub(*sync_recv_time, sync_send_time);
    delay2 = ptp_time_sub(delay_req_recv_time, *delay_req_send_time);
    
    /* Total delay is (delay1 + delay2) / 2 */
    total_delay = ptp_time_add(delay1, delay2);
    total_delay.nanoseconds /= 2;
    
    return total_delay;
}
