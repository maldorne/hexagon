
// The census: the area's individual NPCs.
//
// A census row is a person the world refers to one by one -- a citizen staffing
// a job, the unique filling a POI vacancy, a posted watch, a traveller the
// population sweep placed on a road. Each carries a uuid
// and a savefile of its own, which is exactly what tells it apart from the
// anonymous monsters counted elsewhere. The row itself stays lean (who, where,
// what post); everything individual about the NPC -- gender, level, inventory,
// its generated name and its workplace -- lives on its own npc.o, written whole
// when the person is created (create_npc). Where it lives is on the area's books
// of houses.
//
// This file owns `npc_census` and the whole create / materialize / drain / die
// cycle around it. Creation is the crossroads of the area: it reads the type
// template, the jobs the settlement offers and the citizenship, so most of
// what it does is asking other pieces for their part.

#include <room/location.h>
#include <areas/area.h>
#include <areas/poi.h>
#include <areas/vacancy.h>
#include <living/persisted.h>
#include <living/races.h>
#include <living/family.h>
#include <basic/gender.h>

// The area's individuals:
//   ([ uuid : ([ "source": template_id, "current_location": location_file,
//                "savefile": npc.o path, "vacancy"/"works_at": ... ]) ])
mapping npc_census;

void create()
{
  npc_census = ([ ]);
}

// The census this area works from. An area that delegates its population reads
// and writes its community's census, not its own -- its own stays empty. The
// mapping is handed back by reference, so a caller that adds or edits a row is
// editing the community's, and save_me() writes it where it lives.
mapping query_npc_census()
{
  object owner;

  owner = (object)this_object()->query_root_area();
  return owner == this_object() ? npc_census
                                : (mapping)owner->query_npc_census();
}

// What the books remember about a person, copied off them when they are created
// and whenever they are in the world: enough to name, rank and pair everybody
// without loading anyone. The person is the authority; this is read by reports
// and by the housing pass. Where they live is not here -- the books of houses
// know that already. `unsaved` leaves the write to a caller that updates many.
void update_npc_info(string uuid, object npc, varargs int unsaved)
{
  mapping entry;
  mixed given;
  int changed;

  entry = query_npc_census()[uuid];
  if (!entry || !npc)
    return;

  changed = 0;
  given = npc->query_given_name();
  if (stringp(given) && strlen(given) && entry["name"] != given)
  {
    entry["name"] = given;
    changed = 1;
  }
  if (entry["gender"] != npc->query_gender())
  {
    entry["gender"] = npc->query_gender();
    changed = 1;
  }
  if (entry["level"] != npc->query_level())
  {
    entry["level"] = npc->query_level();
    changed = 1;
  }

  if (changed && !unsaved)
    this_object()->mark_dirty();
}

// How many NPCs of `source` the census holds across the whole area, materialized
// or not. The counterpart of query_monster_live_count for the named half of the
// population; query_total_live_count adds the two.
int query_npc_live_count(string source)
{
  mapping census;
  string * ids;
  int i, n;

  // resolved once: from a child area every lookup climbs to the root
  census = query_npc_census();
  ids = map_indices(census);
  for (i = 0; i < sizeof(ids); i++)
    if (census[ids[i]]["source"] == source)
      n++;

  return n;
}

/**
 * How many people of `source` the census holds as this area's share of the
 * type, wherever they are now: what the population sweep measures the share
 * against, since a community shares one census and its people wander. Somebody
 * written before shares were recorded is given, once, the share of the area
 * they stand in.
 */
int query_npc_share_count(string source)
{
  string * ids;
  mapping census;
  string mine;
  int i, n, changed;

  mine = (string)this_object()->query_area_path();
  census = query_npc_census();
  ids = map_indices(census);
  for (i = 0; i < sizeof(ids); i++)
  {
    mapping row;

    row = census[ids[i]];
    if (row["source"] != source || row[CENSUS_VACANCY])
      continue;

    if (!stringp(row[CENSUS_SHARE]))
    {
      object owner;

      owner = stringp(row[CENSUS_LOCATION])
        ? load_object(LOCATION_HANDLER)->
            query_area_from_location_file_name(row[CENSUS_LOCATION])
        : nil;
      if (!owner)
        continue;
      row[CENSUS_SHARE] = (string)owner->query_area_path();
      changed = 1;
    }

    if (row[CENSUS_SHARE] == mine)
      n++;
  }

  if (changed)
    this_object()->save_me();

  return n;
}

// The people the population sweep places: sentient kinds on the roster that
// nothing else gives a place to. A job places its holders and a house its
// residents, so the types a post draws from and the ones entitled to a house
// are left out; what remains -- travellers, pilgrims, the odd old man -- is born
// where the rooms declared it, as the fauna is, but as a person of the census.
string * query_unplaced_people_sources()
{
  mapping caps, posts;
  string * sources, * out;
  string game;
  int i;

  game = game_from_path((string)this_object()->query_area_path());
  caps = (mapping)this_object()->query_npc_caps();
  posts = (mapping)this_object()->query_vacancy_sources();
  sources = map_indices(caps);
  out = ({ });

  for (i = 0; i < sizeof(sources); i++)
  {
    mapping t;

    if (posts[sources[i]] || caps[sources[i]]["resident"])
      continue;

    t = BESTIARY_HANDLER->query_template(game, sources[i]);
    if (t && t["sentient"])
      out += ({ sources[i] });
  }

  return out;
}

