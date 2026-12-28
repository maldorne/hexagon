/*
 * Families handler.
 *
 * The register of every family in a game and the only thing that knows who
 * belongs to whom: who is married to whom, whose child somebody is. A living
 * stores nothing about it; it asks here. What a family owns is on the books of
 * the areas its houses stand in, which say who owns each one.
 *
 * Keeping the relations here rather than on each living is what lets a family
 * survive its people. An NPC's savefile is deleted the moment it dies, so a
 * relation written on the individual dies with them and a generation stops
 * being nameable. The history below is the answer: every house keeps a record of
 * everyone who ever belonged to it and what became of them, and the living
 * members are simply those whose id still resolves to somebody.
 *
 * A member is named the same whether it is an NPC or a player -- "npc:<uuid>",
 * "player:<name>" -- so nothing here has to care which it holds. That is what
 * lets a player marry an NPC, or a family hold both.
 *
 * Every game has its own handler: /games/<game>/handlers/families.c inherits
 * this one and points query_save_file at its own file, so a surname is unique
 * within its game and the houses of one world have nothing to say about
 * another's. Reach it with handler("families", ob) -- never by path -- so the
 * register you get is the one belonging to ob's game.
 *
 *   families[surname] == ([ "citizenship": name,
 *                                 "areas":       ({ root area path }),
 *                                 "members":     ([ id : ([ "spouse":  id,
 *                                                           "widow_of": id,
 *                                                           "parents": ({ id }) ]) ]),
 *                                 "history":     ([ id : ([ "name": s,
 *                                                           "fate": s ]) ]) ])
 *
 * A surname is spent for good. When the last member dies the family is extinct:
 * its houses are freed, but the record and its history stay, and the name is
 * never minted again. A family holding a player never goes extinct on its own.
 */

#include <mud/config.h>
#include <living/family.h>
#include <namegen.h>
#include <areas/area.h>
#include <basic/gender.h>

inherit "/lib/core/object.c";

//   families:  ([ surname : family record ])
//   member_of: ([ member id : surname ]), so a living finds its house without
//              walking the register
mapping families;
mapping member_of;

private void _save();
string query_save_file();
private void _vacate_houses(string surname, string hint);
private object * _recorded_areas(string surname);
private object * _holding_areas(string surname, string hint);
int is_extinct(string surname);

void create()
{
  families = ([ ]);
  member_of = ([ ]);
  ::create();
  restore_object(query_save_file(), 1);
}

// Where this register is kept. A game's own handler overrides it to point at
// /save/games/<game>/families.o; the shared one answers for anybody without.
string query_save_file()
{
  return FAMILY_SAVE;
}

void setup()
{
  string name;
  int cnum;

  // Anticloning: only the master instance loaded through handler() should
  // exist. The path is not compared, so a game's own subclass passes; any
  // actual clone (file_name suffixed with #N) is destroyed.
  if (sscanf(file_name(this_object()), "%s#%d", name, cnum) == 2)
    dest_me();
}

private void _save()
{
  save_object(query_save_file(), 1);
}

// ---------------------------------------------------------------------------
// Reading
// ---------------------------------------------------------------------------

string * query_families()
{
  return map_indices(families);
}

mapping query_family(string surname)
{
  return families[surname];
}

int has_family(string surname)
{
  return families[surname] ? 1 : 0;
}

// The surname somebody belongs to, or nil. This is the lookup every living
// does, so it is an index rather than a walk of the register.
string query_member_family(string id)
{
  return member_of[id];
}

string * query_members(string surname)
{
  mapping family;

  family = query_family(surname);
  return family ? map_indices(family[FAMILY_MEMBERS]) : ({ });
}

// Everyone the house has ever held and what became of each: the living, the
// dead, and those who married into another house. This is what makes a
// genealogy possible after the people in it are gone.
mapping query_history(string surname)
{
  mapping family;

  family = query_family(surname);
  return family ? family[FAMILY_HISTORY] : ([ ]);
}

