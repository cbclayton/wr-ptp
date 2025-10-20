/**
 * @file ptp_types.h
 * @brief Minimal PTP data types and message structures
 * @note Based on IEEE 1588-2019 standard
 */

#ifndef PTP_TYPES_H
#define PTP_TYPES_H

#include <stdint.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>

/* PTP Version */
#define PTP_VERSION 0x02

/* Message Types */
#define SYNC_MSG          0x0
#define DELAY_REQ_MSG     0x1
#define DELAY_RESP_MSG    0x9

/* Port Numbers */
#define PTP_EVENT_PORT    319
#define PTP_GENERAL_PORT  320

/* Slave port numbers for local testing */
#define PTP_SLAVE_EVENT_PORT    321
#define PTP_SLAVE_GENERAL_PORT  322

/* Default IP addresses for network communication */
#define DEFAULT_MASTER_IP       "192.168.1.100"  /* Change this to master's actual IP */
#define DEFAULT_SLAVE_IP        "192.168.1.101"  /* Change this to slave's actual IP */
#define DEFAULT_LOCALHOST_IP    "127.0.0.1"      /* For local testing */

/* PTP Header Structure */
struct ptp_header {
    uint8_t  tsmt;              /* transportSpecific | messageType */
    uint8_t  ver;               /* minorVersionPTP | versionPTP */
    uint16_t messageLength;     /* Message length */
    uint8_t  domainNumber;      /* Domain number */
    uint8_t  reserved1;         /* Reserved */
    uint8_t  flagField[2];     /* Flag field */
    int64_t  correction;        /* Correction field */
    uint32_t reserved2;         /* Reserved */
    uint8_t  sourcePortIdentity[10]; /* Source port identity */
    uint16_t sequenceId;        /* Sequence ID */
    uint8_t  control;          /* Control field */
    int8_t   logMessageInterval; /* Log message interval */
} __attribute__((packed));

/* Timestamp Structure */
struct ptp_timestamp {
    uint16_t seconds_msb;      /* 16 bits */
    uint32_t seconds_lsb;      /* 32 bits = 48 bits total */
    uint32_t nanoseconds;      /* 32 bits */
} __attribute__((packed));

/* Port Identity Structure */
struct ptp_port_identity {
    uint8_t clockIdentity[8];   /* Clock identity */
    uint16_t portNumber;        /* Port number */
} __attribute__((packed));

/* Sync Message */
struct sync_message {
    struct ptp_header header;
    struct ptp_timestamp originTimestamp;
} __attribute__((packed));

/* Delay Request Message */
struct delay_req_message {
    struct ptp_header header;
    struct ptp_timestamp originTimestamp;
} __attribute__((packed));

/* Delay Response Message */
struct delay_resp_message {
    struct ptp_header header;
    struct ptp_timestamp receiveTimestamp;
    struct ptp_port_identity requestingPortIdentity;
} __attribute__((packed));

/* Address structure for UDP */
struct ptp_address {
    struct sockaddr_in addr;
    socklen_t len;
};

/* Time value structure */
struct ptp_time {
    int64_t nanoseconds;
};

/* PTP Node State */
enum ptp_node_state {
    PTP_STATE_MASTER,
    PTP_STATE_SLAVE
};

/* PTP Node Configuration */
struct ptp_config {
    uint8_t domainNumber;
    uint16_t eventPort;
    uint16_t generalPort;
    char *interface;
    enum ptp_node_state state;
    uint16_t sequenceId;
    struct ptp_port_identity portIdentity;
};

/* PTP Statistics */
struct ptp_stats {
    uint64_t sync_sent;
    uint64_t sync_received;
    uint64_t delay_req_sent;
    uint64_t delay_req_received;
    uint64_t delay_resp_sent;
    uint64_t delay_resp_received;
    uint64_t packets_dropped;
};

#endif /* PTP_TYPES_H */

