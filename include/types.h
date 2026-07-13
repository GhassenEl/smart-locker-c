#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    SLOT_EMPTY = 0,
    SLOT_OCCUPIED,
    SLOT_RESERVED,
    SLOT_OPEN,
    SLOT_FAULT
} SlotState;

typedef enum {
    LOCKER_IDLE = 0,
    LOCKER_SCANNING,
    LOCKER_UNLOCKED,
    LOCKER_TIMEOUT,
    LOCKER_INTRUSION,
    LOCKER_LOCKED_DOWN
} LockerState;

typedef enum {
    ALERT_NONE = 0,
    ALERT_BEEP,
    ALERT_NOTIFY,
    ALERT_ALARM
} AlertLevel;

typedef struct {
    bool qr_present;
    char qr_payload[24];
    bool door_ajar;
    bool vibration;
    float battery_pct;
    uint32_t timestamp_ms;
} SensorSample;

typedef struct {
    uint8_t id;
    SlotState state;
    char owner[20];
    char qr_secret[20];
    uint32_t reserved_until_ms;
} LockerSlot;

typedef struct {
    LockerState state;
    AlertLevel alert;
    uint8_t health_score;
    int8_t active_slot;       /* -1 si aucun */
    uint8_t occupied;
    uint8_t free_slots;
    uint8_t failed_scans;
    bool last_access_ok;
} LockerStatus;

#endif
