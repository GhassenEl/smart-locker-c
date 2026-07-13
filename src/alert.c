#include "alert.h"
#include <stdio.h>

static AlertLevel g_last = ALERT_NONE;
static uint32_t g_last_ms = 0;

void alert_init(void) {
    g_last = ALERT_NONE;
    g_last_ms = 0;
}

const char *alert_level_name(AlertLevel level) {
    switch (level) {
    case ALERT_NONE: return "NONE";
    case ALERT_BEEP: return "BEEP";
    case ALERT_NOTIFY: return "NOTIFY";
    case ALERT_ALARM: return "ALARM";
    default: return "?";
    }
}

void alert_process(const LockerStatus *st, const SensorSample *s, uint32_t now_ms) {
    if (st->alert == ALERT_NONE) {
        g_last = ALERT_NONE;
        return;
    }
    if (st->alert == g_last && (now_ms - g_last_ms) < 2200) return;
    g_last = st->alert;
    g_last_ms = now_ms;

    switch (st->alert) {
    case ALERT_BEEP:
        printf("  !! BEEP — QR valide, casier #%d ouvert\n",
               st->active_slot >= 0 ? st->active_slot + 1 : 0);
        break;
    case ALERT_NOTIFY:
        if (st->failed_scans)
            printf("  !! NOTIF — QR refuse (echecs=%u) payload='%s'\n",
                   st->failed_scans, s->qr_payload);
        else
            printf("  !! NOTIF — attention casier (score=%u etat)\n",
                   st->health_score);
        break;
    case ALERT_ALARM:
        if (st->state == LOCKER_LOCKED_DOWN)
            printf("  !!! ALARME — LOCKDOWN (trop de QR invalides)\n");
        else
            printf("  !!! ALARME — intrusion / porte forcee (vib=%s)\n",
                   s->vibration ? "oui" : "non");
        break;
    default:
        break;
    }
}
