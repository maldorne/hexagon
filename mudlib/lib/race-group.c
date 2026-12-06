/*
 * Base race group: a clan, a house, a tribe.
 *
 * A group object is a lean social object (like /lib/citizenship.c), carried by
 * a living as its race_group_ob. It holds the rules of the group and no player
 * data: who belongs to it, who holds each rank and the war points live in the
 * race groups handler, keyed by the name set here.
 *
 *   inherit "/lib/race-group.c";
 *
 *   void setup()
 *   {
 *     set_name("<group>");           // the id: a stable key, same as the file
 *     set_short("<Group>");          // never translated, items compare it
 *     set_races(({ "<race>" }));     // base race ids that may belong
 *     set_family("<family>");        // groups of a family fight each other
 *     set_joinable(1);               // a new character may be given it
 *     set_war(1);                    // kills against the family give points
 *     add_rank("member", "Member", 0, ({ }), 1);
 *     add_rank("leader", "Leader", 1, ({ }), 7);
 *     set_rank_rights("leader", ({ RIGHT_PROMOTE, RIGHT_EXILE }));
 *     set_leader_rule("", GENDER_FEMALE);
 *   }
 *
 * The ranks go from the lowest to the highest. The highest is the leader and
 * nobody is appointed to it: the handler computes who holds it from the
 * leader rule.
 */

#include <living/race-groups.h>

inherit "/lib/core/object.c";

private string * races;
private string family;
private int joinable, exiled, war;
private mixed * ranks;
private mapping rank_rights;
private string leader_guild;
private int leader_gender;

void create()
{
  races = ({ });
  family = "";
  joinable = 0;
  exiled = 0;
  war = 0;
  ranks = ({ });
  rank_rights = ([ ]);
  leader_guild = "";
  leader_gender = 0;
  ::create();
}

void set_races(string * list) { races = list ? list : ({ }); }
string * query_races() { return races; }

/**
 * Whether a race may belong. A race named admits every lineage of it, and a
 * group with no races admits anyone.
 */
int query_legal_race(string race)
{
  return !sizeof(races) || member_array(race, races) != -1;
}

int query_legal_player(object player)
{
  string base;

  if (!player)
    return 0;

  base = player->query_base_race_id();

  return query_legal_race(player->query_race_id()) ||
         (strlen(base) && query_legal_race(base));
}

void set_family(string str) { family = str ? str : ""; }

// The groups of a family compete for war points and share one exiled group;
// without one set, the family is the first race.
string query_family()
{
  if (strlen(family))
    return family;

  return sizeof(races) ? races[0] : "";
}

void set_joinable(int flag) { joinable = flag; }
int query_joinable() { return joinable; }

void set_exiled(int flag) { exiled = flag; }
int query_exiled() { return exiled; }

void set_war(int flag) { war = flag; }
int query_war() { return war; }

// The gender the group takes (0 any) is the object's own gender, set with
// set_gender(GENDER_MALE / GENDER_FEMALE).

/**
 * Adds a rank on top of the ones already added.
 *
 * @param id          the rank key
 * @param title       the rank name as a string, or a pair masculine/feminine
 * @param capacity    most holders at once, 0 for any number
 * @param promoted_by rank ids that may appoint into it, none: admins only
 * @param kill_points war points the killer's group gets for killing a holder
 * @param gender      the gender it takes, 0 any
 */
void add_rank(string id, mixed title, int capacity, string * promoted_by,
              int kill_points, varargs int gender)
{
  ranks += ({ ([ RANK_ID          : id,
                 RANK_TITLE       : title,
                 RANK_CAPACITY    : capacity,
                 RANK_PROMOTED_BY : promoted_by ? promoted_by : ({ }),
                 RANK_KILL_POINTS : kill_points,
                 RANK_GENDER      : gender ]) });
}

/**
 * The ranks from the lowest to the highest. A group that declares none has a
 * single one, member.
 */