// Census entries assigned to a given location file.
private string * query_census_uuids_at(string location_file)
{
  mapping census;
  string * ids, * ret;
  int i;

  // read once: in a delegating area every read walks up to the root
  census = query_npc_census();
  ids = map_indices(census);
  ret = ({ });
  for (i = 0; i < sizeof(ids); i++)
    if (census[ids[i]][CENSUS_LOCATION] == location_file)
      ret += ({ ids[i] });

  return ret;
}

// Whether a timetable ever sends somebody to work, which needs a workplace.
private int _sends_to_work(mapping timetable)
{
  mixed * entries;
  int i;

  entries = map_values(timetable);
  for (i = 0; i < sizeof(entries); i++)
    if (mappingp(entries[i]) && entries[i]["goto"] == "work")
      return 1;
  return 0;
}

// Rebuild a template timetable read from JSON (string hour keys "6"/"20") into
// the int-keyed mapping the schedule component and the hour index expect. Entry
// values (goto/msg) keep their string keys untouched.
private mapping _int_keyed_hours(mapping m)
{
  mapping out;
  string * keys;
  int i;

  out = ([ ]);
  if (!mappingp(m))
    return out;
  keys = map_indices(m);
  for (i = 0; i < sizeof(keys); i++)
    out[atoi(keys[i])] = m[keys[i]];

  return out;
}

// A generic NPC stamped with a census row's identity, not yet read from disk or
// placed anywhere.
private object _clone_npc(string id)
{
  mapping entry;
  object npc;

  entry = query_npc_census()[id];
  npc = clone_object(GENERIC_NPC);
  if (!npc)
    return nil;

  npc->set_uuid(id);
  npc->set_npc_game(game_from_path((string)this_object()->query_area_path()));
  npc->set_npc_area_path((string)this_object()->query_area_path());
  npc->set_npc_source(entry["source"]);
  if (entry["poi"])
    npc->set_npc_poi(entry["poi"]);

  return npc;
}

// Where a person of the type `t` comes from: ({ nationality, naming, people }),
// the citizenship they are a subject of and the one their name and race are
// drawn from, as paths ("" for none), and the node of the diplomacy graph whose
// people they are born among, which may declare their races and names. The area answers both, unless the type says its
// people come from elsewhere: a template "citizenship" names one, or a list to
// draw one from, and an empty one makes them nobody's subjects while they are
// still named like the land they are born in.
private string * query_birth_citizenships(mapping t)
{
  mixed choice;
  string game, root;

  if (!t || undefinedp(t["citizenship"]))
    return ({ (string)this_object()->query_root_citizenship_path(),
              (string)this_object()->query_naming_citizenship_path(),
              (string)this_object()->query_naming_citizenship() });

  choice = t["citizenship"];
  if (pointerp(choice))
    choice = sizeof(choice) ? choice[random(sizeof(choice))] : "";

  if (!stringp(choice) || !strlen(choice))
    return ({ "", (string)this_object()->query_naming_citizenship_path(),
              (string)this_object()->query_naming_citizenship() });

  // a citizenship under another one carries the one at the top, as the area's
  // own does
  game = game_from_path((string)this_object()->query_area_path());
  root = handler("diplomacy", this_object())->query_root_citizenship(choice);
  if (!root || !strlen(root))
    root = choice;

  root = "/games/" + game + "/obj/citizenships/" + root + ".c";
  return ({ root, root, choice });
}

// The race a template fixes for its people (its "social_obs" race), or nil.
// Somebody of that race is born of it wherever they live, among a people of
// another race too. A list of races draws one each time it is asked, so the
// caller asks once per person.
private string _template_race(mapping t)
{
  mixed race;

  if (!t || !mappingp(t["social_obs"]))
    return nil;

  race = t["social_obs"]["race"];
  if (pointerp(race))
    race = sizeof(race) ? race[random(sizeof(race))] : nil;
  return (stringp(race) && strlen(race)) ? race : nil;
}

// Name a citizen from the naming style of the citizenship it is born under,
// by its gender, and store it on the NPC. Somebody whose template fixes the
// race (`race`, nil otherwise) is named like that race, when the race has a
// name style. A citizenship with no name style leaves the NPC unnamed. Must run
// before the template: monster::set_name keeps the first name it is given.
private void _name_citizen(object npc, string * origin, string race)
{
  mixed gname, style;

  if (race)
    style = load_object(race)->query_name_style();
  if (!stringp(style) || !strlen(style))
    style = handler("diplomacy", this_object())->query_people_name_style(origin[2]);

  // No (string) cast here: that is a conversion kfun, not a type assertion,
  // and it errors on nil -- which is what a citizenship with no name style
  // hands back.
  gname = this_object()->generate_citizen_name((int)npc->query_gender(),
    origin[1], style);
  if (stringp(gname) && strlen(gname))
    npc->set_given_name(gname);
}

/**
 * Enrols a person in the social object of the job they hold. A job is a social
 * object like a race or a citizenship, and the games that model one keep it
 * under obj/jobs. Somebody enrolled for a job the game has a file for is
 * stamped with it; a job with no file is just a name the settlement uses, and
 * nothing is stamped.
 *
 * @param npc  the person, in the world or not
 * @param job  the job's name
 * @return     1 if the game has an object for the job and the person was
 *             handed to it
 */
