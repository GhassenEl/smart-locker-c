# SmartLocker-C — Casier intelligent QR Code (embarqué C)

Projet **embarqué en C**, même style que [smart-fridge-c](https://github.com/GhassenEl/smart-fridge-c).

## Fonctions

| Module | Rôle |
|--------|------|
| QR Code | Scan payload → ouverture casier associé |
| Slots | 8 casiers (vide / réservé / occupé / ouvert) |
| Intrusion | Porte / vibration sans QR valide |
| Lockdown | Après 3 QR invalides |
| Batterie | Alerte si faible |
| Score santé | 0–100 |

## Scénarios

- `normal` — passages occasionnels  
- `valid` — QR `LK-USER-A3` ouvre le casier #3  
- `invalid` — QR falsifiés → lockdown  
- `intrusion` — porte forcée  

## Lancer (Windows)

```bat
cd mini-projects\embedded\smart-locker-c
build.bat demo
build.bat sim valid 12
build.bat slots
```

Portable STM32/ESP32 : remplacer `sensors_read()` par lecteur QR (caméra/UART) + contacteurs portes.