mixed * query_ranks()
{
  if (!sizeof(ranks))
    return ({ ([ RANK_ID          : "member",
                 RANK_TITLE       : query_short(),
                 RANK_CAPACITY    : 0,
                 RANK_PROMOTED_BY : ({ }),
                 RANK_KILL_POINTS : 1,
                 RANK_GENDER      : 0 ]) });

  return ranks;
}

/** The index of a rank in query_ranks(), -1 when the group has none such. */
int query_rank_index(string id)
{
  mixed * list;
  int i;

  list = query_ranks();

  for (i = 0; i < sizeof(list); i++)
    if (list[i][RANK_ID] == id)
      return i;

  return -1;
}

mapping query_rank(string id)
{
  int i;

  i = query_rank_index(id);

  return (i == -1) ? nil : query_ranks()[i];
}

string query_lowest_rank() { return query_ranks()[0][RANK_ID]; }

string query_top_rank()
{
  mixed * list;

  list = query_ranks();
  return list[sizeof(list) - 1][RANK_ID];
}

/** Whether the group has a leader: it needs a rank above the lowest. */
int query_has_leader() { return sizeof(query_ranks()) > 1; }

/** The name of a rank for somebody of this gender. */
string query_rank_title(string id, varargs int gender)
{
  mapping rank;
  mixed title;

  rank = query_rank(id);

  if (!rank)
    return id;

  title = rank[RANK_TITLE];

  if (stringp(title))
    return title;

  if (!pointerp(title) || !sizeof(title))
    return id;

  return (gender == 2 && sizeof(title) > 1) ? title[1] : title[0];
}

/**
 * Sets what a rank holder may do. A rank with nothing set may only sponsor.
 *
 * @param rights RIGHT_PROMOTE, RIGHT_EXILE, RIGHT_READMIT, RIGHT_ADMIT,
 *               RIGHT_SPONSOR
 */
void set_rank_rights(string id, string * rights)
{
  rank_rights[id] = rights ? rights : ({ });
}

string * query_rank_rights(string id)
{
  return rank_rights[id] ? rank_rights[id] : ({ RIGHT_SPONSOR });
}

int has_right(string id, string right)
{
  return member_array(right, query_rank_rights(id)) != -1;
}

/**
 * Who holds the top rank, by the rule the handler applies: the member of this
 * gender (0 any) with the highest level in the guild, when one is named and
 * somebody belongs to it, and with the highest class level otherwise.
 *
 * @param guild  path of the preferred guild, "" for none
 * @param gender 0 any, GENDER_MALE or GENDER_FEMALE
 */
void set_leader_rule(string guild, int gender)
{
  leader_guild = guild ? guild : "";
  leader_gender = gender;
}

string query_leader_guild() { return leader_guild; }
int query_leader_gender() { return leader_gender; }

// The group channel of its members.
int query_channel() { return 1; }

/**
 * Called when a member starts to play: the handler checks the player against
 * the roster. NPCs carry a group by template and are not on any roster.
 */
void start_player(object pl)
{
  if (!pl || !pl->query_player())
    return;

  handler(RACE_GROUPS_HANDLER, this_object())->reconcile(pl, this_object());
}

/**
 * Called on the group of the victim: a player killed by a player of another
 * group of the family is worth war points to the killer's group.
 */
void on_death(object player, varargs object killer)
{
  if (!player || !killer || !player->query_player() || !killer->query_player())
    return;

  handler(RACE_GROUPS_HANDLER, this_object())->record_war_kill(player, killer);
}

/**
 * Called on the group of the killer: its roster entry takes the level the
 * kill may have raised.
 */
void on_kill(object player, object victim)
{
  if (!player || !player->query_player())
    return;

  handler(RACE_GROUPS_HANDLER, this_object())->refresh_member(player);
}

/** Leaving the game keeps the last level the roster knows. */
int player_quit(object player)
{
  if (player && player->query_player())
    handler(RACE_GROUPS_HANDLER, this_object())->refresh_member(player);

  return 1;
}
