#ifndef LOCKER_H
#define LOCKER_H

#include "types.h"

void locker_init(void);
void locker_reset(void);
LockerStatus locker_update(const SensorSample *s);
LockerSlot *locker_slots(int *count);
const char *locker_state_name(LockerState s);
const char *slot_state_name(SlotState s);

#endif
