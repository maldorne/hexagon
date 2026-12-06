#ifndef RACE_GROUPS_H
#define RACE_GROUPS_H

// The shared race groups handler; reach it with handler(RACE_GROUPS_HANDLER, ob)
// so the one of ob's game is the answer.
#define RACE_GROUPS_HANDLER "race-groups"
#define RACE_GROUP_BASE "/lib/race-group.c"

// Where the roster is kept when a game does not name its own file.
#define RACE_GROUPS_SAVE "/save/race-groups"

// Where group objects live: the shared directory and, inside a game, the
// subdirectory of its root.
#define RACE_GROUPS_LIB_DIR  "/lib/obj/race-groups/"
#define RACE_GROUPS_GAME_DIR "obj/race-groups/"

// How a race lets new characters pick a group (the game's policy table).
#define JOIN_FREE       1
#define JOIN_NOT_LEADER 2

// What a rank may do; a group sets them per rank with set_rank_rights.
#define RIGHT_PROMOTE "promote"
#define RIGHT_EXILE   "exile"
#define RIGHT_READMIT "readmit"
#define RIGHT_ADMIT   "admit"
#define RIGHT_SPONSOR "sponsor"

// A rank of a group: the keys of each mapping add_rank stores.
#define RANK_ID          "id"
#define RANK_TITLE       "title"
#define RANK_CAPACITY    "capacity"
#define RANK_PROMOTED_BY "promoted_by"
#define RANK_KILL_POINTS "kill_points"
#define RANK_GENDER      "gender"

// The keys of a roster entry (a member of a group).
#define MEMBER_RANK        "rank"
#define MEMBER_SINCE       "since"
#define MEMBER_LEVEL       "level"
#define MEMBER_GUILD       "guild"
#define MEMBER_GUILD_LEVEL "guild_level"
#define MEMBER_GENDER      "gender"
#define MEMBER_FROM        "from"
#define MEMBER_BY          "by"
#define MEMBER_WHEN        "when"
#define MEMBER_REASON      "reason"

// The keys of a group's record in the roster, and of a sponsorship.
#define GROUP_MEMBERS "members"
#define GROUP_POINTS  "points"
#define GROUP_LEADER  "leader"
#define GROUP_FORCED  "forced"

#define SPONSOR_BY    "by"
#define SPONSOR_GROUP "group"
#define SPONSOR_WHEN  "when"

// A sponsorship lasts 30 days.
#define SPONSOR_LASTS 2592000

// War: the most points the leading group of a family may be ahead of the
// second, and the seconds in which a victim is not worth points again (a
// random time between the two).
#define WAR_MAX_LEAD       15
#define WAR_COOLDOWN_MIN   1200
#define WAR_COOLDOWN_MAX   2100

// Log file
#define LOG_RACE_GROUPS "race-groups"

#endif
