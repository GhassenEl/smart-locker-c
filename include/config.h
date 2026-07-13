#ifndef CONFIG_H
#define CONFIG_H

#define TICK_MS                 200
#define LOCKER_SLOTS            8
#define QR_TOKEN_LEN            16
#define QR_VALID_MS             8000   /* QR valide 8 s (sim accélérée) */
#define ACCESS_TIMEOUT_MS       5000   /* porte ouverte trop longtemps */
#define MAX_FAILED_SCANS        3
#define BATTERY_WARN_PCT        20.0f

#endif
