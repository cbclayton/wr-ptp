/**
 * @file ptp_time.h
 * @brief Time handling utilities for minimal PTP implementation
 */

#ifndef PTP_TIME_H
#define PTP_TIME_H

#include "ptp_types.h"
#include <time.h>

#define NS_PER_SEC 1000000000LL

/* Convert timespec to PTP time */
static inline struct ptp_time timespec_to_ptp_time(struct timespec ts)
{
    struct ptp_time ptp_time;
    ptp_time.nanoseconds = (int64_t)ts.tv_sec * NS_PER_SEC + ts.tv_nsec;
    return ptp_time;
}

/* Convert PTP time to timespec */
static inline struct timespec ptp_time_to_timespec(struct ptp_time ptp_time)
{
    struct timespec ts;
    ts.tv_sec = ptp_time.nanoseconds / NS_PER_SEC;
    ts.tv_nsec = ptp_time.nanoseconds % NS_PER_SEC;
    return ts;
}

/* Get current time as PTP time */
static inline struct ptp_time get_current_ptp_time(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return timespec_to_ptp_time(ts);
}

/* Convert PTP time to timestamp structure */
static inline struct ptp_timestamp ptp_time_to_timestamp(struct ptp_time ptp_time)
{
    struct ptp_timestamp timestamp;
    uint64_t sec = ptp_time.nanoseconds / NS_PER_SEC;
    uint32_t nsec = ptp_time.nanoseconds % NS_PER_SEC;
    
    timestamp.seconds_lsb = sec & 0xFFFFFFFF;
    timestamp.seconds_msb = (sec >> 32) & 0xFFFF;
    timestamp.nanoseconds = nsec;
    
    return timestamp;
}

/* Convert timestamp structure to PTP time */
static inline struct ptp_time timestamp_to_ptp_time(struct ptp_timestamp timestamp)
{
    struct ptp_time ptp_time;
    uint64_t sec = ((uint64_t)timestamp.seconds_msb << 32) | timestamp.seconds_lsb;
    ptp_time.nanoseconds = sec * NS_PER_SEC + timestamp.nanoseconds;
    return ptp_time;
}

/* Add two PTP times */
static inline struct ptp_time ptp_time_add(struct ptp_time a, struct ptp_time b)
{
    struct ptp_time result;
    result.nanoseconds = a.nanoseconds + b.nanoseconds;
    return result;
}

/* Subtract two PTP times */
static inline struct ptp_time ptp_time_sub(struct ptp_time a, struct ptp_time b)
{
    struct ptp_time result;
    result.nanoseconds = a.nanoseconds - b.nanoseconds;
    return result;
}

/* Compare two PTP times */
static inline int ptp_time_cmp(struct ptp_time a, struct ptp_time b)
{
    if (a.nanoseconds == b.nanoseconds) return 0;
    return a.nanoseconds > b.nanoseconds ? 1 : -1;
}

#endif /* PTP_TIME_H */

