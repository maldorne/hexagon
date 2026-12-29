
#define SKILLS_PATH "/lib/obj/skills/"

#define ACTIVE_SKILL 0
#define PASSIVE_SKILL 1

// Data returned by query_skill_data from the skills table:
//   ({ path, initial value, times used, ACTIVE_SKILL | PASSIVE_SKILL,
//      [kind, [number of levels, [highest ability use can raise it to]]] })
// The last three entries are optional; a row without them is a percentage skill
// that use raises up to 100. A percentage skill with a use cap (the last entry)
// stops growing with use at that ability: only a teacher or a quest takes it
// higher.
#define SKILL_DATA_PATH   0
#define SKILL_DATA_VALUE  1
#define SKILL_DATA_USES   2
#define SKILL_DATA_TYPE   3
#define SKILL_DATA_KIND   4
#define SKILL_DATA_LEVELS 5
#define SKILL_DATA_USE_CAP 6

// What the stored value of a skill means. There is no conversion between
// kinds: a skill's own code asks for the kind it was written for.
//   percentage: ability 1-100, improves with use (the default)
//   levelled:   discrete level 1..N, N given by SKILL_DATA_LEVELS
//   fixed:      known or not (stored as 1), never improves
#define SKILL_KIND_PERCENTAGE 0
#define SKILL_KIND_LEVELLED   1
#define SKILL_KIND_FIXED      2

// Skill ids: stable English keys, the same word as the skill object's
// filename. Used as the skills table key, stored in known_skills, and
// referenced by callers (e.g. the maze component). Never translated —
// the display name lives per-skill in /lib/obj/skills/.lang.<lang>.h.
#define SKILL_ORIENTATION "orientation"
#define SKILL_SEARCH      "search"
#define SKILL_HIDE        "hide"
#define SKILL_SNEAK       "sneak"
#define SKILL_CLIMB       "climb"
#define SKILL_REPAIR      "repair"
#define SKILL_SLICE       "slice"
#define SKILL_SWIM        "swim"
// the concentration of the casters: given by every guild that casts
#define SKILL_CONCENTRATION "concentration"
#define SKILL_FOLLOW      "follow"
#define SKILL_EVADE       "evade"
#define SKILL_STEAL       "steal"
#define SKILL_BACKSTAB    "backstab"
#define SKILL_FOCUS       "focus"
#define SKILL_PROTECT     "protect"
#define SKILL_JUDGE       "judge"
#define SKILL_PRAY        "pray"
// the meditation of the casters: a trance that recovers gp
#define SKILL_MEDITATE    "meditate"
// riding: what the driver of a mount needs, by kind of mount (see the
// requires of the spec in /lib/living/riding.md)
#define SKILL_RIDE        "ride"
#define SKILL_DRIVE       "drive"
#define SKILL_PILOT       "pilot"
// taking body parts from a corpse, one skill per kind of part
#define SKILL_SKINNING     "skinning"
#define SKILL_GUTTING      "gutting"
#define SKILL_DISMEMBERING "dismembering"
#define SKILL_PULLING      "pulling"

// finding and disarming the traps of a location (/lib/location/components/trap.c)
#define SKILL_DETECT_TRAPS "detect-traps"
#define SKILL_DISARM_TRAPS "disarm-traps"

// Skills every player must always have. Granted silently and idempotently
// on each login (grant_default_skills, called from living::start_player):
// a player missing one gets it on their next connection, first login
// included. Add an id here and every player picks it up as they reconnect.
#define DEFAULT_SKILLS ({ SKILL_SEARCH, SKILL_FOLLOW, SKILL_EVADE, SKILL_PROTECT })

// Skill category ids: stable English keys, translated only for display
// (see the category display map in lib/living/.lang.<lang>.h).
#define SKILL_TYPE_COMBAT    "combat"
#define SKILL_TYPE_MOVEMENT  "movement"
#define SKILL_TYPE_STEALTH   "stealth"
// obtaining ingredients: plants, and parts of a corpse
#define SKILL_TYPE_GATHERING "gathering"
// turning ingredients into other things
#define SKILL_TYPE_CRAFTING  "crafting"
#define SKILL_TYPE_FAITH     "faith"
#define SKILL_TYPE_MIND      "mind"
// older name of the combat category, still used by games not ported yet
#define SKILL_TYPE_UNARMED   SKILL_TYPE_COMBAT