string query_member_name(string surname, string id)
{
  mapping history;

  history = query_history(surname);
  return (history[id] && history[id][FAMILY_NAME])
           ? history[id][FAMILY_NAME] : id;
}

string query_spouse(string id)
{
  mapping family;
  string surname;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return nil;

  return family[FAMILY_MEMBERS][id][FAMILY_SPOUSE];
}

// Whether somebody is married or has been: a widow counts as much as a wife.
int has_been_married(string id)
{
  mapping family;
  string surname;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return 0;

  return family[FAMILY_MEMBERS][id][FAMILY_SPOUSE] ||
         family[FAMILY_MEMBERS][id][FAMILY_WIDOW_OF];
}

string * query_parents(string id)
{
  mapping family;
  string surname;
  mixed parents;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return ({ });

  parents = family[FAMILY_MEMBERS][id][FAMILY_PARENTS];
  return pointerp(parents) ? parents : ({ });
}

// Whose children somebody is. Not stored: it is the inverse of parents, read
// off the members and the history together, so it cannot fall out of step with
// them -- and the history is what keeps a daughter who married into another house
// answerable here, where her parents still live.
string * query_children(string id)
{
  mapping family, members;
  string surname;
  string * ids, * out;
  int i;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family)
    return ({ });

  members = family[FAMILY_MEMBERS];
  ids = map_indices(members);
  out = ({ });

  for (i = 0; i < sizeof(ids); i++)
    if (pointerp(members[ids[i]][FAMILY_PARENTS]) &&
        member_array(id, members[ids[i]][FAMILY_PARENTS]) != -1)
      out += ({ ids[i] });

  return out;
}

// Siblings share a parent. Derived for the same reason children are.
string * query_siblings(string id)
{
  mapping family, members;
  string surname;
  string * ids, * mine, * out;
  int i;

  mine = query_parents(id);
  if (!sizeof(mine))
    return ({ });

  surname = query_member_family(id);
  family = query_family(surname);
  members = family[FAMILY_MEMBERS];
  ids = map_indices(members);
  out = ({ });

  for (i = 0; i < sizeof(ids); i++)
    if (ids[i] != id && pointerp(members[ids[i]][FAMILY_PARENTS]) &&
        sizeof(members[ids[i]][FAMILY_PARENTS] & mine))
      out += ({ ids[i] });

  return out;
}

// ---------------------------------------------------------------------------
// Founding
// ---------------------------------------------------------------------------

// Ask the citizenship's pool for a surname nobody here has used. The
// register never forgets a name, so an extinct family's surname is spent too:
// two houses of the same name, generations apart, would make the history a lie.
string mint_surname(string citizenship)
{
  mixed style, name;
  int i;

  if (!citizenship || !strlen(citizenship))
    return nil;

  // a culture with no surname pool founds no families; the generator would
  // otherwise fall back to the given-name list and mint a first name
  style = load_object(citizenship)->query_surname_style();
  if (!stringp(style) || !strlen(style))
    return nil;

  for (i = 0; i < FAMILY_MINT_TRIES; i++)
  {
    name = NAMEGEN_OB->generate_for(style, "surname", 3, 4, 12);
    if (!stringp(name) || !strlen(name))
      return nil;

    name = capitalize(name);
    if (!has_family(name))
      return name;
  }

  return nil;
}

// Start a family. The citizenship is the path of the culture it belongs to,
// which is what its surnames and its descent are read from later.
int found_family(string surname, string citizenship)
{
  mapping all;

  if (!surname || !strlen(surname))
    return 0;

  all = families;
  if (all[surname])
    return 0;

  all[surname] = ([ FAMILY_CITIZENSHIP: citizenship ? citizenship : "",
                    FAMILY_MEMBERS:     ([ ]),
                    FAMILY_HISTORY:     ([ ]) ]);
  _save();
  return 1;
}

/**
 * Give a family another surname: its record, its members and the houses on the
 * books of every community of the game move to the new one. The old surname is
 * forgotten, not spent. Members already in the world answer to the new surname
 * the next time they are materialized.
 */
