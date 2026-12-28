# Race groups

The clans, houses and tribes of a race: a group object holds the rules, the
handler (`lib/handlers/race-groups.c`) holds who belongs to what. Reach the
handler with `handler("race-groups", ob)` so a game's own copy answers.

## Pieces

| file | what |
|---|---|
| `lib/race-group.c` | base of every group object: races, family, ranks, rights, leader rule |
| `lib/handlers/race-groups.c` | roster, leader, ranks, exile, sponsorship, war points, save |
| `include/living/race-groups.h` | policies, rights, the keys of the roster, war constants |
| `lib/cmds/player/{racegroup,sponsor,promote,demote,exile,readmit,admit}.c` | the verbs of members |
| `lib/cmds/admin/racegroups.c` | read and repair the roster |
| `lib/npc/components/race-group-giver.c` | the NPC that gives a new character a group (`choose`) |

A game adds `games/<game>/obj/race-groups/<race>/<id>.c` (one per group, in a
folder per race; `set_name` is the id and the file name; files straight in
`obj/race-groups/` are read too), and `games/<game>/handlers/race-groups.c`:

    inherit "/lib/handlers/race-groups";

    string query_save_file() { return "/save/games/<game>/race-groups.o"; }
    mapping query_join_policies() { return ([ "<race>" : JOIN_FREE ]); }

`is_sponsorable(target)` is the place where a game says where its characters
may still be given a group (the starting zone).

## Group objects

`set_name`, `set_short` (never translated: items and monster friends compare
it), `set_races`, `set_family` (groups of a family fight each other and share
one exiled group), `set_joinable`, `set_exiled`, `set_war`, `set_gender`
(0 any), `add_rank(id, title, capacity, promoted_by, kill_points, gender)` from
the lowest rank to the highest, `set_rank_rights(id, rights)` and
`set_leader_rule(guild, gender)`. The highest rank is the leader's.

A living keeps the path of its group. When the file is moved inside the
game, `query_race_group_ob()` finds it again by its id and keeps the new path.

## Roster

`groups[id]` keeps `members` (name -> rank, since, level, guild, guild level,
gender; an exile also `from`, `by`, `when`, `reason`), `points`, `leader` and
`forced`. A name is in at most one group, the one in the player's race group
slot. Nobody leaves alone.

- Joining: `choose` at the giver NPC. `query_join_options(player)` maps each
  joinable group of the race to `({ allowed, note })`. `JOIN_FREE` allows all;
  `JOIN_NOT_LEADER` refuses the group, or the groups tied, with most war points
  (all allowed when the points are all equal). A sponsorship allows its group
  whatever the policy.
- Login: the player's group object calls `reconcile`. A player the roster does
  not know is added at the lowest rank. A player the roster has in another
  group (exiled while away) is moved there two seconds later, when they are in
  a place that names their game, and their rank title is brought up to date.
- The roster keeps level, guild and gender of each member; they are refreshed
  at login, on each kill the member makes (`on_kill`), and at quit
  (`player_quit`), so a level raised is known by then.

## The leader

The top rank is never appointed. It goes to one member, computed from the
leader rule when somebody joins, is exiled, logs in, kills or quits: the member
of the rule's gender with the highest level in the preferred guild if any
belongs to it, otherwise the highest class level; a tie goes to the one longest
in the group. Members online count with what they are now. An admin may force a
leader (`racegroups set <name> <group> <top rank>`) and release it
(`racegroups free <group>`). The family is told when the leader changes.

## Ranks, exile, sponsorship

- `promote` needs `RIGHT_PROMOTE`, a rank listed in the target rank's
  `promoted_by`, a rank above the target's, room in the rank and its gender.
  `demote` takes the rank away. The leader is exiled or demoted only by an
  admin.
- `exile` needs `RIGHT_EXILE` and a rank above the target's: the member goes to
  the exiled group of the family, at its lowest rank, with the reason. Online
  the slot changes at once. `readmit` (`RIGHT_READMIT` in the group they came
  from, or an admin) sends them back; `admit` (`RIGHT_ADMIT`) takes an exile of
  the same family into the group if the gender fits and the lowest rank has
  room.
- `sponsor`: a member whose rank has `RIGHT_SPONSOR`, of a joinable group, names
  an online character with no group, of a fitting race. One sponsorship per
  member (a new one replaces it), thirty days, dropped when the target joins or
  the sponsor is exiled.

## War

A group with `set_war(1)` earns points when its member kills a player of
another group of the same family that also takes part: the `kill_points` of the
victim's rank. NPCs give nothing. A victim killed in the war is not worth
points again for 20 to 35 minutes (kept in memory, lost on reboot). The group
leading the family is never more than 15 points ahead of the second. The family
is told when the lead changes hands. `racegroups points <group> <n>` sets
points (`+n` and `-n` add).

## Titles

Every rank above the lowest is a title `<game>:<group>-<rank>` declared by the
game's titles handler with `from` `TITLE_FROM_RACE_GROUP`. The handler grants it
on promotion (the player wears it) and revokes every race group title that is
no longer theirs on demotion, exile and login (`titles->revoke`,
`living->remove_title`).

## Commands

`racegroup` (`gruporacial`), `sponsor` (`patrocinar`), `promote` (`ascender`),
`demote` (`degradar`), `exile` (`desterrar`), `readmit` (`readmitir`), `admit`
(`admitir`), `choose` (`elegir`, only at the giver). Admins: `racegroups`, or
`racegroup set|free|points|list|show`.

## The giver NPC

Template component `race-group-giver` with `required_quest` (`<game>:<quest>`),
`races` and `announce` (`$player$`, `$group$`). A gate asks
`query_race_group_ob()` of whoever tries to pass.
