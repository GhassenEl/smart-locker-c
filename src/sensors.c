#include "sensors.h"
#include "config.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static SimScenario g_sc = SCENARIO_NORMAL;
static uint32_t g_phase;
static float g_battery = 92.0f;

void sensors_init(SimScenario scenario) {
    g_sc = scenario;
    g_phase = 0;
    g_battery = 92.0f;
}

void sensors_set_scenario(SimScenario scenario) {
    sensors_init(scenario);
}

const char *scenario_name(SimScenario s) {
    switch (s) {
    case SCENARIO_NORMAL: return "NORMAL";
    case SCENARIO_VALID_QR: return "VALID_QR";
    case SCENARIO_INVALID_QR: return "INVALID_QR";
    case SCENARIO_INTRUSION: return "INTRUSION";
    default: return "?";
    }
}

SensorSample sensors_read(uint32_t now_ms) {
    SensorSample s;
    memset(&s, 0, sizeof(s));
    g_phase++;
    g_battery -= 0.002f;
    if (g_battery < 5.0f) g_battery = 5.0f;

    s.timestamp_ms = now_ms;
    s.battery_pct = g_battery;
    s.door_ajar = false;
    s.vibration = false;
    s.qr_present = false;

    switch (g_sc) {
    case SCENARIO_NORMAL:
        /* passage occasionnel devant le lecteur */
        if ((g_phase % 40) == 20) {
            s.qr_present = true;
            snprintf(s.qr_payload, sizeof(s.qr_payload), "LK-USER-A3");
        }
        break;
    case SCENARIO_VALID_QR:
        if (g_phase == 8 || g_phase == 9) {
            s.qr_present = true;
            snprintf(s.qr_payload, sizeof(s.qr_payload), "LK-USER-A3");
        }
        if (g_phase > 12 && g_phase < 35) s.door_ajar = true;
        break;
    case SCENARIO_INVALID_QR:
        if (g_phase == 6 || g_phase == 15 || g_phase == 24 || g_phase == 33) {
            s.qr_present = true;
            snprintf(s.qr_payload, sizeof(s.qr_payload), "FAKE-QR-%u", g_phase);
        }
        break;
    case SCENARIO_INTRUSION:
        if (g_phase > 10) {
            s.door_ajar = true;
            s.vibration = true;
        }
        break;
    }
    return s;
}