int enrol_in_job(object npc, string job)
{
  string trade;

  if (!npc || !job || !strlen(job))
    return 0;

  trade = "/games/" + game_from_path((string)this_object()->query_area_path()) +
          "/obj/jobs/" + job + ".c";
  if (file_size(trade) < 0)
    return 0;

  npc->set_job_ob(trade);
  return 1;
}

// Write the npc.o of a census row's person, complete. Who somebody is comes from
// its owners: the type's template says how the people of this trade look, talk
// and behave; the citizenship draws the race and the name; the area sets the
// level and the stats; the post gives the class, the workplace and the kit. All
// of it is decided here, once. The body is a passing clone, never placed in the
// world: it exists to be saved and is gone when this returns. Returns 1 if the
// npc.o was written.
private int _build_npc(string id)
{
  mapping entry, job, t;
  mixed * equipment;
  mixed cpath;
  object npc;
  string game, source, fixed_race;
  string * origin;
  int ok;

  entry = query_npc_census()[id];
  if (!entry)
    return 0;

  npc = _clone_npc(id);
  if (!npc)
    return 0;

  game = (string)npc->query_npc_game();
  source = entry["source"];
  job = entry[CENSUS_VACANCY]
          ? (mapping)this_object()->query_vacancy(entry[CENSUS_VACANCY])
          : nil;
  t = (mapping)this_object()->query_area_template(game, source);

  // Gender comes from the type: a template that fixes one hands it over, a
  // bimodal one rolls between the genders it can actually describe. Sentience
  // does not enter into it -- an NPC with a proper name still cannot be a gender
  // its template has no words for.
  npc->set_gender((int)this_object()->decide_gender(game, source));

  // where this person comes from, decided now and kept for life
  origin = query_birth_citizenships(t);
  // the race the type fixes, drawn once when it lists several
  fixed_race = _template_race(t);

  // A sentient citizen's proper name is generated using its gender and stored
  // on the NPC itself (npc_given_name -> npc.o) because id.c's `name` is static
  // and never saved. Before the template: monster::set_name takes only the
  // first name, so ours wins and the template's generic one becomes an alias.
  // A template with "proper_name" is one particular person: it keeps the name
  // it gives. A "unique" one keeps its template's short and race but is named
  // like any citizen; the name shows only when it is examined.
  if (t && t["sentient"] && !t["proper_name"])
    _name_citizen(npc, origin, fixed_race);

  // What people this one is: the citizenship declares which races it is made
  // of and each citizen born here draws from that pool, so a trade authored
  // for one town staffs another without a second source and a mixed
  // citizenship comes out mixed. Fauna and the unnamed filler keep the race
  // their type gives them.
  //
  // The pool is the naming citizenship's, not the nationality's: a road
  // between two towns makes nobody its subject, but its travellers are still
  // people of the region they walk through.
  //
  // A node of the diplomacy graph may say which people are born under it (a
  // village of another people inside a realm); it overrides the citizenship
  // file's pool without changing the nationality.
  //
  // A template that fixes the race keeps it: its people live among others.
  //
  // It is drawn before the template is applied, so the template's guild judges
  // the race this person will have.
  if (t && t["sentient"] && !t["proper_name"] && !t["unique"] && !fixed_race)
  {
    string * people;
    mixed race;

    people = (string *)handler("diplomacy", this_object())->query_people_races(origin[2]);
    cpath = origin[1];
    if (sizeof(people))
      race = people[random(sizeof(people))];
    else if (stringp(cpath) && strlen(cpath))
      race = load_object(cpath)->query_random_race();

    if (stringp(race) && strlen(race))
      npc->set_race_ob(race);
  }
  // The trade's class too: the template's guild judges race and class when it
  // takes the NPC in, so both must be set before the template is applied.
  if (job && stringp(job[VACANCY_CLASS]) && strlen(job[VACANCY_CLASS]))
    npc->set_class_ob(job[VACANCY_CLASS]);

  npc->apply_template(t, 1);

  // The trade's class, when its job declares one. Set before the level:
  // set_class_ob resets class_level to 1, so a class applied afterwards would
  // undo the level this NPC was just given.
  if (entry[CENSUS_VACANCY])
  {
    if (job && stringp(job[VACANCY_CLASS]) && strlen(job[VACANCY_CLASS]) &&
        (string)npc->query_class_ob() != job[VACANCY_CLASS])
      npc->set_class_ob(job[VACANCY_CLASS]);

    // somebody taken on for a job the game models is enrolled in it
    enrol_in_job(npc, entry[CENSUS_VACANCY]);
  }

  npc->set_level((int)this_object()->decide_level(game, source));

  // Nationality: the citizenship at the top of the area's parent chain. A place
  // with none, a road between two towns, makes nobody its subject. A type whose
  // people come from elsewhere says so in its template, see above.
  cpath = origin[0];
  if (stringp(cpath) && strlen(cpath))
    npc->set_city_ob(cpath);

  // the template draws its own race from a list: the one this person was named for
  if (fixed_race && (string)npc->query_race_ob() != fixed_race)
    npc->set_race_ob(fixed_race);

  // this individual's concrete workplace, taken from the job it holds
  if (entry[CENSUS_WORKS_AT])
    npc->set_work(entry[CENSUS_WORKS_AT]);

  // The kit is rolled once and carried for life. It is the job's where there is
  // one -- the same trade is armed differently from town to town; the job may
  // arm each of its types its own way -- and the type's for somebody who holds
  // no post. Worn and wielded when the person is placed in the world, not here.
  equipment = (mixed *)this_object()->query_kit_for(job, entry["source"], t);
  if (pointerp(equipment) && sizeof(equipment))
  {
    string * kit;
    int i;

    kit = (string *)this_object()->resolve_equipment(equipment);
    for (i = 0; i < sizeof(kit); i++)
      npc->add_clone(kit[i], 1);
  }

  ok = npc->save_npc();

  // the books keep a copy of who somebody is from the moment they exist
  update_npc_info(id, npc);

  npc->dest_me();
  return ok;
}

