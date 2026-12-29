
// effects / base_effect — player-facing strings (English)

// combat role display labels, indexed by the role constants in combat.h

// --- combat_fixes: protector messages ---
#define _LANG_EFFECT_PROTECT_YOU_PRE "You protect "
#define _LANG_EFFECT_PROTECT_YOU_POST " from the attack.\n"
#define _LANG_EFFECT_PROTECT_VICTIM " bravely protects you.\n"
#define _LANG_EFFECT_PROTECT_DOER " leaps in front of your victim, intercepting your spell and taking it in their body!\n"
#define _LANG_EFFECT_PROTECT_ROOM_1 " bravely protects "
#define _LANG_EFFECT_PROTECT_ROOM_2 " from "
#define _LANG_EFFECT_PROTECT_ROOM_3 "'s spell.\n"

// --- environment_fixes ---
#define _LANG_EFFECT_ENV_NO_EFFECT "Your spell has no effect!\n"
#define _LANG_EFFECT_ENV_WEAKER "Your spell seems not to work as well as it usually does.\n"
#define _LANG_EFFECT_ENV_STRONGER "Your spell seems to work better than it usually does.\n"

// --- guild_fixes ---
#define _LANG_EFFECT_PUNISH_ALIGN "You feel your God look into your heart and not find what it should.\n" + \
    "You feel yourself lose something to this humiliation.\n"

// --- base_effect: gating messages ---
#define _LANG_EFFECT_NOT_APPROVED "This effect is not for mortals, it is not approved yet.\n"
#define _LANG_EFFECT_OWN_AURA_BLOCKS "Your own protective aura prevents you from doing that.\n"
#define _LANG_EFFECT_CANT_WHILE_HIDDEN "You cannot do that while hidden.\n"
#define _LANG_EFFECT_PROTECTED_TARGET_PRE "Some kind of protection prevents you from doing that to "
#define _LANG_EFFECT_PROTECTED_TARGET_POST ".\n"
#define _LANG_EFFECT_CANT_ON_PRE "You cannot do that to "
#define _LANG_EFFECT_CANT_ON_POST ".\n"
// many-target effects: a name that is not here, more names than the effect
// takes, a target that went away
#define _LANG_EFFECT_MANY_MISSING_PRE "You do not see '"
#define _LANG_EFFECT_MANY_MISSING_POST "' here.\n"
#define _LANG_EFFECT_MANY_GONE_PRE "Your target "
#define _LANG_EFFECT_MANY_GONE_POST " is too far away.\n"
#define _LANG_EFFECT_ROLE_BLOCKS "Your current combat role does not let you do that.\n"
#define _LANG_EFFECT_COMPONENTS_MISSING_PRE "To cast this spell you need to carry: "
#define _LANG_EFFECT_COMPONENTS_MISSING_POST ".\n"
#define _LANG_EFFECT_COMPONENTS_LOST "After all that work the essential component of the spell is gone, and all its energy is lost.\n"
#define _LANG_EFFECT_COMPONENTS_LOST_ROOM " loses concentration at the last moment and the spell is lost.\n"

// --- base_effect: start messages ---
#define _LANG_EFFECT_START_SPELL_PRE "You begin to cast the spell '"
#define _LANG_EFFECT_START_SPELL_POST "'.\n"
#define _LANG_EFFECT_START_SPELL_ROOM " begins to cast a spell.\n"
#define _LANG_EFFECT_START_SKILL_PRE " You begin to use the skill '"
#define _LANG_EFFECT_START_SKILL_POST "'.\n"

// --- base_effect: help() ---
#define _LANG_EFFECT_CATEGORY_NONE "none"
#define _LANG_EFFECT_HELP_NAME "Name: "
#define _LANG_EFFECT_HELP_LEVEL "Level: "
#define _LANG_EFFECT_HELP_CATEGORY "Category: "
#define _LANG_EFFECT_HELP_REACH "Reach: "
// reach ids (see <living/effects.h>) -> name: where the target must be at the start
#define _LANG_EFFECT_REACH_NAMES ([ \
  "self": "personal", \
  "touch": "touch", \
  "single": "single target", \
  "ranged": "ranged", \
  "area": "area", \
  "wide": "wide area" \
])
// how far a target that moves away is still followed
#define _LANG_EFFECT_HELP_FOLLOW "\nIf it flees: "
#define _LANG_EFFECT_FOLLOW_NONE "not followed"
#define _LANG_EFFECT_FOLLOW_ONE "followed 1 room away"
#define _LANG_EFFECT_FOLLOW_PRE "followed up to "
#define _LANG_EFFECT_FOLLOW_POST " rooms away"
#define _LANG_EFFECT_HELP_COST "Cost: "
#define _LANG_EFFECT_HELP_ROLE_NEEDED "\nRequired combat role: "
#define _LANG_EFFECT_HELP_DESC "\nDescription:\n"
#define _LANG_EFFECT_HELP_SEE_ALSO "See also: " + implode(help_see_also, ", ") + ".\n"

