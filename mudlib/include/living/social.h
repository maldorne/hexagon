
// The social objects a living belongs to. Each names a blueprint -- a race, a
// guild, a citizenship -- written by hand, one file per kind, and a living
// stores the path of that file. A family is not one of them: it is made at run
// time and kept by the families handler, which a living asks.
#define NUM_SOCIAL_OBJECTS 8

#define RACE_OB 0
#define GUILD_OB 1
#define RACEG_OB 2
#define GROUP_OB 3
#define JOB_OB 4
#define DEITY_OB 5
#define CITY_OB 6
#define CLASS_OB 7

#define NULL_SOCIAL_VALUE "none"

// How many seconds of play a character waits, after joining a guild, before it
// may join another (10 hours), so nobody hops between guilds to get inside one.
#define GUILD_JOIN_WAIT 36000

#define LOG_ADJUST_LEVEL "adjust_level"
#define LOG_ADJUST_GUILD_LEVEL "adjust_guild_level"

// Jobs: a living holds at most one of each kind at a time.
#define JOB_KIND_GATHERING "gathering"
#define JOB_KIND_CRAFTING "crafting"
#define JOB_KIND_SERVICE "service"
#define JOB_KINDS ({ JOB_KIND_GATHERING, JOB_KIND_CRAFTING, JOB_KIND_SERVICE })

// How many seconds of play a character waits, after joining a job, before it
// may join another of the same kind (10 hours).
#define JOB_JOIN_WAIT 36000

// where a job object may live: the one every game shares
#define DEFAULT_JOB_DIR "/lib/obj/jobs/"
#define LOG_ADJUST_JOB_LEVEL "adjust_job_level"