// Take a person onto the census, whole: the row and their npc.o. `row` carries
// what places them (the post, where they work, where they stand); everything
// individual is decided now and written to the npc.o. Nothing is loaded or
// placed: the person appears when the location they stand in loads. Returns the
// uuid, or nil if their npc.o could not be written.
string create_npc(string source, mapping row)
{
  string id, game;

  if (!source || !strlen(source))
    return nil;

  game = game_from_path((string)this_object()->query_area_path());
  id = UUID_OB->uuid();

  row = ([ ]) + (row ? row : ([ ]));
  row["source"] = BESTIARY_HANDLER->template_id(game, source);
  row["savefile"] = npc_save_dir(game, id) + NPC_SAVE_FILE;
  query_npc_census()[id] = row;

  if (!_build_npc(id))
  {
    map_delete(query_npc_census(), id);
    return nil;
  }

  this_object()->save_me();
  return id;
}

// The person behind a census row, read from their npc.o: the one in the world
// when they are there, otherwise a body that is not placed anywhere, so nothing
// is loaded to reach them. Their template's presentation -- names, aliases,
// descriptions, skills, components -- is not saved, so it is applied again on
// top. Hand an unplaced one back to unload_npc. Nil for an unknown id or a
// missing npc.o.
object load_npc(string id)
{
  mapping entry, t;
  object npc;
  int named;

  npc = find_living(id);
  if (npc)
    return npc;

  entry = query_npc_census()[id];
  if (!entry)
    return nil;

  npc = _clone_npc(id);
  if (!npc)
    return nil;

  if (!npc->restore_npc())
  {
    npc->dest_me();
    return nil;
  }

  // The census is what decides what an NPC is, so it stamps those fields on top
  // of whatever restore_object handed back: the NPC's own savefile is a record
  // of them, never the authority.
  npc->set_npc_source(entry["source"]);
  if (entry["poi"])
    npc->set_npc_poi(entry["poi"]);

  t = (mapping)this_object()->query_area_template(
        (string)npc->query_npc_game(), entry["source"]);

  // A unique person saved before uniques were named has no given name: it gets
  // one now, as a citizen born here would, and keeps it from then on. Whoever
  // already has a name, and every proper-name person, is left alone. The name
  // goes in before the template, which would otherwise take the engine name.
  named = 0;
  if (t && t["sentient"] && t["unique"] && !t["proper_name"] &&
      !stringp(npc->query_given_name()))
  {
    _name_citizen(npc, query_birth_citizenships(t),
                  _template_race(t) ? (string)npc->query_race_ob() : nil);
    named = stringp(npc->query_given_name());
  }

  npc->apply_template(t);

  // aliases are not saved either: the surname and the race it answers to, put
  // back after the template, since applying one replaces the alias list
  npc->start_family();
  npc->start_race();

  // the purse, rebuilt from the saved money_array, as a player's is
  npc->start_money();

  if (named)
  {
    npc->save_npc();
    update_npc_info(id, npc);
  }

  return npc;
}

// Save a loaded person; one that is not placed anywhere is then gone.
void unload_npc(object npc)
{
  if (!npc)
    return;

  npc->save_npc();
  if (!environment(npc))
    npc->dest_me();
}

// Give a person the kit their template (or their job, by the same rule as at
// birth) gives now. A kit is rolled once and carried for life, so a change to a
// template's equipment never reaches people already born; this replaces what
// they carry of it. Weapons, armour and shields are taken to be the old kit and
// are unequipped and destroyed; money and anything else they carry stays. A
// person in the world is dressed at once; one out of it is read from disk,
// changed, saved and let go, and is dressed when they are placed. Returns the
// paths of the new kit, or nil for somebody who cannot be loaded.
string * rekit_npc(string id)
{
  mapping entry, job, t;
  mixed * equipment;
  object npc, * carried;
  string * kit;
  int i, loaded;

  entry = query_npc_census()[id];
  if (!entry)
    return nil;

  loaded = (find_living(id) != nil);
  npc = load_npc(id);
  if (!npc)
    return nil;

  // take away the old kit, unequipping it first so nothing keeps counting it
  carried = all_inventory(npc);
  for (i = 0; i < sizeof(carried); i++)
  {
    if (!carried[i])
      continue;
    if (!carried[i]->query_weapon() && !carried[i]->query_armour() &&
        !carried[i]->query_shield())
      continue;

    if (member_array(carried[i], (object *)npc->query_held_ob()) != -1)
      npc->unhold_ob(carried[i]);
    if (member_array(carried[i], (object *)npc->query_worn_ob()) != -1)
      npc->unwear_ob(carried[i]);
    carried[i]->dest_me();
  }

  // the same choice _build_npc makes: the job's kit if there is a job
  job = entry[CENSUS_VACANCY]
          ? (mapping)this_object()->query_vacancy(entry[CENSUS_VACANCY])
          : nil;
  t = (mapping)this_object()->query_area_template(
        (string)npc->query_npc_game(), entry["source"]);
  equipment = (mixed *)this_object()->query_kit_for(job, entry["source"], t);

  kit = ({ });
  if (pointerp(equipment) && sizeof(equipment))
    kit = (string *)this_object()->resolve_equipment(equipment);

  for (i = 0; i < sizeof(kit); i++)
    npc->add_clone(kit[i], 1);

  if (loaded)
  {
    // in the world already: wear and wield it now, placement will not run again
    npc->do_equip("");
    npc->save_npc();
  }
  else
    unload_npc(npc);

  return kit;
}