int rename_family(string old_surname, string new_surname)
{
  object * areas;
  string * ids, * files;
  int i, j;

  if (!old_surname || !new_surname || !strlen(new_surname) ||
      !families[old_surname] || families[new_surname])
    return 0;

  // the books to amend are found through the old record, so ask before it goes
  areas = _recorded_areas(old_surname);

  families[new_surname] = families[old_surname];
  map_delete(families, old_surname);

  ids = map_indices(member_of);
  for (i = 0; i < sizeof(ids); i++)
    if (member_of[ids[i]] == old_surname)
      member_of[ids[i]] = new_surname;

  for (i = 0; i < sizeof(areas); i++)
  {
    files = (string *)areas[i]->query_houses_owned_by(old_surname);
    for (j = 0; j < sizeof(files); j++)
      areas[i]->set_house_owner(files[j], new_surname);
  }

  _save();
  return 1;
}

// ---------------------------------------------------------------------------
// Membership
// ---------------------------------------------------------------------------

// Take somebody in. `name` is what to call them afterwards: the history keeps it
// so the dead stay nameable once their savefile is gone.
int add_member(string surname, string id, string name)
{
  mapping family;

  family = query_family(surname);
  if (!family || !id || !strlen(id))
    return 0;

  // a house that has died out stays history: its name is never taken up again
  if (family[FAMILY_MEMBERS][id] || is_extinct(surname))
    return 0;

  family[FAMILY_MEMBERS][id] = ([ ]);
  family[FAMILY_HISTORY][id] = ([ FAMILY_NAME: name ? name : id ]);
  member_of[id] = surname;
  _save();
  return 1;
}

// Write down the name somebody goes by, when the history only knows them by id.
// An NPC can join a house before it has been named, and the history is the only
// place that will still name it once its savefile is gone.
void set_member_name(string id, string name)
{
  mapping history;
  string surname;

  surname = query_member_family(id);
  if (!surname || !name || !strlen(name))
    return;

  history = query_history(surname);
  if (!history[id] || history[id][FAMILY_NAME] == name)
    return;

  if (history[id][FAMILY_NAME] && history[id][FAMILY_NAME] != id)
    return;

  history[id][FAMILY_NAME] = name;
  _save();
}

// Somebody married out. They leave the members but stay in the history, marked
// with where they went -- which is how the house they left can still say whose
// children they were.
int marry_out(string id, string into)
{
  mapping family;
  string surname;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return 0;

  map_delete(family[FAMILY_MEMBERS], id);
  if (family[FAMILY_HISTORY][id])
    family[FAMILY_HISTORY][id][FAMILY_FATE] = FAMILY_MARRIED + " " + into;
  map_delete(member_of, id);

  // a house nobody lives in holds nothing, however it emptied: the last of a
  // line marrying away leaves the roof as free as the last of it dying
  if (!map_sizeof(family[FAMILY_MEMBERS]))
    _vacate_houses(surname, nil);

  _save();
  return 1;
}

/**
 * Undoes a marriage. Neither spouse is married any longer, and `leaver`, the
 * one who came into the house by the wedding, leaves it: the history keeps them,
 * marked as divorced, and they are free to found or join another house.
 *
 * @param  id      either spouse
 * @param  leaver  the spouse who leaves the house
 * @return 1 when the marriage was undone
 */
int divorce(string id, string leaver)
{
  mapping family, members;
  string surname, other;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return 0;

  members = family[FAMILY_MEMBERS];
  other = members[id][FAMILY_SPOUSE];
  if (!other || (leaver != id && leaver != other) || !members[other])
    return 0;

  map_delete(members[id], FAMILY_SPOUSE);
  map_delete(members[other], FAMILY_SPOUSE);

  map_delete(members, leaver);
  if (family[FAMILY_HISTORY][leaver])
    family[FAMILY_HISTORY][leaver][FAMILY_FATE] = FAMILY_DIVORCED;
  map_delete(member_of, leaver);

  _save();
  return 1;
}

