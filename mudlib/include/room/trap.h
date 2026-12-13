#ifndef ROOM_TRAP_H
#define ROOM_TRAP_H

// Where the kinds of trap live: one object per kind, named after it. See
// /lib/location/components/trap.c.
#define TRAP_KINDS_DIR      "/lib/location/traps/"
#define TRAP_DEFAULT_KIND   "pit"

// Difficulty of a trap (0 to 10) -> the value a detect or disarm roll has to
// reach.
#define TRAP_DIFFICULTY_VALUES ([ 0: 10, 1: 20, 2: 30, 3: 40, 4: 50, 5: 60, \
                                  6: 65, 7: 70, 8: 75, 9: 80, 10: 100 ])
#define TRAP_MAX_DIFFICULTY 10

#endif // ROOM_TRAP_H