/**
 * Puts a person on the routine their job and type give: the schedule component
 * seeded with their own workplace and hours, and those hours indexed so the
 * areas handler can wake them, or no routine at all when they keep none. Runs
 * when somebody is placed and again whenever their workplace or job changes. It
 * works as well on a person who is not in the world -- the component rides in
 * their npc.o and the index wakes them at their hours -- who is then not walked
 * anywhere; saving them is the caller's.
 *
 * @param npc  the person, in the world or read by load_npc
 * @param id   their census uuid
 */
void attach_schedule(object npc, string id)
{
  mapping entry, job, t, timetable;
  string work;
  object here;

  entry = query_npc_census()[id];
  if (!entry || !npc)
    return;

  job = entry[CENSUS_VACANCY]
           ? (mapping)this_object()->query_vacancy(entry[CENSUS_VACANCY])
           : nil;
  t = (mapping)this_object()->query_area_template(
                 (string)npc->query_npc_game(), entry["source"]);
  here = environment(npc);

  // A sentient NPC with a workplace keeps the hours of the job it holds: out to
  // work at one hour, home at another, keyed on the game hour. Work is the
  // individual's own (npc.o); the hours are the job's, falling back to the
  // type's for somebody who holds no post -- who has no workplace either, so a
  // type's hours may only send them home and out (see the schedule component).
  // Int-keyed here because JSON stored them as strings. Attached fresh each
  // time (so a change is picked up); home is read live. The areas handler
  // drives it hour by hour and staggers the departures.
  //
  // Naming no hours keeps none: the NPC stays where it is put. Walking somebody
  // to a house every evening is a thing about them, not a thing every person
  // does, so it is said or it does not happen.
  work = npc->query_work();
  timetable = (job && mappingp(job[VACANCY_TIMETABLE]))
                ? _int_keyed_hours(job[VACANCY_TIMETABLE])
                : ((t && mappingp(t["timetable"]))
                     ? _int_keyed_hours(t["timetable"]) : nil);

  if (t && t["sentient"] && mappingp(timetable) && map_sizeof(timetable) &&
      ((work && strlen(work)) || !_sends_to_work(timetable)))
  {
    object sched;

    npc->add_component("schedule",
                       ([ "work": work, "timetable": timetable ]));

    // record its scheduled hours in the census index so the areas handler can
    // wake and dispatch it at those hours even while it is unloaded
    sched = npc->query_component_by_type("schedule");
    if (sched)
      this_object()->index_schedule_hours(id, sched->query_active_hours());

    // A trip is never saved, so somebody who was walking when this location
    // last unloaded is standing halfway with no route left. The timetable only
    // speaks at the hours it names, so without this it would wait there until
    // the next one; ask where this hour puts it and let it walk the rest.
    // Deferred: the walk loads its destination, which places more people who
    // walk on, so each resumed trip runs in an execution of its own.
    if (here)
      call_out("resume_placed_npc", 0, npc);
  }
  else
  {
    // Somebody whose type used to name hours and no longer does: the component
    // rode in on its npc.o and would keep walking them about on its own.
    npc->remove_component("schedule");
    this_object()->index_schedule_hours(id, ({ }));

    // A post holder with no hours belongs at the post: one loaded elsewhere
    // (an errand cut short by an unload) walks back to it, as it walks
    // anywhere else. Deferred for the same reason as a resumed trip.
    if (here && work && strlen(work) &&
        work != (string)here->query_file_name())
      call_out("return_placed_npc", 0, npc);
  }
}

// Put a census person into `loc`, the location the census says they are in:
// read them from disk, dress them, move them in and set them going. Nobody is
// placed twice, and a stale position (the census no longer puts them here) is
// ignored. Nothing is saved: the npc.o was just read and is saved again when the
// location unloads, and the area is saved once by whoever places the whole
// location. Returns the person, or nil.
object place_npc(string id, object loc)
{
  object npc;
  mapping entry;

  entry = query_npc_census()[id];
  if (!entry || !loc || entry[CENSUS_LOCATION] != loc->query_file_name())
    return nil;
  if (find_living(id))
    return nil;

  npc = load_npc(id);
  if (!npc)
    return nil;

  // the area placing somebody is the one that rosters them
  npc->set_npc_area_path((string)this_object()->query_area_path());

  // the inventory came back with the npc.o; wear and wield it
  npc->init_equip();

  npc->move(loc);

  // now that it is somewhere, its components can take up whatever needs the
  // world to see them -- a guard registering on the exit it watches
  npc->components_placed();

  // the hours of its job, or of its type
  attach_schedule(npc, id);