/**
 * Records that the books of a community hold a house in a family's name, so
 * that when the family dies out only the communities that matter are asked to
 * free it.
 *
 * @param surname    the family
 * @param area_path  path of the community's root area
 */
void note_house_area(string surname, string area_path)
{
  mapping family;

  family = query_family(surname);
  if (!family || !area_path || !strlen(area_path))
    return;

  if (!pointerp(family[FAMILY_AREAS]))
    family[FAMILY_AREAS] = ({ });
  if (member_array(area_path, family[FAMILY_AREAS]) != -1)
    return;

  family[FAMILY_AREAS] += ({ area_path });
  _save();
}

// Ticks a reindex_house_areas step leaves unspent before going on in a call_out.
#define FAMILY_REINDEX_TICK_MARGIN 2000000

/**
 * Records on every family the root areas whose books hold a house in its name,
 * by reading the books of every area of the game. A one-off for registers that
 * predate FAMILY_AREAS (note_house_area keeps it current afterwards). Runs in
 * the background, one call_out per batch of areas, so it never blows the tick
 * limit; an area nobody had loaded is let go again at once.
 *
 * @param who    the administrator told when it ends
 * @param paths  the areas still to read (nil: every area of the game)
 * @param found  the number of (family, area) records added so far
 */
void reindex_house_areas(object who, varargs string * paths, int found)
{
  object area;
  mapping owners;
  mapping family;
  string path, root, * names;
  int left, was_loaded, i;

  if (!paths)
    paths = (string *)AREA_HANDLER->query_area_paths(
              game_from_path(object_name(this_object())));

  while (sizeof(paths))
  {
    left = eval_cost();
    if (left >= 0 && left < FAMILY_REINDEX_TICK_MARGIN)
    {
      call_out("reindex_house_areas", 0, who, paths, found);
      return;
    }

    path = paths[0];
    paths = paths[1 ..];

    was_loaded = AREA_HANDLER->is_area_loaded(path);
    area = AREA_HANDLER->query_area(path);
    if (!area)
      continue;

    if (area->query_root_area() == area)
    {
      root = (string)area->query_area_path();
      owners = (mapping)area->query_house_owners();
      names = map_values(owners);
      for (i = 0; i < sizeof(names); i++)
      {
        family = query_family(names[i]);
        if (!family)
          continue;
        if (!pointerp(family[FAMILY_AREAS]))
          family[FAMILY_AREAS] = ({ });
        if (member_array(root, family[FAMILY_AREAS]) == -1)
        {
          family[FAMILY_AREAS] += ({ root });
          found++;
        }
      }
    }

    if (!was_loaded)
      AREA_HANDLER->release_area(path);
  }

  _save();
  if (who)
    tell_object(who, "Families reindexed: " + found +
                " house area record(s) added.\n");
}

// Somebody died. They leave the members and are marked in the history. If nobody
// living is left the family is extinct: its properties are freed, and the
// record stays as history so the name is never minted again. `hint` is the root
// area path of the community the person belonged to, when the caller knows it.
int record_death(string id, varargs string hint)
{
  mapping family, members;
  string surname;
  string * ids;
  int i;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return 0;

  members = family[FAMILY_MEMBERS];

  // a widow is not still married to the dead, but remembers having been
  ids = map_indices(members);
  for (i = 0; i < sizeof(ids); i++)
    if (members[ids[i]][FAMILY_SPOUSE] == id)
    {
      map_delete(members[ids[i]], FAMILY_SPOUSE);
      members[ids[i]][FAMILY_WIDOW_OF] = id;
    }

  map_delete(members, id);
  if (family[FAMILY_HISTORY][id])
    family[FAMILY_HISTORY][id][FAMILY_FATE] = FAMILY_DIED;
  map_delete(member_of, id);

  if (!map_sizeof(members))
    _vacate_houses(surname, hint);

  _save();
  return 1;
}

