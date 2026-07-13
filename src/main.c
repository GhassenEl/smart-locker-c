#include "sensors.h"
#include "locker.h"
#include "alert.h"
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(unsigned ms) { Sleep(ms); }
#else
#include <unistd.h>
static void sleep_ms(unsigned ms) { usleep(ms * 1000); }
#endif

static void banner(void) {
    printf("====================================================\n");
    printf("  SmartLocker-C — Casier intelligent QR Code\n");
    printf("  Slots / QR / intrusion / lockdown\n");
    printf("====================================================\n");
}

static void help(const char *exe) {
    printf("Usage:\n");
    printf("  %s sim [normal|valid|invalid|intrusion] [seconds]\n", exe);
    printf("  %s slots\n", exe);
    printf("  %s demo\n", exe);
    printf("  %s help\n", exe);
}

static SimScenario parse_sc(const char *s) {
    if (!s) return SCENARIO_NORMAL;
    if (!strcmp(s, "valid")) return SCENARIO_VALID_QR;
    if (!strcmp(s, "invalid")) return SCENARIO_INVALID_QR;
    if (!strcmp(s, "intrusion")) return SCENARIO_INTRUSION;
    return SCENARIO_NORMAL;
}

static void print_slots(void) {
    int n = 0;
    LockerSlot *slots = locker_slots(&n);
    printf("\n--- Casiers (%d) ---\n", n);
    for (int i = 0; i < n; i++) {
        printf("  #%u  %-10s  owner=%-10s  QR=%s\n",
               slots[i].id,
               slot_state_name(slots[i].state),
               slots[i].owner[0] ? slots[i].owner : "-",
               slots[i].qr_secret[0] ? slots[i].qr_secret : "-");
    }
}

static void run_sim(SimScenario sc, int seconds) {
    uint32_t now = 0;
    int ticks = (seconds * 1000) / TICK_MS;
    int log_every = 1000 / TICK_MS;

    sensors_init(sc);
    locker_init();
    alert_init();

    printf("\n[SIM] Scenario=%s duree=%ds\n", scenario_name(sc), seconds);
    printf("----+----------+--------+------+------+------+----------\n");
    printf(" t  | QR       | Door   | Fail | Occ  |Score | ETAT\n");
    printf("----+----------+--------+------+------+------+----------\n");

    for (int i = 0; i < ticks; i++) {
        SensorSample s = sensors_read(now);
        LockerStatus st = locker_update(&s);
        alert_process(&st, &s, now);

        if (i % log_every == 0) {
            printf("%3us | %-8s | %-6s | %4u | %2u/%u | %4u | %s\n",
                   now / 1000,
                   s.qr_present ? s.qr_payload : "-",
                   s.door_ajar ? "OPEN" : "shut",
                   st.failed_scans,
                   st.occupied, LOCKER_SLOTS,
                   st.health_score,
                   locker_state_name(st.state));
        }
        now += TICK_MS;
        if (seconds <= 6) sleep_ms(3);
    }
    printf("----+----------+--------+------+------+------+----------\n");
    print_slots();
    printf("[SIM] Termine.\n");
}

static void run_demo(void) {
    printf("\n=== DEMO: VALID_QR -> INVALID_QR -> INTRUSION ===\n");
    run_sim(SCENARIO_VALID_QR, 10);
    run_sim(SCENARIO_INVALID_QR, 10);
    run_sim(SCENARIO_INTRUSION, 8);
}

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));
    banner();

    if (argc < 2 || !strcmp(argv[1], "help") || !strcmp(argv[1], "-h")) {
        help(argv[0]);
        return 0;
    }
    if (!strcmp(argv[1], "slots")) {
        locker_init();
        print_slots();
        return 0;
    }
    if (!strcmp(argv[1], "demo")) {
        run_demo();
        return 0;
    }
    if (!strcmp(argv[1], "sim")) {
        SimScenario sc = parse_sc(argc >= 3 ? argv[2] : "valid");
        int seconds = argc >= 4 ? atoi(argv[3]) : 12;
        if (seconds < 3) seconds = 3;
        if (seconds > 120) seconds = 120;
        run_sim(sc, seconds);
        return 0;
    }
    help(argv[0]);
    return 1;
}
