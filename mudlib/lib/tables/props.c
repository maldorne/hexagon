
/*
 * props.c
 *
 * Base catalogue of declarative prop types consumed by
 * /lib/handlers/props.c (the registry / plan oracle). Every entry
 * here describes a fully data-driven type: id list, descriptions,
 * materials, default state, state-driven render suffixes, and an
 * action catalogue with one of the six declarative primitives per
 * action.
 *
 * For types that need real LPC logic (a fountain that heals, a
 * statue that consults a quest handler) the action `kind` becomes
 * PROP_PLAN_CUSTOM and a matching .c file at
 * /lib/location/props/<type>.c provides the handler. None of the
 * v1 catalogue needs that.
 *
 * Per-game overrides live at /games/<game>/tables/props.c
 * (standard hexagon table convention). A per-game entry with the
 * same key replaces the base entry on the registry side.
 *
 * Player-visible strings come from <translations/props.h>, which
 * the driver rewrites to the .en.h / .es.h variant according to
 * GLOBAL_COMPILE_LANG.
 */

#include <room/prop.h>
#include <basic/gender.h>
#include <item/material.h>
#include <living/skills.h>
#include <translations/props.h>

private mapping types;

void create()
{
  types = ([

    // ------------------------------------------------------------
    //  scenery — anything that is only there to be looked at: a heap
    //  of rubble, broken tiles, the planks of a fallen door. It has no
    //  actions and no words of its own: every instance says what it
    //  is with its overrides, the short it is listed by ("unos
    //  montones de piedras"), the ids it answers to (({ "piedras" }))
    //  and its description. Having no words, it is never inferred by
    //  the conversion; it is added by hand. Use a type of its own for
    //  anything that can be used.
    // ------------------------------------------------------------
    "scenery": ([

      PROP_TYPE_ID_LIST: ({ }),

      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,
      PROP_TYPE_HIDE_MATERIAL:    1,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_SCENERY_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_SCENERY_LONG,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  milestone — a stone marker beside a road. It may carry an
    //  inscription (the instance's inscription override), which
    //  `read` shows; without one it is only looked at.
    // ------------------------------------------------------------
    "milestone": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_MILESTONE_ID,
        _LANG_PROP_MILESTONE_ID_ALIAS_1,
        _LANG_PROP_MILESTONE_ID_ALIAS_2,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_MILESTONE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_MILESTONE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_MILESTONE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_MILESTONE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  arch — an arch standing over a road or a gate. Stateless,
    //  only looked at.
    // ------------------------------------------------------------
    "arch": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_ARCH_ID,
        _LANG_PROP_ARCH_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_ARCH_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_ARCH_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_ARCH_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_ARCH_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_WOOD, MAT_METAL }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  pergola — a pergola over a path or a yard. Stateless, only
    //  looked at.
    // ------------------------------------------------------------
    "pergola": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_PERGOLA_ID,
        _LANG_PROP_PERGOLA_ID_ALIAS_1,
        _LANG_PROP_PERGOLA_ID_ALIAS_2,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_PERGOLA_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_PERGOLA_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_PERGOLA_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_PERGOLA_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_WOOD, MAT_METAL }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  chair — full state cycle: sit/stand, tip/right
    // ------------------------------------------------------------
    "chair": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_CHAIR_ID,
        _LANG_PROP_CHAIR_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_CHAIR_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_CHAIR_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_CHAIR_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_CHAIR_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([
        "tipped":    0,
        "occupant":  nil,
      ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "tipped":    _LANG_PROP_CHAIR_SUFFIX_TIPPED,
        "occupant":  _LANG_PROP_CHAIR_SUFFIX_OCCUPIED,
      ]),

      PROP_TYPE_STATE_SUFFIXES_PLURAL: ([
        "tipped":    _LANG_PROP_CHAIR_SUFFIX_TIPPED_PLURAL,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "tipped":    _LANG_PROP_CHAIR_LONG_TIPPED,
        "occupant":  _LANG_PROP_CHAIR_LONG_OCCUPIED,
      ]),

      PROP_TYPE_LONG_SUFFIXES_PLURAL: ([
        "tipped":    _LANG_PROP_CHAIR_LONG_TIPPED_PLURAL,
      ]),

      PROP_TYPE_ACTIONS: ([

        // sit: requires occupant unset (or self), sets occupant.
        // Blocked by tipped state and by overrides.props.broken.
        "sit": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_CHAIR_SIT_VERBS,
          PROP_SPEC_BLOCKED_BY:           ({ "tipped", "broken" }),
          PROP_SPEC_BLOCKED_MSG:          _LANG_PROP_CHAIR_CANT_SIT,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "occupant" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_CHAIR_OCCUPIED_BY,
          PROP_SPEC_ALREADY_SELF_MSG:     _LANG_PROP_CHAIR_ALREADY_SITTING,
          PROP_SPEC_SET_STATE:            ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_CHAIR_SIT_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_CHAIR_SIT_OTHERS,
        ]),

        // stand: only the current occupant can do it.
        "stand": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_CHAIR_STAND_VERBS,
          PROP_SPEC_REQUIRES_STATE_MATCH: ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MISSING_MATCH_MSG:    _LANG_PROP_CHAIR_NOT_SITTING,
          PROP_SPEC_CLEAR_STATE:          ({ "occupant" }),
          PROP_SPEC_MSG_ME:               _LANG_PROP_CHAIR_STAND_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_CHAIR_STAND_OTHERS,
        ]),

        // tip: blocked by overrides.props.nailed and by already-tipped
        // state. Sets tipped; clears occupant (whoever was sitting
        // falls off).
        "tip": ([
          PROP_SPEC_KIND:           PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:          _LANG_PROP_CHAIR_TIP_VERBS,
          PROP_SPEC_BLOCKED_BY:     ({ "nailed", "tipped" }),
          PROP_SPEC_BLOCKED_MSG:    _LANG_PROP_CHAIR_NAILED_OR_TIPPED,
          PROP_SPEC_SET_STATE:      ([ "tipped": 1 ]),
          PROP_SPEC_CLEAR_STATE:    ({ "occupant" }),
          PROP_SPEC_MSG_ME:         _LANG_PROP_CHAIR_TIP_ME,
          PROP_SPEC_MSG_OTHERS:     _LANG_PROP_CHAIR_TIP_OTHERS,
        ]),

        // right: undo tip. Requires tipped state.
        "right": ([
          PROP_SPEC_KIND:             PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:            _LANG_PROP_CHAIR_RIGHT_VERBS,
          PROP_SPEC_REQUIRES_STATE:   ({ "tipped" }),
          PROP_SPEC_MISSING_MSG:      _LANG_PROP_CHAIR_NOT_TIPPED,
          PROP_SPEC_CLEAR_STATE:      ({ "tipped" }),
          PROP_SPEC_MSG_ME:           _LANG_PROP_CHAIR_RIGHT_ME,
          PROP_SPEC_MSG_OTHERS:       _LANG_PROP_CHAIR_RIGHT_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bench — sit/stand like a chair, too heavy to tip
    // ------------------------------------------------------------
    "bench": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BENCH_ID,
        _LANG_PROP_BENCH_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BENCH_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BENCH_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BENCH_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BENCH_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD, MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([
        "occupant":  nil,
      ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "occupant":  _LANG_PROP_BENCH_SUFFIX_OCCUPIED,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "occupant":  _LANG_PROP_BENCH_LONG_OCCUPIED,
      ]),

      PROP_TYPE_ACTIONS: ([

        "sit": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BENCH_SIT_VERBS,
          PROP_SPEC_BLOCKED_BY:           ({ "broken" }),
          PROP_SPEC_BLOCKED_MSG:          _LANG_PROP_BENCH_CANT_SIT,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "occupant" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_BENCH_OCCUPIED_BY,
          PROP_SPEC_ALREADY_SELF_MSG:     _LANG_PROP_BENCH_ALREADY_SITTING,
          PROP_SPEC_SET_STATE:            ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BENCH_SIT_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BENCH_SIT_OTHERS,
        ]),

        "stand": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BENCH_STAND_VERBS,
          PROP_SPEC_REQUIRES_STATE_MATCH: ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MISSING_MATCH_MSG:    _LANG_PROP_BENCH_NOT_SITTING,
          PROP_SPEC_CLEAR_STATE:          ({ "occupant" }),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BENCH_STAND_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BENCH_STAND_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  throne — sit/stand, cannot be tipped
    // ------------------------------------------------------------
    "throne": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_THRONE_ID,
        _LANG_PROP_THRONE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_THRONE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_THRONE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_THRONE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_THRONE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD, MAT_METAL, MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([
        "occupant":  nil,
      ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "occupant":  _LANG_PROP_THRONE_SUFFIX_OCCUPIED,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "occupant":  _LANG_PROP_THRONE_LONG_OCCUPIED,
      ]),

      PROP_TYPE_ACTIONS: ([

        "sit": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_THRONE_SIT_VERBS,
          PROP_SPEC_BLOCKED_BY:           ({ "broken" }),
          PROP_SPEC_BLOCKED_MSG:          _LANG_PROP_THRONE_CANT_SIT,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "occupant" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_THRONE_OCCUPIED_BY,
          PROP_SPEC_ALREADY_SELF_MSG:     _LANG_PROP_THRONE_ALREADY_SITTING,
          PROP_SPEC_SET_STATE:            ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_THRONE_SIT_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_THRONE_SIT_OTHERS,
        ]),

        "stand": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_THRONE_STAND_VERBS,
          PROP_SPEC_REQUIRES_STATE_MATCH: ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MISSING_MATCH_MSG:    _LANG_PROP_THRONE_NOT_SITTING,
          PROP_SPEC_CLEAR_STATE:          ({ "occupant" }),
          PROP_SPEC_MSG_ME:               _LANG_PROP_THRONE_STAND_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_THRONE_STAND_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  table — no state
    // ------------------------------------------------------------
    "table": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_TABLE_ID,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_TABLE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_TABLE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_TABLE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_TABLE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      // what it smells of, for the smell command
      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_TABLE_SMELL ]),

      PROP_TYPE_ACTIONS: ([

        "lean": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_TABLE_LEAN_VERBS,
          PROP_SPEC_MSG_ME:       _LANG_PROP_TABLE_LEAN_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_TABLE_LEAN_OTHERS,
        ]),

        "climb": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_TABLE_CLIMB_VERBS,
          PROP_SPEC_MSG_ME:       _LANG_PROP_TABLE_CLIMB_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_TABLE_CLIMB_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  statue — decorative, stateless. Pray action for flavour, left to
    //  the pray skill for whoever has a deity (overrides.deity dedicates it);
    //  what is carved on its pedestal is the instance's inscription
    //  override.
    // ------------------------------------------------------------
    "statue": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_STATUE_ID,
        _LANG_PROP_STATUE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_STATUE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_STATUE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_METAL,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_STATUE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_STATUE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_METAL, MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "read": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_STATUE_READ_VERBS,
          PROP_SPEC_SHOW_TEXT:    PROP_OVERRIDE_INSCRIPTION,
          PROP_SPEC_MSG_ME:       _LANG_PROP_STATUE_READ_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_STATUE_READ_OTHERS,
        ]),

        "pray": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_STATUE_PRAY_VERBS,
          PROP_SPEC_YIELDS_TO_SKILL: SKILL_PRAY,
          PROP_SPEC_MSG_ME:       _LANG_PROP_STATUE_PRAY_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_STATUE_PRAY_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  ruined_statue — a statue left alone for so long that the
    //  plants have taken it. What is written on its plaque is the
    //  instance's inscription override.
    // ------------------------------------------------------------
    "ruined_statue": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_RUINED_STATUE_ID,
        _LANG_PROP_RUINED_STATUE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_RUINED_STATUE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_RUINED_STATUE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_RUINED_STATUE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_RUINED_STATUE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_METAL }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_SENSES: ([
        "smell": _LANG_PROP_RUINED_STATUE_SMELL,
        "feel":  _LANG_PROP_RUINED_STATUE_FEEL,
      ]),

      PROP_TYPE_ACTIONS: ([

        "read": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_RUINED_STATUE_READ_VERBS,
          PROP_SPEC_SHOW_TEXT:    PROP_OVERRIDE_INSCRIPTION,
          PROP_SPEC_MSG_ME:       _LANG_PROP_RUINED_STATUE_READ_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_RUINED_STATUE_READ_OTHERS,
        ]),

        "pray": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_RUINED_STATUE_PRAY_VERBS,
          PROP_SPEC_YIELDS_TO_SKILL: SKILL_PRAY,
          PROP_SPEC_MSG_ME:       _LANG_PROP_RUINED_STATUE_PRAY_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_RUINED_STATUE_PRAY_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  rune — a rune carved in stone, metal, wood or crystal. Each
    //  instance may give it a colour, what it depicts, and a text in
    //  a language of its own to read. It glows, giving the place some
    //  light, until somebody puts it out, and can be lit again.
    // ------------------------------------------------------------
    "rune": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_RUNE_ID,
        _LANG_PROP_RUNE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_RUNE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_RUNE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_RUNE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_RUNE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_METAL, MAT_WOOD, MAT_CRYSTAL }),

      PROP_TYPE_OVERRIDE_SUFFIXES: ([
        PROP_OVERRIDE_SYMBOL: _LANG_PROP_RUNE_LONG_SYMBOL,
      ]),

      PROP_TYPE_DEFAULT_STATE: ([ "lit": 1, ]),

      PROP_TYPE_LIGHT: ([ "lit": 20, ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "lit": _LANG_PROP_RUNE_SUFFIX_LIT,
      ]),
      PROP_TYPE_STATE_SUFFIXES_PLURAL: ([
        "lit": _LANG_PROP_RUNE_SUFFIX_LIT_PLURAL,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "lit": _LANG_PROP_RUNE_LONG_LIT,
      ]),
      PROP_TYPE_LONG_SUFFIXES_PLURAL: ([
        "lit": _LANG_PROP_RUNE_LONG_LIT_PLURAL,
      ]),

      PROP_TYPE_LONG_SUFFIXES_UNSET: ([
        "lit": _LANG_PROP_RUNE_LONG_UNLIT,
      ]),
      PROP_TYPE_LONG_SUFFIXES_UNSET_PLURAL: ([
        "lit": _LANG_PROP_RUNE_LONG_UNLIT_PLURAL,
      ]),

      PROP_TYPE_SENSES: ([
        "feel": _LANG_PROP_RUNE_FEEL,
      ]),

      PROP_TYPE_ACTIONS: ([

        "light": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_RUNE_LIGHT_VERBS,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "lit" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_RUNE_ALREADY_LIT,
          PROP_SPEC_SET_STATE:            ([ "lit": 1 ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_RUNE_LIGHT_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_RUNE_LIGHT_OTHERS,
        ]),

        "extinguish": ([
          PROP_SPEC_KIND:             PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:            _LANG_PROP_RUNE_EXT_VERBS,
          PROP_SPEC_REQUIRES_STATE:   ({ "lit" }),
          PROP_SPEC_MISSING_MSG:      _LANG_PROP_RUNE_NOT_LIT,
          PROP_SPEC_CLEAR_STATE:      ({ "lit" }),
          PROP_SPEC_MSG_ME:           _LANG_PROP_RUNE_EXT_ME,
          PROP_SPEC_MSG_OTHERS:       _LANG_PROP_RUNE_EXT_OTHERS,
        ]),

        "read": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_RUNE_READ_VERBS,
          PROP_SPEC_SHOW_TEXT:    PROP_OVERRIDE_INSCRIPTION,
          PROP_SPEC_MSG_ME:       _LANG_PROP_RUNE_READ_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_RUNE_READ_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  altar — decorative, stateless. Pray action for flavour, left to the
    //  pray skill for whoever has a deity (overrides.deity dedicates it).
    // ------------------------------------------------------------
    "altar": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_ALTAR_ID,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_ALTAR_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_ALTAR_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_ALTAR_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_ALTAR_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "pray": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_ALTAR_PRAY_VERBS,
          PROP_SPEC_YIELDS_TO_SKILL: SKILL_PRAY,
          PROP_SPEC_MSG_ME:       _LANG_PROP_ALTAR_PRAY_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_ALTAR_PRAY_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bowl — a small open vessel set down somewhere, for offerings
    //  or alms. Only there to be noticed.
    // ------------------------------------------------------------
    "bowl": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BOWL_ID,
        _LANG_PROP_BOWL_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BOWL_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BOWL_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BOWL_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BOWL_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_METAL, MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  fountain — stateless decorative + drink action.
    // ------------------------------------------------------------
    "fountain": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_FOUNTAIN_ID,
        _LANG_PROP_FOUNTAIN_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_FOUNTAIN_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_FOUNTAIN_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_FOUNTAIN_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_FOUNTAIN_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      // what it smells of, for the smell command
      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_FOUNTAIN_SMELL ]),

      PROP_TYPE_ACTIONS: ([

        "drink": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_FOUNTAIN_DRINK_VERBS,
          PROP_SPEC_MSG_ME:       _LANG_PROP_FOUNTAIN_DRINK_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_FOUNTAIN_DRINK_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  fireplace — stateful (lit/unlit) with light/extinguish.
    // ------------------------------------------------------------
    "fireplace": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_FIREPLACE_ID,
        _LANG_PROP_FIREPLACE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_FIREPLACE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_FIREPLACE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_FIREPLACE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_FIREPLACE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ "lit": 0, ]),

      PROP_TYPE_LIGHT: ([ "lit": 30, ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "lit": _LANG_PROP_FIREPLACE_SUFFIX_LIT,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "lit": _LANG_PROP_FIREPLACE_LONG_LIT,
      ]),

      PROP_TYPE_LONG_SUFFIXES_UNSET_PLURAL: ([
        "lit": _LANG_PROP_FIREPLACE_LONG_UNLIT_PLURAL,
      ]),

      PROP_TYPE_LONG_SUFFIXES_UNSET: ([
        "lit": _LANG_PROP_FIREPLACE_LONG_UNLIT,
      ]),

      PROP_TYPE_ACTIONS: ([

        "light": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_FIREPLACE_LIGHT_VERBS,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "lit" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_FIREPLACE_ALREADY_LIT,
          PROP_SPEC_SET_STATE:            ([ "lit": 1 ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_FIREPLACE_LIGHT_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_FIREPLACE_LIGHT_OTHERS,
        ]),

        "extinguish": ([
          PROP_SPEC_KIND:             PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:            _LANG_PROP_FIREPLACE_EXT_VERBS,
          PROP_SPEC_REQUIRES_STATE:   ({ "lit" }),
          PROP_SPEC_MISSING_MSG:      _LANG_PROP_FIREPLACE_NOT_LIT,
          PROP_SPEC_CLEAR_STATE:      ({ "lit" }),
          PROP_SPEC_MSG_ME:           _LANG_PROP_FIREPLACE_EXT_ME,
          PROP_SPEC_MSG_OTHERS:       _LANG_PROP_FIREPLACE_EXT_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bar — tavern counter. Stateless decorative.
    // ------------------------------------------------------------
    "bar": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BAR_ID,
        _LANG_PROP_BAR_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BAR_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BAR_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BAR_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BAR_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      // what it smells of, for the smell command
      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_BAR_SMELL ]),

      PROP_TYPE_ACTIONS: ([

        "lean": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_BAR_LEAN_VERBS,
          PROP_SPEC_MSG_ME:       _LANG_PROP_BAR_LEAN_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_BAR_LEAN_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bunk — one sleeper at a time
    // ------------------------------------------------------------
    "bunk": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BUNK_ID,
        _LANG_PROP_BUNK_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BUNK_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BUNK_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BUNK_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BUNK_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([
        "occupant": nil,
      ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "occupant": _LANG_PROP_BUNK_SUFFIX_OCCUPIED,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "occupant": _LANG_PROP_BUNK_LONG_OCCUPIED,
      ]),

      PROP_TYPE_ACTIONS: ([

        "lie": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BUNK_LIE_VERBS,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "occupant" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_BUNK_OCCUPIED_BY,
          PROP_SPEC_ALREADY_SELF_MSG:     _LANG_PROP_BUNK_ALREADY_LYING,
          PROP_SPEC_SET_STATE:            ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BUNK_LIE_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BUNK_LIE_OTHERS,
        ]),

        "rise": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BUNK_RISE_VERBS,
          PROP_SPEC_REQUIRES_STATE_MATCH: ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MISSING_MATCH_MSG:    _LANG_PROP_BUNK_NOT_LYING,
          PROP_SPEC_CLEAR_STATE:          ({ "occupant" }),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BUNK_RISE_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BUNK_RISE_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bed — lie/rise, like the bunk, for a proper bed
    // ------------------------------------------------------------
    "bed": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BED_ID,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BED_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BED_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BED_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BED_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD, MAT_METAL, MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([
        "occupant": nil,
      ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "occupant": _LANG_PROP_BED_SUFFIX_OCCUPIED,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "occupant": _LANG_PROP_BED_LONG_OCCUPIED,
      ]),

      PROP_TYPE_ACTIONS: ([

        "lie": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BED_LIE_VERBS,
          PROP_SPEC_REQUIRES_STATE_UNSET: ({ "occupant" }),
          PROP_SPEC_ALREADY_SET_MSG:      _LANG_PROP_BED_OCCUPIED_BY,
          PROP_SPEC_ALREADY_SELF_MSG:     _LANG_PROP_BED_ALREADY_LYING,
          PROP_SPEC_SET_STATE:            ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BED_LIE_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BED_LIE_OTHERS,
        ]),

        "rise": ([
          PROP_SPEC_KIND:                 PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:                _LANG_PROP_BED_RISE_VERBS,
          PROP_SPEC_REQUIRES_STATE_MATCH: ([ "occupant": PROP_VALUE_PLAYER_NAME ]),
          PROP_SPEC_MISSING_MATCH_MSG:    _LANG_PROP_BED_NOT_LYING,
          PROP_SPEC_CLEAR_STATE:          ({ "occupant" }),
          PROP_SPEC_MSG_ME:               _LANG_PROP_BED_RISE_ME,
          PROP_SPEC_MSG_OTHERS:           _LANG_PROP_BED_RISE_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  tapestry — a hanging only to be looked at. What it depicts is
    //  each instance's own: give it a description override.
    // ------------------------------------------------------------
    "tapestry": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_TAPESTRY_ID,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_TAPESTRY_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_TAPESTRY_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_CLOTH,
      PROP_TYPE_HIDE_MATERIAL:    1,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_TAPESTRY_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_TAPESTRY_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_CLOTH, MAT_SILK }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([ ]),
    ]),

    // ------------------------------------------------------------
    //  painting — a canvas in a frame on the wall. What the small
    //  plaque on its frame says is the instance's inscription
    //  override.
    // ------------------------------------------------------------
    "painting": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_PAINTING_ID,
        _LANG_PROP_PAINTING_ID_ALIAS_1,
        _LANG_PROP_PAINTING_ID_ALIAS_2,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_PAINTING_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_PAINTING_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,
      PROP_TYPE_HIDE_MATERIAL:    1,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_PAINTING_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_PAINTING_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "read": ([
          PROP_SPEC_KIND:         PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:        _LANG_PROP_PAINTING_READ_VERBS,
          PROP_SPEC_SHOW_TEXT:    PROP_OVERRIDE_INSCRIPTION,
          PROP_SPEC_MSG_ME:       _LANG_PROP_PAINTING_READ_ME,
          PROP_SPEC_MSG_OTHERS:   _LANG_PROP_PAINTING_READ_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  rack — pegs on a wall, no state
    // ------------------------------------------------------------
    "rack": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_RACK_ID,
        _LANG_PROP_RACK_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_RACK_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_RACK_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_RACK_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_RACK_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD, MAT_METAL }),
      PROP_TYPE_HIDE_MATERIAL: 1,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      // what it smells of, for the smell command
      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_RACK_SMELL ]),

      PROP_TYPE_ACTIONS: ([

        "search": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_RACK_SEARCH_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_RACK_SEARCH_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_RACK_SEARCH_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  arms rack — the weapons belong to somebody, no state
    // ------------------------------------------------------------
    "arms_rack": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_ARMS_ID,
        _LANG_PROP_ARMS_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_ARMS_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_ARMS_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_ARMS_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_ARMS_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD, MAT_METAL }),
      PROP_TYPE_HIDE_MATERIAL: 1,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "count": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_ARMS_COUNT_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_ARMS_COUNT_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_ARMS_COUNT_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  cobweb — decorative, stateless. Scenery of a spider lair.
    // ------------------------------------------------------------
    "cobweb": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_COBWEB_ID,
        _LANG_PROP_COBWEB_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_COBWEB_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_COBWEB_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WEB,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_COBWEB_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_COBWEB_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WEB }),
      // the short and long already say what it is woven of, so the phrase
      // would only repeat itself
      PROP_TYPE_HIDE_MATERIAL: 1,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "touch": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_COBWEB_TOUCH_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_COBWEB_TOUCH_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_COBWEB_TOUCH_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  puddle — standing water in a hollow of the ground. Only there
    //  to be noticed: stepping in it is all it does.
    // ------------------------------------------------------------
    "puddle": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_PUDDLE_ID,
        _LANG_PROP_PUDDLE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_PUDDLE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_PUDDLE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_MINERAL,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_PUDDLE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_PUDDLE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_MINERAL }),
      // it is water: no material phrase to add
      PROP_TYPE_HIDE_MATERIAL: 1,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_PUDDLE_SMELL ]),

      PROP_TYPE_ACTIONS: ([

        "step": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_PUDDLE_STEP_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_PUDDLE_STEP_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_PUDDLE_STEP_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  anvil — a smithy's anvil. Stateless; it rings when struck.
    // ------------------------------------------------------------
    "anvil": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_ANVIL_ID,
        _LANG_PROP_ANVIL_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_ANVIL_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_ANVIL_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_METAL,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_ANVIL_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_ANVIL_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_METAL }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "strike": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_ANVIL_STRIKE_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_ANVIL_STRIKE_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_ANVIL_STRIKE_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  bellows — a forge's bellows. Stateless; working them stirs the fire.
    // ------------------------------------------------------------
    "bellows": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BELLOWS_ID,
        _LANG_PROP_BELLOWS_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BELLOWS_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BELLOWS_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_LEATHER,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BELLOWS_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BELLOWS_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_LEATHER }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "pump": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_BELLOWS_PUMP_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_BELLOWS_PUMP_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_BELLOWS_PUMP_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  forge -- a smithy's forge. Lit or cold, but nobody lights it by
    //  hand: the blacksmith component sets the state from who is working.
    // ------------------------------------------------------------
    "forge": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_FORGE_ID,
        _LANG_PROP_FORGE_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_FORGE_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_FORGE_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_FORGE_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_FORGE_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ "lit": 0, ]),

      PROP_TYPE_LIGHT: ([ "lit": 30, ]),

      PROP_TYPE_STATE_SUFFIXES: ([
        "lit": _LANG_PROP_FORGE_SUFFIX_LIT,
      ]),

      PROP_TYPE_LONG_SUFFIXES: ([
        "lit": _LANG_PROP_FORGE_LONG_LIT,
      ]),

      PROP_TYPE_LONG_SUFFIXES_UNSET_PLURAL: ([
        "lit": _LANG_PROP_FORGE_LONG_UNLIT_PLURAL,
      ]),

      PROP_TYPE_LONG_SUFFIXES_UNSET: ([
        "lit": _LANG_PROP_FORGE_LONG_UNLIT,
      ]),

      PROP_TYPE_ACTIONS: ([

        "warm": ([
          PROP_SPEC_KIND:           PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:          _LANG_PROP_FORGE_WARM_VERBS,
          PROP_SPEC_REQUIRES_STATE: ({ "lit" }),
          PROP_SPEC_MISSING_MSG:    _LANG_PROP_FORGE_NOT_LIT,
          PROP_SPEC_MSG_ME:         _LANG_PROP_FORGE_WARM_ME,
          PROP_SPEC_MSG_OTHERS:     _LANG_PROP_FORGE_WARM_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  alembic -- a laboratory's still. Stateless.
    // ------------------------------------------------------------
    "alembic": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_ALEMBIC_ID,
        _LANG_PROP_ALEMBIC_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_ALEMBIC_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_ALEMBIC_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_COPPER,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_ALEMBIC_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_ALEMBIC_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_COPPER }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "watch": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_ALEMBIC_WATCH_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_ALEMBIC_WATCH_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_ALEMBIC_WATCH_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  burner -- a laboratory's burner. Always lit: the laboratory
    //  component does not depend on who is working.
    // ------------------------------------------------------------
    "burner": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_BURNER_ID,
        _LANG_PROP_BURNER_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_BURNER_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_BURNER_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_METAL,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_BURNER_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_BURNER_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_METAL }),

      PROP_TYPE_DEFAULT_STATE: ([ "lit": 1, ]),

      PROP_TYPE_LIGHT: ([ "lit": 10, ]),

      PROP_TYPE_ACTIONS: ([

        "warm": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_BURNER_WARM_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_BURNER_WARM_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_BURNER_WARM_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  mortar -- a laboratory's mortar and pestle. Stateless.
    // ------------------------------------------------------------
    "mortar": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_MORTAR_ID,
        _LANG_PROP_MORTAR_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_MORTAR_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_MORTAR_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_MORTAR_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_MORTAR_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "grind": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_MORTAR_GRIND_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_MORTAR_GRIND_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_MORTAR_GRIND_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  tools -- a smith's tools hanging on the wall. Stateless.
    // ------------------------------------------------------------
    "tools": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_TOOLS_ID,
        _LANG_PROP_TOOLS_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_TOOLS_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_TOOLS_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_METAL,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_TOOLS_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_TOOLS_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_METAL }),
      PROP_TYPE_HIDE_MATERIAL: 1,

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "handle": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_TOOLS_HANDLE_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_TOOLS_HANDLE_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_TOOLS_HANDLE_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  shelf -- shelves where a shop shows its goods. Stateless.
    // ------------------------------------------------------------
    "shelf": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_SHELF_ID,
        _LANG_PROP_SHELF_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_SHELF_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_SHELF_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_FEMALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_SHELF_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_SHELF_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "browse": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_SHELF_BROWSE_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_SHELF_BROWSE_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_SHELF_BROWSE_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  well -- a village well with a stone curb. Stateless.
    // ------------------------------------------------------------
    "well": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_WELL_ID,
        _LANG_PROP_WELL_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_WELL_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_WELL_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_WELL_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_WELL_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "lean": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_WELL_LEAN_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_WELL_LEAN_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_WELL_LEAN_OTHERS,
        ]),

        "drink": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_WELL_DRINK_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_WELL_DRINK_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_WELL_DRINK_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  trough -- where livestock drink. Stateless.
    // ------------------------------------------------------------
    "trough": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_TROUGH_ID,
        _LANG_PROP_TROUGH_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_TROUGH_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_TROUGH_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_STONE,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_TROUGH_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_TROUGH_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      PROP_TYPE_ACTIONS: ([

        "drink": ([
          PROP_SPEC_KIND:       PROP_PLAN_GENERIC,
          PROP_SPEC_VERBS:      _LANG_PROP_TROUGH_DRINK_VERBS,
          PROP_SPEC_MSG_ME:     _LANG_PROP_TROUGH_DRINK_ME,
          PROP_SPEC_MSG_OTHERS: _LANG_PROP_TROUGH_DRINK_OTHERS,
        ]),

      ]),
    ]),

    // ------------------------------------------------------------
    //  manger -- where livestock feed. Stateless.
    // ------------------------------------------------------------
    "manger": ([

      PROP_TYPE_ID_LIST: ({
        _LANG_PROP_MANGER_ID,
        _LANG_PROP_MANGER_ID_ALIAS_1,
      }),

      PROP_TYPE_NOUN:             _LANG_PROP_MANGER_NOUN,
      PROP_TYPE_NOUN_PLURAL:      _LANG_PROP_MANGER_NOUN_PLURAL,
      PROP_TYPE_GENDER:           GENDER_MALE,
      PROP_TYPE_DEFAULT_MATERIAL: MAT_WOOD,

      PROP_TYPE_SHORT_KEY:  _LANG_PROP_MANGER_SHORT,
      PROP_TYPE_LONG_KEY:   _LANG_PROP_MANGER_LONG,
      PROP_TYPE_MATERIALS:  ({ MAT_STONE, MAT_WOOD }),

      PROP_TYPE_DEFAULT_STATE: ([ ]),

      // what it smells of, for the smell command
      PROP_TYPE_SENSES: ([ "smell": _LANG_PROP_MANGER_SMELL ]),

      PROP_TYPE_ACTIONS: ([

      ]),
    ]),

  ]);
}

mapping query_types() { return types; }