/**
 * A player that retires leaves their family as if they had died: the spouse
 * is left a widow, the history keeps the name, and the houses of a family left
 * without members are freed. Nothing happens for a player in no family.
 *
 * @param name name of the retired character
 */
void retire_user(string name)
{
  if (!this_user() || (this_user()->player() &&
      this_user()->player()->query_name() != name && !this_user()->query_admin()))
    return;

  record_death(FAMILY_PLAYER + name);
}

// The communities whose books hold a house in a family's name: the root areas
// recorded on the family (FAMILY_AREAS). Only those are loaded; the rest of
// the game's areas are left alone.
private object * _recorded_areas(string surname)
{
  mapping family;
  object * out;
  int i;

  family = query_family(surname);
  out = ({ });
  if (!family || !pointerp(family[FAMILY_AREAS]))
    return out;

  for (i = 0; i < sizeof(family[FAMILY_AREAS]); i++)
  {
    object area;

    area = AREA_HANDLER->query_area(family[FAMILY_AREAS][i]);
    if (area && area->query_root_area() == area && member_array(area, out) == -1)
      out += ({ area });
  }

  return out;
}

/**
 * The communities (root areas) that keep a house in a family's name, as
 * recorded on the family.
 *
 * @param surname  the family
 */
object * query_family_communities(string surname)
{
  return _recorded_areas(surname);
}

// The communities that may hold a house in a family's name: the ones the family
// has been recorded in, the one the caller names and any whose books are in
// memory already. Nothing is loaded to find out, so the rest of the game's
// areas are left alone.
private object * _holding_areas(string surname, string hint)
{
  mapping family;
  string * paths, * known;
  object * out;
  string game;
  int i;

  family = query_family(surname);
  known = ({ });
  if (family && pointerp(family[FAMILY_AREAS]))
    known += family[FAMILY_AREAS];
  if (hint && strlen(hint))
    known += ({ hint });

  game = game_from_path(object_name(this_object()));
  paths = (string *)AREA_HANDLER->query_area_paths(game);
  for (i = 0; i < sizeof(paths); i++)
    if (member_array(paths[i], known) == -1 &&
        AREA_HANDLER->is_area_loaded(paths[i]))
      known += ({ paths[i] });

  out = ({ });
  for (i = 0; i < sizeof(known); i++)
  {
    object area;

    area = AREA_HANDLER->query_area(known[i]);
    if (area && area->query_root_area() == area && member_array(area, out) == -1)
      out += ({ area });
  }

  return out;
}

// A house that has nobody left gives up everything it owned: every house on the
// books in its name stands empty and unowned, so the next family can move in.
private void _vacate_houses(string surname, string hint)
{
  object * areas;
  int i;

  areas = _holding_areas(surname, hint);
  for (i = 0; i < sizeof(areas); i++)
    areas[i]->vacate_houses_of(surname);
}

// Whether a house has died out: it held people once and holds none now. A house
// just founded and not yet moved into is empty but not extinct, and the history is
// what tells the two apart. A house with a player in it is never extinct on its
// own, which this answers for free: the player is a member until they leave.
int is_extinct(string surname)
{
  mapping family;

  family = query_family(surname);
  if (!family)
    return 0;

  return !map_sizeof(family[FAMILY_MEMBERS]) &&
          map_sizeof(family[FAMILY_HISTORY]);
}

// ---------------------------------------------------------------------------
// Relations
// ---------------------------------------------------------------------------

// Marry two members of the same family. Moving the incomer into their spouse's
// family is the caller's business (see the descent rule on the citizenship);
// by the time this runs they are both here.
int set_spouse(string id, string other)
{
  mapping family;
  string surname;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id] || !family[FAMILY_MEMBERS][other])
    return 0;

  family[FAMILY_MEMBERS][id][FAMILY_SPOUSE] = other;
  family[FAMILY_MEMBERS][other][FAMILY_SPOUSE] = id;
  _save();
  return 1;
}