  // Refresh what the books remember about this person. The npc.o is the
  // authority on who somebody is; these are a copy the census keeps so a
  // report can name and rank everybody, including those nobody has loaded.
  // A level that changed in play does not leave a stale number behind.
  update_npc_info(id, npc, 1);

  return npc;
}

/**
 * Sets a person placed by place_npc back on their routine for the hour now.
 * Runs from a call_out, outside the location load that placed them.
 *
 * @param npc the person placed
 */
void resume_placed_npc(object npc)
{
  if (!npc || !environment(npc))
    return;

  npc->resume_schedule((int)this_object()->query_game_hour());
}

/**
 * Walks a post holder with no hours, placed by place_npc away from the post,
 * back to it. Runs from a call_out, outside the location load that placed
 * them.
 *
 * @param npc the person placed
 */
void return_placed_npc(object npc)
{
  string work;

  if (!npc || !environment(npc) || npc->travelling())
    return;

  work = npc->query_work();
  if (work && strlen(work) &&
      (string)environment(npc)->query_file_name() != work)
    npc->travel_to(work);
}

// Called when a location loads (prewarm / movement): bring back exactly the
// NPCs the census says are here -- the ones that were in the location when it
// last unloaded -- and its monsters. No new NPCs are created here. Idempotent
// (anybody already in the world, here or elsewhere, is left alone).
void populate_location(object loc)
{
  string file;
  string * ids, * fids;
  mapping foreign, placers;
  object * areas;
  int i;

  if (!loc)
    return;

  file = loc->query_file_name();
  if (!file || !strlen(file))
    return;

  // Parked until we decide how a settlement repopulates. This took somebody on
  // for every job held here that nobody holds, every time the place loaded,
  // which is a hiring policy nobody chose. The machinery stays -- see
  // staff_vacancies in vacancies.c -- but nothing hires behind our back.
  //
  // this_object()->staff_vacancies_at(file);

  // every area that placed somebody here is saved once at the end, not once
  // per person
  placers = ([ ]);

  // the census position is where somebody was when their location last
  // unloaded, and they may have walked on since: place_npc skips anybody
  // already in the world
  ids = query_census_uuids_at(file);
  for (i = 0; i < sizeof(ids); i++)
    if (place_npc(ids[i], loc))
      placers[this_object()] = 1;

  // the anonymous half of the population: cloned fresh from this location's
  // bucket, with no state carried over from the last time it was loaded
  this_object()->restore_location_monsters(loc, file);

  // Roamers rostered in another area but resting here: the areas handler indexes
  // them by location, so each is placed by its own roster area (which owns its
  // census and template). The handler index is only a hint: place_npc checks
  // the census still puts them here.
  foreign = AREA_HANDLER->foreign_positions_at(file);
  fids = map_indices(foreign);
  for (i = 0; i < sizeof(fids); i++)
  {
    object rarea;
    rarea = (foreign[fids[i]] == (string)this_object()->query_area_path())
              ? this_object() : AREA_HANDLER->query_area(foreign[fids[i]]);
    if (rarea && rarea->place_npc(fids[i], loc))
      placers[rarea] = 1;
  }

  areas = map_indices(placers);
  for (i = 0; i < sizeof(areas); i++)
    areas[i]->mark_dirty();
}

// Update this area's census position for one of its roamers to `file`. Called by
// the foreign area whose location the roamer walked into, when that location
// unloads, so the roster keeps an accurate position for scheduling and reload.
void set_census_location(string uuid, string file)
{
  if (uuid && query_npc_census()[uuid] && query_npc_census()[uuid][CENSUS_LOCATION] != file)
  {
    query_npc_census()[uuid][CENSUS_LOCATION] = file;
    this_object()->mark_dirty();
  }
}

// Everything of `source` the area holds, both halves of the population: the
// named NPCs in the census and the anonymous monsters counted in the buckets.
// This is the number the population sweep measures against that source's cap.
int query_total_live_count(string source)
{
  return query_npc_live_count(source) + (int)this_object()->query_monster_live_count(source);
}

// Called from a location's dest_me before its contents are torn down: persist
// each of our NPCs so its state survives the unload. The census entry stays,
// so populate_location brings the NPC back on the next load.
void drain_location(object loc)
{
  object * inv;
  int i, changed;
  string file;

  if (!loc)
    return;

  file = loc->query_file_name();
  inv = all_inventory(loc);
  for (i = 0; i < sizeof(inv); i++)
  {
    string uuid, roster;

    if (!inv[i] || !inv[i]->query_persisted())
      continue;

    uuid = inv[i]->query_uuid();
    roster = inv[i]->query_npc_area_path();

    if (roster == (string)this_object()->query_area_path())
    {
      // one of our own: record where it actually is now (where it walked to on
      // its schedule) so it comes back here rather than at its census spot, and
      // drop any stale foreign-index entry -- it is home, in its roster area
      if (uuid && query_npc_census()[uuid] && query_npc_census()[uuid][CENSUS_LOCATION] != file)
      {
        query_npc_census()[uuid][CENSUS_LOCATION] = file;
        changed = 1;
      }
      if (uuid)
        AREA_HANDLER->set_foreign_position(uuid, roster, nil);
    }
    else if (roster && strlen(roster))
    {
      // a roamer rostered elsewhere, resting in our area: tell its roster area
      // where it is (for scheduling / reload) and index it here so this location
      // rematerializes it on load
      object rarea;
      rarea = AREA_HANDLER->query_area(roster);
      if (rarea)
        rarea->set_census_location(uuid, file);
      AREA_HANDLER->set_foreign_position(uuid, roster, file);
    }

    inv[i]->save_npc();
  }

  if (changed)
    this_object()->mark_dirty();
}

