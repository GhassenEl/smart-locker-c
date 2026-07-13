#include "locker.h"
#include "config.h"
#include <string.h>
#include <stdio.h>

static LockerSlot g_slots[LOCKER_SLOTS];
static int g_nslots;
static uint32_t g_open_since;
static bool g_tracking_open;
static uint8_t g_failed;
static int8_t g_active;
static bool g_lockdown;
static char g_last_qr[24];
static uint32_t g_last_qr_ms;

static void seed_slots(void) {
    g_nslots = LOCKER_SLOTS;
    for (int i = 0; i < g_nslots; i++) {
        g_slots[i].id = (uint8_t)(i + 1);
        g_slots[i].state = SLOT_EMPTY;
        g_slots[i].owner[0] = '\0';
        g_slots[i].qr_secret[0] = '\0';
        g_slots[i].reserved_until_ms = 0;
    }
    /* Casier 3 réservé pour USER-A3 */
    g_slots[2].state = SLOT_RESERVED;
    snprintf(g_slots[2].owner, sizeof(g_slots[2].owner), "Ahmed");
    snprintf(g_slots[2].qr_secret, sizeof(g_slots[2].qr_secret), "LK-USER-A3");
    /* Casiers 1 et 5 occupés */
    g_slots[0].state = SLOT_OCCUPIED;
    snprintf(g_slots[0].owner, sizeof(g_slots[0].owner), "Sara");
    snprintf(g_slots[0].qr_secret, sizeof(g_slots[0].qr_secret), "LK-USER-S1");
    g_slots[4].state = SLOT_OCCUPIED;
    snprintf(g_slots[4].owner, sizeof(g_slots[4].owner), "Youssef");
    snprintf(g_slots[4].qr_secret, sizeof(g_slots[4].qr_secret), "LK-USER-Y5");
}

void locker_init(void) {
    locker_reset();
    seed_slots();
}

void locker_reset(void) {
    g_open_since = 0;
    g_tracking_open = false;
    g_failed = 0;
    g_active = -1;
    g_lockdown = false;
    g_last_qr[0] = '\0';
    g_last_qr_ms = 0;
}

LockerSlot *locker_slots(int *count) {
    if (count) *count = g_nslots;
    return g_slots;
}

const char *locker_state_name(LockerState s) {
    switch (s) {
    case LOCKER_IDLE: return "IDLE";
    case LOCKER_SCANNING: return "SCANNING";
    case LOCKER_UNLOCKED: return "UNLOCKED";
    case LOCKER_TIMEOUT: return "TIMEOUT";
    case LOCKER_INTRUSION: return "INTRUSION";
    case LOCKER_LOCKED_DOWN: return "LOCKDOWN";
    default: return "?";
    }
}

const char *slot_state_name(SlotState s) {
    switch (s) {
    case SLOT_EMPTY: return "EMPTY";
    case SLOT_OCCUPIED: return "OCCUPIED";
    case SLOT_RESERVED: return "RESERVED";
    case SLOT_OPEN: return "OPEN";
    case SLOT_FAULT: return "FAULT";
    default: return "?";
    }
}

static int find_slot_by_qr(const char *qr) {
    for (int i = 0; i < g_nslots; i++) {
        if (g_slots[i].qr_secret[0] && !strcmp(g_slots[i].qr_secret, qr))
            return i;
    }
    return -1;
}

LockerStatus locker_update(const SensorSample *s) {
    LockerStatus st;
    memset(&st, 0, sizeof(st));

    uint8_t occ = 0, free = 0;
    for (int i = 0; i < g_nslots; i++) {
        if (g_slots[i].state == SLOT_EMPTY) free++;
        else if (g_slots[i].state == SLOT_OCCUPIED || g_slots[i].state == SLOT_RESERVED)
            occ++;
    }
    st.occupied = occ;
    st.free_slots = free;
    st.active_slot = g_active;
    st.failed_scans = g_failed;

    LockerState state = LOCKER_IDLE;
    AlertLevel alert = ALERT_NONE;
    int score = 100;
    bool access_ok = false;

    if (g_lockdown || g_failed >= MAX_FAILED_SCANS) {
        g_lockdown = true;
        state = LOCKER_LOCKED_DOWN;
        alert = ALERT_ALARM;
        score -= 40;
    }

    /* Intrusion : porte / vibration sans QR valide */
    if (!g_lockdown && s->door_ajar && g_active < 0) {
        state = LOCKER_INTRUSION;
        alert = ALERT_ALARM;
        score -= 45;
    } else if (!g_lockdown && s->vibration && g_active < 0) {
        state = LOCKER_INTRUSION;
        if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
        score -= 20;
    }

    /* Scan QR */
    if (!g_lockdown && s->qr_present && s->qr_payload[0]) {
        /* anti-doublon même QR dans la fenêtre */
        bool same = (strcmp(g_last_qr, s->qr_payload) == 0) &&
                    (s->timestamp_ms - g_last_qr_ms) < 1500;
        if (!same) {
            snprintf(g_last_qr, sizeof(g_last_qr), "%s", s->qr_payload);
            g_last_qr_ms = s->timestamp_ms;
            state = LOCKER_SCANNING;

            int idx = find_slot_by_qr(s->qr_payload);
            if (idx >= 0) {
                g_active = (int8_t)idx;
                g_slots[idx].state = SLOT_OPEN;
                g_failed = 0;
                access_ok = true;
                state = LOCKER_UNLOCKED;
                if (alert < ALERT_BEEP) alert = ALERT_BEEP;
                /* Attendre l'ouverture physique de la porte */
                g_tracking_open = false;
                g_open_since = s->timestamp_ms;
            } else {
                g_failed++;
                st.failed_scans = g_failed;
                if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
                score -= 10;
                if (g_failed >= MAX_FAILED_SCANS) {
                    g_lockdown = true;
                    state = LOCKER_LOCKED_DOWN;
                    alert = ALERT_ALARM;
                }
            }
        }
    }

    /* Porte ouverte après unlock */
    if (!g_lockdown && g_active >= 0) {
        if (s->door_ajar) {
            if (!g_tracking_open) {
                g_tracking_open = true;
                g_open_since = s->timestamp_ms;
            }
            uint32_t open_ms = s->timestamp_ms - g_open_since;
            state = LOCKER_UNLOCKED;
            if (open_ms >= ACCESS_TIMEOUT_MS) {
                state = LOCKER_TIMEOUT;
                if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
                score -= 15;
            }
        } else if (g_tracking_open) {
            /* refermé → occupe et idle */
            g_slots[g_active].state = SLOT_OCCUPIED;
            g_active = -1;
            g_tracking_open = false;
            state = LOCKER_IDLE;
        } else {
            state = LOCKER_UNLOCKED;
        }
    }

    if (s->battery_pct < BATTERY_WARN_PCT) {
        score -= 15;
        if (alert < ALERT_NOTIFY) alert = ALERT_NOTIFY;
    }

    if (score < 0) score = 0;
    if (score > 100) score = 100;

    st.state = state;
    st.alert = alert;
    st.health_score = (uint8_t)score;
    st.active_slot = g_active;
    st.last_access_ok = access_ok;
    st.failed_scans = g_failed;
    return st;
}