// --- base_effect: messages shared by all effects. The ones that embed a
// name expand where caster/target are in scope at the call site. ---
#define MSG_NO_TARGET   "There does not seem to be anyone here by that name.\n"
#define MSG_NO_ITEM     "You see nothing like that here.\n"
#define MSG_WHICH_ITEM   capitalize(verb) + " what?\n"
#define MSG_WHICH_TARGET capitalize(verb) + " whom?\n"
#define MSG_DISSAPPEAR  "Your target has disappeared.\n"
#define MSG_NO_GPS      "You are too tired to do that.\n"
#define MSG_NOT_TAUGHT  "Neither your current guild nor your job allows you that: you cannot use it until you are in one that does.\n"
#define MSG_NO_COMBAT   "You cannot do that in the middle of combat.\n"
#define MSG_ONLY_COMBAT "That only makes sense in the middle of combat.\n"
#define MSG_ALREADY_AFFECTED    target->query_cap_name()+" is already affected by that effect.\n"
#define MSG_NO_SELF     "You cannot do that on yourself.\n"
#define MSG_WRONG_ENV   "You cannot do that in a place like this.\n"
#define MSG_NO_BLIND    "You cannot do that while blinded.\n"
#define MSG_SUICIDE_CASTER      "You would not want to kill yourself!\n"
#define MSG_SUICIDE_ROOM      caster->query_cap_name()+" stops what they were doing.\n"
#define MSG_CANNOT_NOW    "You cannot do that right now.\n"
#define MSG_CANNOT_NOW_ROOM  caster->query_cap_name()+" stops what they were doing.\n"
#define MSG_NOSKILL     "You cannot focus on that right now.\n"
#define MSG_NOSKILL_HERE "You cannot do that here.\n"
#define MSG_NO_CONCENTRATION "You cannot concentrate properly after the damage you took.\n"
#define MSG_NO_CAST_HERE "Spells cannot be cast in this place.\n"
#define MSG_MUTE        "You try to say the words, but your voice does not come out.\n"
#define MSG_TRANCE      "You are sunk in a trance: you cannot cast spells.\n"
#define MSG_PASSED_OUT  "You are unconscious and can do nothing.\n"
// the effect's name, and the seconds left of its lockout
#define MSG_LOCKED(name, seconds) ("You cannot use " + name + " again yet: " + \
          ((seconds) < 60 ? "a few seconds to go" : \
          (((seconds) + 30) / 60 == 1 ? "about a minute to go" : \
          "about " + (((seconds) + 30) / 60) + " minutes to go")) + ".\n")
#define MSG_NO_ITEMS    "You cannot do that on inanimate objects.\n"
#define MSG_ON_ITEMS    "That can only be done on inanimate objects.\n"
#define MSG_NO_CONTINUE "You cannot continue with what you were doing.\n"
#define MSG_NO_MOVE     "Moving breaks your concentration.\n"
#define MSG_NO_RANGE    "Your target is too far away.\n"
#define MSG_NO_ON_MOUNT "You cannot do that on someone who is mounted.\n"
#define MSG_NO_RIDING   "You cannot do that while riding.\n"
#define MSG_BUSY     "You are busy doing something else.\n"
#define MSG_ERROR       "This effect has a bug, report it to a programmer at once.\n"
// Skill category ids (from <living/skills.h>) mapped to their display names.
#define _LANG_SKILL_CATEGORIES ([ \
    "combat"    : "combat", \
    "movement"  : "movement", \
    "stealth"   : "stealth", \
    "gathering" : "gathering", \
    "crafting"  : "crafting", \
    "faith"     : "faith", \
    "mind"      : "mind", \
  ])

// "<item> of <who>": how an item held by someone is named
#define _LANG_EFFECT_ITEM_OF "of"