// Drop one row from the census and persist. A seam for the pieces that own
// something hanging off a census entry (a POI vacancy) and need
// to retire the individual filling it without going through a death.
void drop_census_entry(string uuid)
{
  if (uuid && query_npc_census()[uuid])
  {
    map_delete(query_npc_census(), uuid);
    this_object()->index_schedule_hours(uuid, ({ }));
    this_object()->save_me();
  }
}

/**
 * Takes a person out of the world for good without a death: the live body
 * goes, the census row goes and so does their save folder. For a piece that
 * retires whoever fills something it owns (a closed job).
 */
void retire_npc(string uuid)
{
  object npc;

  if (!uuid)
    return;

  npc = find_living(uuid);
  if (npc)
    npc->dest_me();

  drop_census_entry(uuid);

  // after the body has gone, so nothing writes the npc.o back
  AREA_HANDLER->delete_npc_saves(
    game_from_path((string)this_object()->query_area_path()), uuid);
}

/**
 * Retires one person of the census as if they had never been there: the live
 * body goes, the census row, the seat of their job, their house and their
 * place in the family record go (the family is told as for a death), and so
 * does their save folder.
 *
 * @param uuid  census id of the person
 * @return      1 if they were retired, 0 if the census does not hold them
 */
int retire_person(string uuid)
{
  object npc, owner;

  // the books are the community's
  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->retire_person(uuid);

  if (!uuid || !query_npc_census()[uuid])
    return 0;

  npc = find_living(uuid);
  if (npc)
    npc->dest_me();

  this_object()->npc_died(uuid);

  // after the body has gone, so nothing writes the npc.o back
  AREA_HANDLER->delete_npc_saves(
    game_from_path((string)this_object()->query_area_path()), uuid);
  return 1;
}

// Called by a persisted NPC (via monster::do_death) when it dies: drop its
// census slot so the population frees up and a replacement may spawn later.
// The savefile itself is removed by the NPC's own delete_npc_save().
//
// If the dead NPC filled a vacancy, free the slot and schedule a delayed
// respawn at its POI.
void npc_died(string uuid)
{
  mapping entry;

  entry = query_npc_census()[uuid];

  if (entry)
  {
    map_delete(query_npc_census(), uuid);
    this_object()->save_me();
  }

  // and out of the hourly index, or the round would keep waking the dead
  this_object()->index_schedule_hours(uuid, ({ }));

  // a job's house goes with the post: whoever lived there with them leaves and
  // is housed again
  this_object()->release_job_house(uuid);

  // off the books of its house; a bed freed for whoever comes next
  this_object()->set_house_of(uuid, nil);

  // and tell its house. The savefile goes with the death, so the family record
  // is the only thing that will still be able to name this person afterwards:
  // it moves them into its history, widows whoever they were married to, and if
  // they were the last one left the house dies out and frees its property.
  handler("families", this_object())->record_death(FAMILY_NPC + uuid,
    (string)((object)this_object()->query_root_area())->query_area_path());

  // drop any cross-area position index for it, so a dead roamer is never
  // rematerialized when the foreign location it last rested in reloads
  AREA_HANDLER->set_foreign_position(uuid, nil, nil);

  // Parked with the other half of this, in populate_location: a fixed post
  // used to be taken up again VACANCY_RESPAWN_DELAY after its holder fell. How
  // a settlement replaces its dead is a decision we have not made, so the post
  // simply stands empty until something asks for it to be staffed.
  //
  // if (entry && entry[CENSUS_VACANCY])
  // {
  //   mapping job;
  //
  //   job = (mapping)this_object()->query_vacancy(entry[CENSUS_VACANCY]);
  //   if (job && job[VACANCY_FIXED])
  //     call_out("staff_vacancies_at", VACANCY_RESPAWN_DELAY,
  //              job[VACANCY_WORKS_AT]);
  // }

}



// --- Calling people -----------------------------------------------------------

// location file -> ({ x, y, z }) of it, or ({ }) when it has none; a
// location's coordinates do not change, so loading one to read them happens
// once per file
static mapping coordinates_cache;

/**
 * The coordinates of a place, from the place itself when it is loaded, or
 * from its file (loading it once and remembering them).
 *
 * @param loc the location, if it is loaded
 * @param file its file
 * @return ({ x, y, z }), or ({ }) when it has none
 */
private int * place_coordinates(object loc, string file)
{
  mixed coords;

  if (!coordinates_cache)
    coordinates_cache = ([ ]);
  if (!undefinedp(coordinates_cache[file]))
    return coordinates_cache[file];

  if (!loc)
    loc = load_object(LOCATION_HANDLER)->load_location(file);
  coords = loc ? loc->query_coordinates() : nil;
  coordinates_cache[file] = (pointerp(coords) && sizeof(coords) == 3) ? coords
                                                                     : ({ });
  return coordinates_cache[file];
}