// Marry two people, one of whom at least belongs to a house. Each is given as
// ([ "id": family id, "name": what to call them, "gender": GENDER_* ]), so
// nobody has to be in the world for it. Which of them moves is the land's
// business, not theirs: `rule` is the descent of the citizenship the wedding
// happens under, which is the only answer that does not depend on who is asked
// first. Returns the surname they share afterwards, or nil.
string wed(mapping who, mapping other, string rule)
{
  mapping keeps, joins, swap;
  string kept, left;

  if (!who || !other || who["id"] == other["id"])
    return nil;
  if (!query_member_family(who["id"]) && !query_member_family(other["id"]))
    return nil;

  if (rule == DESCENT_MATRILINEAL)
    keeps = (who["gender"] == GENDER_FEMALE) ? who : other;
  else
    keeps = (who["gender"] == GENDER_FEMALE) ? other : who;
  joins = (keeps == who) ? other : who;

  // the one who would keep the house has none: the other's stands instead
  if (!query_member_family(keeps["id"]))
  {
    swap = keeps;
    keeps = joins;
    joins = swap;
  }

  kept = query_member_family(keeps["id"]);
  left = query_member_family(joins["id"]);

  if (left && left != kept)
    marry_out(joins["id"], kept);

  if (left != kept)
    add_member(kept, joins["id"], joins["name"]);

  if (!set_spouse(who["id"], other["id"]))
    return nil;

  return kept;
}

// Whose child somebody is. The parents may be in another house -- a mother who
// married out keeps her children here -- so they are ids, not members.
int set_parents(string id, string * parents)
{
  mapping family;
  string surname;

  surname = query_member_family(id);
  family = surname ? query_family(surname) : nil;
  if (!family || !family[FAMILY_MEMBERS][id])
    return 0;

  family[FAMILY_MEMBERS][id][FAMILY_PARENTS] = parents ? parents : ({ });
  _save();
  return 1;
}

// ---------------------------------------------------------------------------
// Property
// ---------------------------------------------------------------------------

// The houses a family owns, read off the books of the communities recorded on
// the family.
string * query_houses(string surname)
{
  object * areas;
  string * out;
  int i;

  areas = _recorded_areas(surname);
  out = ({ });
  for (i = 0; i < sizeof(areas); i++)
    out += (string *)areas[i]->query_houses_owned_by(surname);

  return out;
}

// The families holding property inside an area, so a builder can be told what a
// wipe would take with it. `area_path` is the area's own (query_area_path), the
// save directory every house file inside it starts with.
string * query_area_families(string area_path)
{
  object * areas;
  string prefix;
  string * out, * paths, * names;
  int i, j;

  if (!area_path || !strlen(area_path))
    return ({ });

  prefix = area_path;
  out = ({ });

  // only the communities some family is recorded in can hold a house
  paths = ({ });
  names = map_indices(families);
  for (i = 0; i < sizeof(names); i++)
  {
    if (!pointerp(families[names[i]][FAMILY_AREAS]))
      continue;
    for (j = 0; j < sizeof(families[names[i]][FAMILY_AREAS]); j++)
      if (member_array(families[names[i]][FAMILY_AREAS][j], paths) == -1)
        paths += ({ families[names[i]][FAMILY_AREAS][j] });
  }

  areas = ({ });
  for (i = 0; i < sizeof(paths); i++)
  {
    object area;

    area = AREA_HANDLER->query_area(paths[i]);
    if (area && area->query_root_area() == area && member_array(area, areas) == -1)
      areas += ({ area });
  }

  for (i = 0; i < sizeof(areas); i++)
  {
    mapping owners;
    string * files;

    owners = (mapping)areas[i]->query_house_owners();
    files = map_indices(owners);
    for (j = 0; j < sizeof(files); j++)
      if (strlen(files[j]) >= strlen(prefix) &&
          files[j][0 .. strlen(prefix) - 1] == prefix &&
          member_array(owners[files[j]], out) == -1)
        out += ({ owners[files[j]] });
  }

  return out;
}