// The fewest steps between two coordinates (as the pathfinding handler
// counts them), or a large number when either has none.
private int coord_distance(int * a, int * b)
{
  int dx, dy, dz;

  if (sizeof(a) != 3 || sizeof(b) != 3)
    return 1000000;

  dx = a[0] - b[0]; if (dx < 0) dx = -dx;
  dy = a[1] - b[1]; if (dy < 0) dy = -dy;
  dz = a[2] - b[2]; if (dz < 0) dz = -dz;

  return (dx > dy ? dx : dy) + dz;
}

/**
 * Whether a loaded person of the census can be sent somewhere: alive, standing
 * somewhere, not fighting and not already on an errand (a responder or an
 * escort).
 */
int is_free_npc(object npc)
{
  return npc && !npc->query_dead() && environment(npc) &&
         !sizeof(npc->query_attacker_list()) &&
         !npc->has_component("responder") && !npc->has_component("escort");
}

/**
 * Whether a person of the census is posted on a door: the guard component of
 * their template names a direction, or their work is a town entrance with a
 * guard direction. Whoever holds an exit is never sent away from it.
 *
 * @param uuid a person of this area's census
 */
int is_posted_on_door(string uuid)
{
  mapping row, t, job, poi;
  mixed attrs;
  object area;
  string works_at;

  row = query_npc_census()[uuid];
  if (!row)
    return 0;

  t = (mapping)this_object()->query_area_template(
        game_from_path((string)this_object()->query_area_path()), row["source"]);
  attrs = (t && mappingp(t["components"])) ? t["components"]["guard"] : nil;
  if (!mappingp(attrs))
    return 0;

  if (stringp(attrs["direction"]) && strlen(attrs["direction"]))
    return 1;

  works_at = row[CENSUS_WORKS_AT];
  if ((!stringp(works_at) || !strlen(works_at)) && row[CENSUS_VACANCY])
  {
    job = (mapping)this_object()->query_vacancy(row[CENSUS_VACANCY]);
    works_at = job ? job[VACANCY_WORKS_AT] : nil;
  }
  if (!stringp(works_at) || !strlen(works_at))
    return 0;

  area = (object)load_object(LOCATION_HANDLER)->
           query_area_from_location_file_name(works_at);
  poi = area ? (mapping)area->query_poi(works_at) : nil;

  return poi && poi[POI_FIELD_KIND] == POI_KIND_TOWN_ENTRANCE &&
         stringp(poi[POI_FIELD_GUARD_DIR]) && strlen(poi[POI_FIELD_GUARD_DIR]);
}

/**
 * The people of the census made from any of `sources`.
 *
 * @param sources template ids
 * @return their uuids
 */
string * query_census_uuids_of(string * sources)
{
  mapping rows;
  string * uuids, * out;
  int i;

  rows = query_npc_census();
  uuids = map_indices(rows);
  out = ({ });
  for (i = 0; i < sizeof(uuids); i++)
    if (member_array(rows[uuids[i]]["source"], sources) != -1)
      out += ({ uuids[i] });

  return out;
}

/**
 * Picks, among the people of the census named by `uuids`, at most `wanted`
 * free ones (is_free_npc) not posted on a door (is_posted_on_door), the
 * nearest to `place` first by coordinates,
 * loaded or not: somebody standing in an unloaded location is brought into
 * the world by loading it. Nobody is moved: what to do with them is the
 * caller's.
 *
 * @param place where they are wanted
 * @param uuids the candidates, people of this area's census
 * @param wanted how many at most
 * @param max_distance when positive, only those closer than this: the larger
 *        of the differences in x and y, plus the difference in z, between
 *        their coordinates and the place's
 * @return the people chosen, nearest first
 */
object * pick_nearest_npcs(object place, string * uuids, int wanted,
                           varargs int max_distance)
{
  mapping rows;
  string * candidates;
  object * chosen;
  object npc;
  string file;
  int * here, * there, * dist;
  int i, best;

  rows = query_npc_census();
  here = place_coordinates(place, (string)place->query_file_name());
  candidates = ({ });
  dist = ({ });

  // every candidate, loaded or not, measured from where it is
  for (i = 0; i < sizeof(uuids); i++)
  {
    if (!rows[uuids[i]] || is_posted_on_door(uuids[i]))
      continue;

    npc = find_living(uuids[i]);
    if (npc && !is_free_npc(npc))
      continue;

    file = npc && environment(npc) ? (string)environment(npc)->query_file_name()
                                   : rows[uuids[i]][CENSUS_LOCATION];
    if (!stringp(file) || !strlen(file))
      continue;

    there = place_coordinates(npc ? environment(npc) : nil, file);
    if (max_distance > 0 && coord_distance(here, there) >= max_distance)
      continue;

    candidates += ({ uuids[i] });
    dist += ({ coord_distance(here, there) });
  }

  // the nearest first; somebody out of the world is brought in by loading
  // their location
  chosen = ({ });
  while (sizeof(chosen) < wanted)
  {
    best = -1;
    for (i = 0; i < sizeof(candidates); i++)
      if (dist[i] >= 0 && (best < 0 || dist[i] < dist[best]))
        best = i;

    if (best < 0)
      break;
    dist[best] = -1;

    npc = find_living(candidates[best]);
    if (!npc)
    {
      file = rows[candidates[best]][CENSUS_LOCATION];
      load_object(LOCATION_HANDLER)->load_location(file);
      npc = find_living(candidates[best]);
    }

    if (is_free_npc(npc))
      chosen += ({ npc });
  }

  return chosen;
}
