// The vacancies of a settlement: the jobs it offers and expects somebody to
// hold.
//
// One record for every kind of post there is. The barman's place behind his
// bar, the four farmers its fields need, the guard at the gate: they differed
// as three separate systems only in who declared them and where the holder
// stands, never in what they are. A vacancy says what the job is, how many hold
// it and where; it says nothing about who does it.
//
// Who holds a seat is read from the census, which is the only record of a
// person. A vacancy therefore cannot go stale: kill the holder and the seat is
// open again by arithmetic, with nothing to clear.
//
// A seat emptied by death is not refilled by itself. The person is gone and the
// seat stays open until the settlement is staffed again (staff_vacancies), which
// takes somebody new on for every open seat at once. A seat can also be given to
// somebody the census already holds (seat_npc).

#include <room/location.h>
#include <areas/area.h>
#include <areas/poi.h>
#include <areas/vacancy.h>
#include <basic/gender.h>
#include <namegen.h>

// Every job this place offers, one record each. See <areas/vacancy.h> for the
// shape.
mapping * vacancies;

private string assign_npc_to_vacancy(mapping vacancy, string where);
string * query_vacancy_holders(mapping vacancy);

void create()
{
  vacancies = ({ });
}

// The vacancies this area works from -- its community's, when it delegates. A
// job belongs to the people who hold it, not to the field they hold it in.
mapping * query_vacancies()
{
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (mapping *)owner->query_vacancies();

  return vacancies ? vacancies : ({ });
}

// The job by that name, or nil. A name is a job's identity, so a settlement
// offers one of each, and it is named after the type it is filled from. Two
// pubs are one barman job with two seats and two spots, not two jobs.
mapping query_vacancy(string job)
{
  mapping * all;
  int i;

  all = query_vacancies();
  for (i = 0; i < sizeof(all); i++)
    if (all[i][VACANCY_JOB] == job)
      return all[i];

  return nil;
}

// The vacancies held at one location.
mapping * query_vacancies_at(string at)
{
  mapping * all, * out;
  int i;

  all = query_vacancies();
  out = ({ });
  for (i = 0; i < sizeof(all); i++)
    if (all[i][VACANCY_WORKS_AT] == at)
      out += ({ all[i] });

  return out;
}

// Every type one job draws from, its main one first.
string * query_vacancy_source_list(mapping vacancy)
{
  string * out;
  int i;

  out = ({ });
  if (pointerp(vacancy[VACANCY_SOURCES]))
    for (i = 0; i < sizeof(vacancy[VACANCY_SOURCES]); i++)
      out += ({ vacancy[VACANCY_SOURCES][i][0] });
  else if (stringp(vacancy[VACANCY_SOURCE]) && strlen(vacancy[VACANCY_SOURCE]))
    out = ({ vacancy[VACANCY_SOURCE] });

  return out;
}

// The type a new holder of the job is drawn from: its one type, or one of its
// several rolled by weight.
private string _draw_vacancy_source(mapping vacancy)
{
  mixed * sources;
  int i, total, roll;

  sources = vacancy[VACANCY_SOURCES];
  if (!pointerp(sources) || !sizeof(sources))
    return vacancy[VACANCY_SOURCE];

  total = 0;
  for (i = 0; i < sizeof(sources); i++)
    total += sources[i][1];
  if (total <= 0)
    return sources[0][0];

  roll = random(total);
  for (i = 0; i < sizeof(sources); i++)
  {
    roll -= sources[i][1];
    if (roll < 0)
      return sources[i][0];
  }

  return sources[0][0];
}

// Every type the settlement staffs. The population sweep scatters fauna, never
// people who hold a job, so these sources are not its business.
mapping query_vacancy_sources()
{
  mapping * all;
  mapping out;
  int i;

  all = query_vacancies();
  out = ([ ]);
  for (i = 0; i < sizeof(all); i++)
  {
    string * ids;
    int j;

    ids = query_vacancy_source_list(all[i]);
    for (j = 0; j < sizeof(ids); j++)
      out[ids[j]] = 1;
  }

  return out;
}

// Open a job here, or restate one that is already open. `at` is where it is
// held, `source` the type its holders are drawn from -- a blueprint path the
// first time, snapshotted into a template and kept by template id afterwards.
// Restating a job keeps everything the builder is not saying again.
void open_vacancy(string job, int count, string at, string source,
                  varargs mapping extra)
{
  mapping vacancy, previous;
  object owner;
  string game;
  int i;

  if (!job || !strlen(job) || count < 0 || !at || !strlen(at))
    return;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
  {
    owner->open_vacancy(job, count, at, source, extra);
    return;
  }

  // Somebody who holds a job is a person, never a head of statistical fauna,
  // but that is a fact about the type and the type is authored: the template
  // says `sentient` or the job draws from the wrong kind. Nothing writes it
  // here -- templates are read-only -- so the mistake is reported instead, by
  // `vacancies add` and by `npcs template check`.
  if (source && strlen(source))
    source = (string)this_object()->query_template_from_source(source);

  previous = query_vacancy(job);

  // carry every part the builder is not restating -- its places, its kit, its
  // hours, its class, its house -- so changing how many seats a job has does not
  // undo the rest of it
  vacancy = previous ? ([ ]) + previous : ([ ]);
  vacancy[VACANCY_JOB] = job;
  vacancy[VACANCY_COUNT] = count;
  vacancy[VACANCY_WORKS_AT] = at;
  vacancy[VACANCY_SOURCE] = source;
  // a job restated with one type draws from that one alone
  map_delete(vacancy, VACANCY_SOURCES);

  if (mappingp(extra))
  {
    string * keys;
    keys = map_indices(extra);
    for (i = 0; i < sizeof(keys); i++)
      vacancy[keys[i]] = extra[keys[i]];
  }

  // several types are kept by template id too, and the first is the main one
  if (pointerp(vacancy[VACANCY_SOURCES]))
  {
    mixed * sources;

    sources = ({ });
    for (i = 0; i < sizeof(vacancy[VACANCY_SOURCES]); i++)
      sources += ({ ({
        (string)this_object()->query_template_from_source(
          vacancy[VACANCY_SOURCES][i][0]),
        vacancy[VACANCY_SOURCES][i][1] }) });
    if (sizeof(sources))
    {
      vacancy[VACANCY_SOURCES] = sources;
      vacancy[VACANCY_SOURCE] = sources[0][0];
    }
    else
      map_delete(vacancy, VACANCY_SOURCES);
  }

  if (previous)
    vacancies -= ({ previous });

  vacancies += ({ vacancy });

  this_object()->rebuild_npc_caps();
  this_object()->save_me();
}

/**
 * Gives the job `job` the name `name`, and its holders with it. A name is the
 * job's identity, so two jobs never share one: this is how a clash between two
 * communities about to join is settled.
 *
 * @return  0 if `job` is not open or `name` is taken
 */
int rename_vacancy(string job, string name)
{
  mapping vacancy, census;
  string * ids;
  object owner;
  int i;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->rename_vacancy(job, name);

  vacancy = query_vacancy(job);
  if (!vacancy || !name || !strlen(name) || query_vacancy(name))
    return 0;

  vacancy[VACANCY_JOB] = name;

  census = (mapping)this_object()->query_npc_census();
  ids = map_indices(census);
  for (i = 0; i < sizeof(ids); i++)
    if (census[ids[i]][CENSUS_VACANCY] == job)
      census[ids[i]][CENSUS_VACANCY] = name;

  this_object()->save_me();
  return 1;
}

// Close a job and let go of whoever held it: its census people are culled
// (destroying any that are live and deleting their savefiles), so closing a
// post never leaves an orphan behind.
void close_vacancy(string job)
{
  mapping vacancy;
  string * ids, * places;
  object owner;
  int i;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
  {
    owner->close_vacancy(job);
    return;
  }

  vacancy = query_vacancy(job);
  if (!vacancy)
    return;

  ids = map_indices((mapping)this_object()->query_npc_census());
  for (i = 0; i < sizeof(ids); i++)
  {
    mapping e;

    e = ((mapping)this_object()->query_npc_census())[ids[i]];
    if (e[CENSUS_VACANCY] != job)
      continue;

    // the row is gone after the retirement, so note where they may be indexed
    places = ({ e[CENSUS_LOCATION], e[CENSUS_WORKS_AT] });
    this_object()->retire_npc(ids[i]);
    this_object()->forget_schedule_hours(ids[i], places);
  }

  vacancies -= ({ vacancy });

  this_object()->rebuild_npc_caps();
  this_object()->save_me();
}

// What the job trains its holders in. A farmer is not a soldier, and the type
// they are drawn from cannot say so: one type staffs several settlements, and
// the job is what decides how a person fights. "" clears it and the holders
// fall back to whatever the type carries. Returns 0 if the job is not open.
int set_vacancy_class(string job, string path)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_class(job, path);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return 0;

  if (path && strlen(path))
    vacancy[VACANCY_CLASS] = path;
  else
    map_delete(vacancy, VACANCY_CLASS);

  this_object()->save_me();
  return 1;
}

// The kit this job hands a new holder: one list of interchangeable items per
// slot, each holder rolling one from each. It belongs to the post rather than
// to the people it draws from, so two settlements can arm the same trade
// differently. An empty spec clears it. Returns 0 if the job is not open.
int set_vacancy_equipment(string job, mixed * spec)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_equipment(job, spec);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return 0;

  if (pointerp(spec) && sizeof(spec))
    vacancy[VACANCY_EQUIPMENT] = spec;
  else
    map_delete(vacancy, VACANCY_EQUIPMENT);

  this_object()->save_me();
  return 1;
}

/**
 * Sets the kit this job hands a new holder drawn from one of its types, in
 * place of the job's own kit (`set_vacancy_equipment`). An empty spec clears it.
 *
 * @param  source  the template id of the type
 * @param  spec    one list of interchangeable items per slot
 * @return         0 if the job is not open
 */
int set_vacancy_kit(string job, string source, mixed * spec)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_kit(job, source, spec);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return 0;

  if (!mappingp(vacancy[VACANCY_KITS]))
    vacancy[VACANCY_KITS] = ([ ]);
  if (pointerp(spec) && sizeof(spec))
    vacancy[VACANCY_KITS][source] = spec;
  else
    map_delete(vacancy[VACANCY_KITS], source);
  if (!map_sizeof(vacancy[VACANCY_KITS]))
    map_delete(vacancy, VACANCY_KITS);

  this_object()->save_me();
  return 1;
}

/**
 * Returns the kit a person is given: the kit the job keeps for their type if
 * it has one, else the job's, else, for somebody with no post, the template's.
 *
 * @param  job     the vacancy record, or nil for somebody with no post
 * @param  source  the template id the person is drawn from
 * @param  t       that template
 */
mixed * query_kit_for(mapping job, string source, mapping t)
{
  if (job && mappingp(job[VACANCY_KITS]) &&
      pointerp(job[VACANCY_KITS][source]))
    return job[VACANCY_KITS][source];
  if (job && pointerp(job[VACANCY_EQUIPMENT]))
    return job[VACANCY_EQUIPMENT];
  return t ? t["equipment"] : nil;
}

// The hours this job keeps, keyed by game hour as a string. Also the post's:
// a night watch and a day watch are the same people on different shifts. An
// empty mapping clears it. Returns 0 if the job is not open.
int set_vacancy_timetable(string job, mapping hours)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_timetable(job, hours);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return 0;

  if (mappingp(hours) && map_sizeof(hours))
    vacancy[VACANCY_TIMETABLE] = hours;
  else
    map_delete(vacancy, VACANCY_TIMETABLE);

  this_object()->save_me();
  return 1;
}

/**
 * Reads the types of a job from the words a builder typed: `<source>[*<weight>]`
 * entries joined by commas, a weight of 1 for any that names none.
 *
 * @return  the ({ path, weight }) pairs, or nil when an entry has no path or a
 *          weight that is not above 0
 */
mixed * parse_vacancy_sources(string spec)
{
  string * parts;
  mixed * sources;
  int i, weight;

  parts = explode(spec, ",");
  sources = ({ });
  for (i = 0; i < sizeof(parts); i++)
  {
    string path;

    if (sscanf(parts[i], "%s*%d", path, weight) != 2)
    {
      path = parts[i];
      weight = 1;
    }
    if (!strlen(path) || weight <= 0)
      return nil;
    sources += ({ ({ path, weight }) });
  }

  return sources;
}

/**
 * Edits one hour of the timetable of `job`. `what` is a destination (`work`,
 * `home`, `out` or a location file, which keeps the lines the hour already had),
 * `clear` to drop the hour, or `leave` / `arrive` to set the line told as the
 * holder sets off or arrives (a souls template rendered against them; no
 * `message` clears it). Hour keys are strings, the way JSON leaves them and the
 * way the census reads them back.
 *
 * @return  nil when done, otherwise what went wrong
 */
string edit_vacancy_hour(string job, int hour, string what, varargs string message)
{
  mapping vacancy, hours, entry;

  vacancy = query_vacancy(job);
  if (!vacancy)
    return "No vacancy '" + job + "' in this area.\n";

  hours = mappingp(vacancy[VACANCY_TIMETABLE]) ? vacancy[VACANCY_TIMETABLE]
                                               : ([ ]);
  hours = ([ ]) + hours;

  if (what == "clear")
  {
    map_delete(hours, "" + hour);
    set_vacancy_timetable(job, hours);
    return nil;
  }

  if (what == "leave" || what == "arrive")
  {
    if (!mappingp(hours["" + hour]))
      return "Job '" + job + "' does nothing at " + hour +
             "; give the hour a destination first.\n";

    entry = ([ ]) + hours["" + hour];
    if (message && strlen(message))
      entry[what] = message;
    else
      map_delete(entry, what);
    hours["" + hour] = entry;
    set_vacancy_timetable(job, hours);
    return nil;
  }

  if (what != "work" && what != "home" && what != "out" && file_size(what) < 0)
    return "A destination is 'work', 'home', 'out' or a location file.\n";

  // a new destination keeps the lines the hour already had
  hours["" + hour] = (mappingp(hours["" + hour]) ? ([ ]) + hours["" + hour]
                                                 : ([ ])) +
                     ([ "goto": what ]);
  set_vacancy_timetable(job, hours);
  return nil;
}

// Whether the job's holders are housed among the settlement's own. A trade whose
// people live in the town like anyone else is flagged here; a post that comes
// with a house of its own uses set_vacancy_home instead. Returns 0 if the job is
// not open.
int set_vacancy_resident(string job, int flag)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_resident(job, flag);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return 0;

  if (flag)
    vacancy[VACANCY_RESIDENT] = 1;
  else
    map_delete(vacancy, VACANCY_RESIDENT);

  this_object()->save_me();
  return 1;
}

// The house that comes with the job. Its holder lives there, and so does the
// next one: the house follows the post, not the person. Returns how many
// vacancies were bound (0 if the job is not open).
int set_vacancy_home(string job, string home)
{
  mapping * all;
  object owner;
  int i, found;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->set_vacancy_home(job, home);

  all = query_vacancies();
  for (i = 0; i < sizeof(all); i++)
  {
    string * holders;
    int j;

    if (all[i][VACANCY_JOB] != job)
      continue;

    all[i][VACANCY_HOME] = home;
    found++;

    // move whoever holds it now
    holders = query_vacancy_holders(all[i]);
    for (j = 0; j < sizeof(holders); j++)
      this_object()->set_house_of(holders[j], home);
  }

  if (found)
    this_object()->save_me();

  return found;
}

/**
 * Lets the job `job` go without a house of its own. Its holders leave the one
 * it had, to be housed again like anybody else by the next housing pass, and
 * the house stops being kept unless another job still has it.
 *
 * @return  0 if the job is not open or has no house
 */
int clear_vacancy_home(string job)
{
  mapping vacancy;
  mapping * all;
  string home, * holders;
  object owner;
  int i, still;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->clear_vacancy_home(job);

  vacancy = query_vacancy(job);
  if (!vacancy || !stringp(vacancy[VACANCY_HOME]) ||
      !strlen(vacancy[VACANCY_HOME]))
    return 0;

  home = vacancy[VACANCY_HOME];
  map_delete(vacancy, VACANCY_HOME);

  holders = query_vacancy_holders(vacancy);
  for (i = 0; i < sizeof(holders); i++)
    if (this_object()->query_house_of(holders[i]) == home)
      this_object()->set_house_of(holders[i], nil);

  all = query_vacancies();
  for (i = 0; i < sizeof(all); i++)
    if (all[i][VACANCY_HOME] == home)
      still = 1;
  if (!still)
    this_object()->set_kept_house(home, 0);

  this_object()->save_me();
  return 1;
}

// ---------------------------------------------------------------------------
// Who holds what
// ---------------------------------------------------------------------------

// The census ids of everybody holding this vacancy.
string * query_vacancy_holders(mapping vacancy)
{
  mapping census;
  string * ids, * out;
  int i;

  census = (mapping)this_object()->query_npc_census();
  ids = map_indices(census);
  out = ({ });

  for (i = 0; i < sizeof(ids); i++)
    if (census[ids[i]][CENSUS_VACANCY] == vacancy[VACANCY_JOB])
      out += ({ ids[i] });

  return out;
}

// The live NPC holding a one-seat vacancy, or nil.
object query_vacancy_holder(mapping vacancy)
{
  string * ids;

  ids = query_vacancy_holders(vacancy);
  return sizeof(ids) ? find_living(ids[0]) : nil;
}

// ---------------------------------------------------------------------------
// Equipment
// ---------------------------------------------------------------------------

// Resolve a kit spec into one concrete kit. The spec is an array of slots; each
// slot is an array of interchangeable blueprints and one is picked at random (a
// fixed item is just a one-element slot). Rolled once per NPC at assignment, so
// a citizen keeps the same weapon for life instead of re-rolling on every
// materialization.
string * resolve_equipment(mixed * spec)
{
  string * kit;
  int i;

  kit = ({ });
  if (!pointerp(spec))
    return kit;

  for (i = 0; i < sizeof(spec); i++)
  {
    mixed slot;
    slot = spec[i];
    if (pointerp(slot) && sizeof(slot))
      kit += ({ slot[random(sizeof(slot))] });
    else if (stringp(slot))
      kit += ({ slot });
  }

  return kit;
}

// ---------------------------------------------------------------------------
// Filling the seats
// ---------------------------------------------------------------------------

// Where the nth holder of a job stands. A job that lists its places seats one
// holder in each, in turn; a job that lists none is worked where it was
// declared. The list is data, not a guess: see VACANCY_SPOTS.
string spot_for(mapping vacancy, int nth)
{
  mixed spots;

  spots = vacancy ? vacancy[VACANCY_SPOTS] : nil;
  if (!pointerp(spots) || !sizeof(spots))
    return vacancy ? vacancy[VACANCY_WORKS_AT] : nil;

  return spots[nth % sizeof(spots)];
}

// Add a place this job is worked, or take one off the list. Returns 1 when the
// list changed.
int add_vacancy_spot(string job, string location_file)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->add_vacancy_spot(job, location_file);

  vacancy = query_vacancy(job);
  if (!vacancy || !location_file || !strlen(location_file))
    return 0;

  if (!pointerp(vacancy[VACANCY_SPOTS]))
    vacancy[VACANCY_SPOTS] = ({ });
  if (member_array(location_file, vacancy[VACANCY_SPOTS]) != -1)
    return 0;

  vacancy[VACANCY_SPOTS] += ({ location_file });
  this_object()->save_me();
  return 1;
}

int remove_vacancy_spot(string job, string location_file)
{
  mapping vacancy;
  object owner;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->remove_vacancy_spot(job, location_file);

  vacancy = query_vacancy(job);
  if (!vacancy || !pointerp(vacancy[VACANCY_SPOTS]) ||
      member_array(location_file, vacancy[VACANCY_SPOTS]) == -1)
    return 0;

  vacancy[VACANCY_SPOTS] -= ({ location_file });
  this_object()->save_me();
  return 1;
}


// A generated given-name (lowercase) for one of this area's citizens: the name
// generator draws it from the area citizenship's name style, in the form
// matching the given gender (a GENDER_* id). It does not depend on the job.
// `cpath` names the citizenship to draw from instead, for somebody born here
// who comes from elsewhere, and `style` the wordlist its node of the diplomacy
// graph declares. Returns nil when there is no citizenship, no name style, or
// the generator has no wordlist for it -- the NPC then keeps its template's
// name.
string generate_citizen_name(int gender, varargs string cpath, string style)
{
  string word;
  object cit;

  // the people the area's node of the diplomacy graph says are born here, if
  // it says so (a village of another people inside a realm)
  if (!stringp(style))
    style = (string)handler("diplomacy", this_object())->query_people_name_style(
              (string)this_object()->query_naming_citizenship());

  // otherwise the naming style is a trait of the nationality, not of the town:
  // every settlement under the same country draws its citizens' names from one
  // pool, and an area with no citizenship of its own borrows the pool of the
  // region it sits in without taking its nationality
  if (!style || !strlen(style))
  {
    if (!stringp(cpath))
      cpath = (string)this_object()->query_naming_citizenship_path();
    if (!strlen(cpath))
      return nil;

    cit = load_object(cpath);
    if (!cit)
      return nil;

    style = cit->query_name_style();
    if (!style || !strlen(style))
      return nil;
  }

  word = (gender == GENDER_FEMALE) ? "female" : "male";
  // order 3 with a length window keeps results name-like without copying the
  // source list; see packages/namegen for the quality/size trade-off
  return NAMEGEN_OB->generate_for(style, word, 3, 4, 9);
}

// Take somebody on for a job: a new person, created whole (create_npc) by the
// area that owns the place they will stand in, since that area's level, stats
// and naming are the ones they are born with. Nothing is loaded: the person
// appears when that place loads. Returns the uuid.
private string assign_npc_to_vacancy(mapping vacancy, string where)
{
  string source, at, id;
  object owner;

  source = _draw_vacancy_source(vacancy);
  at = vacancy[VACANCY_WORKS_AT];
  if (!source || !strlen(source) || !at || !strlen(at))
    return nil;

  // where the person stands is not which post it holds: a job that lists its
  // places seats its holders across them, and every one of them still holds the
  // one post recorded at `at`
  if (!where || !strlen(where))
    where = at;

  owner = load_object(LOCATION_HANDLER)->query_area_from_location_file_name(where);
  if (!owner)
    owner = this_object();

  id = owner->create_npc(source,
                         ([ CENSUS_VACANCY:  vacancy[VACANCY_JOB],
                            CENSUS_WORKS_AT: where,
                            CENSUS_LOCATION: where ]));

  // a job that comes with a house houses whoever holds it, and unless the house
  // is communal its holder has a family of their own there, which owns nothing:
  // the house stays the job's
  if (id && vacancy[VACANCY_HOME])
  {
    this_object()->set_house_of(id, vacancy[VACANCY_HOME]);
    if (!this_object()->is_communal_house(vacancy[VACANCY_HOME]))
      this_object()->found_family_for(id);
  }

  return id;
}

// Seat the holders of a job across its places again. Staffing hands each new
// holder its own spot, but a job staffed before its list was written put
// everybody on the place it was declared at and has kept them there since. This
// walks the holders and gives each the spot the list would give it today, in the
// census row and in the person's own npc.o, which is where they walk to: a
// holder whose census row already says so but whose own work does not is
// brought into line too. Returns how many were moved; 0 for a job that is not
// open or not spread.
int reseat_vacancy(string job)
{
  mapping vacancy;
  mapping census;
  object owner;
  string * holders;
  int i, moved;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return (int)owner->reseat_vacancy(job);

  vacancy = query_vacancy(job);
  if (!vacancy || !pointerp(vacancy[VACANCY_SPOTS]) ||
      !sizeof(vacancy[VACANCY_SPOTS]))
    return 0;

  census = (mapping)this_object()->query_npc_census();
  holders = (string *)query_vacancy_holders(vacancy);

  for (i = 0; i < sizeof(holders); i++)
  {
    mapping entry;
    object npc;
    string spot;
    int loaded;

    entry = census[holders[i]];
    if (!entry)
      continue;

    spot = spot_for(vacancy, i);
    if (!spot || !strlen(spot))
      continue;

    // somebody who cannot be read keeps the place the census gave them: the
    // row and the person never disagree
    loaded = (find_living(holders[i]) != nil);
    npc = (object)this_object()->load_npc(holders[i]);
    if (!npc)
      continue;

    if (entry[CENSUS_WORKS_AT] == spot && npc->query_work() == spot)
    {
      if (!loaded)
        npc->dest_me();
      continue;
    }

    // only where the job is done changes; where the person is right now is
    // their own business, and the timetable walks them over at its hour
    entry[CENSUS_WORKS_AT] = spot;
    npc->set_work(spot);
    this_object()->attach_schedule(npc, holders[i]);
    this_object()->unload_npc(npc);
    moved++;
  }

  if (moved)
    this_object()->save_me();

  return moved;
}

// The first place of a job nobody holds yet, so a seat freed by a death is
// refilled where the gap is. A job with no list of places, or whose places are
// all held (more seats than places), falls back to the next in turn.
private string _free_spot(mapping vacancy, string * holders)
{
  mapping census;
  mixed spots;
  int i, j;

  spots = vacancy[VACANCY_SPOTS];
  if (!pointerp(spots) || !sizeof(spots))
    return spot_for(vacancy, sizeof(holders));

  census = (mapping)this_object()->query_npc_census();
  for (i = 0; i < sizeof(spots); i++)
  {
    for (j = 0; j < sizeof(holders); j++)
      if (census[holders[j]] && census[holders[j]][CENSUS_WORKS_AT] == spots[i])
        break;

    if (j == sizeof(holders))
      return spots[i];
  }

  return spot_for(vacancy, sizeof(holders));
}

/**
 * Seats a person already in the census in a job, instead of taking somebody
 * new on for it. The person stays who they are: the census row takes the job
 * and the place the job's list gives its next seat (the rule a new holder
 * follows), and their own npc.o takes the same workplace, the job's object when
 * the game models one and the job's hours, so the row and the person agree. The
 * job's class and kit are handed over as to a newly taken-on holder (the class
 * keeps the level they had, the kit replaces their weapons and armour). They
 * keep their house, family and other belongings. Somebody in
 * the world is on their new routine at once, anybody else when their place
 * loads.
 *
 * Refused, with the reason, when the job is not open or has no free seat, when
 * the person is not in this community's census, is dead, already holds a job or
 * is of a type the job does not draw from, and when the job comes with a house
 * of its own the person does not live in (the post's house would take them from
 * their household).
 *
 * @param job   the job's name
 * @param uuid  the census id of the person
 * @return      nil when seated, otherwise what went wrong
 */
string seat_npc(string job, string uuid)
{
  mapping vacancy, entry;
  object owner, npc;
  string * holders, * sources;
  string spot, home;
  int level;

  owner = (object)this_object()->query_root_area();
  if (owner != this_object())
    return owner->seat_npc(job, uuid);

  vacancy = query_vacancy(job);
  if (!vacancy)
    return "No vacancy '" + job + "' in this area.\n";

  entry = uuid ? ((mapping)this_object()->query_npc_census())[uuid] : nil;
  if (!entry)
    return "Nobody with that uuid is in the census of this community.\n";

  if (entry[CENSUS_VACANCY])
    return "That person already holds the job '" + entry[CENSUS_VACANCY] +
           "'.\n";

  npc = find_living(uuid);
  if (npc && npc->query_dead())
    return "That person is dead.\n";

  holders = query_vacancy_holders(vacancy);
  if (sizeof(holders) >= vacancy[VACANCY_COUNT])
    return "The job '" + job + "' has no free seat.\n";

  sources = query_vacancy_source_list(vacancy);
  if (member_array(entry["source"], sources) == -1)
    return "The job '" + job + "' draws from " +
           (sizeof(sources) ? implode(sources, ", ") : "no type") +
           ", not from '" + entry["source"] + "'.\n";

  home = vacancy[VACANCY_HOME];
  if (stringp(home) && strlen(home) &&
      this_object()->query_house_of(uuid) != home)
    return "The job '" + job + "' comes with a house of its own, which that " +
           "person does not live in.\n";

  spot = _free_spot(vacancy, holders);
  if (!spot || !strlen(spot))
    return "The job '" + job + "' has no place to be worked at.\n";

  // live, or read from their npc.o without placing them anywhere
  npc = (object)this_object()->load_npc(uuid);
  if (!npc)
    return "That person has no npc.o to read.\n";

  // the row first: the schedule reads the job from it
  entry[CENSUS_VACANCY] = job;
  entry[CENSUS_WORKS_AT] = spot;

  npc->set_work(spot);

  // the class the post trains, which restarts the level at 1: the person keeps
  // the level they had
  if (stringp(vacancy[VACANCY_CLASS]) && strlen(vacancy[VACANCY_CLASS]) &&
      npc->query_class_ob() != vacancy[VACANCY_CLASS])
  {
    level = (int)npc->query_level();
    npc->set_class_ob(vacancy[VACANCY_CLASS]);
    npc->set_level(level);
  }

  this_object()->enrol_in_job(npc, job);
  this_object()->attach_schedule(npc, uuid);
  this_object()->unload_npc(npc);

  // the kit the post hands its holders replaces the one their type gave them
  this_object()->rekit_npc(uuid);

  this_object()->save_me();
  return nil;
}

// Whether the place a job is held in is shut to it. The location answers
// through its components; the job itself is never touched.
private int _venue_closed(mapping vacancy)
{
  string at;
  object loc;

  at = vacancy ? vacancy[VACANCY_WORKS_AT] : nil;
  if (!at || !strlen(at))
    return 0;

  loc = load_object(LOCATION_HANDLER)->load_location(at);
  return loc ? (int)loc->query_venue_closed() : 0;
}

// Staff one job: take somebody on for every empty seat. They appear when the
// location they stand in loads. Idempotent: a full job hires nobody. Returns
// how many were taken on.
private int _staff(mapping vacancy)
{
  int have, want, i;

  if (!vacancy || _venue_closed(vacancy))
    return 0;

  want = vacancy[VACANCY_COUNT];
  have = sizeof(query_vacancy_holders(vacancy));

  // a job that lists its places hands each holder one of them, in turn
  for (i = have; i < want; i++)
    assign_npc_to_vacancy(vacancy, spot_for(vacancy, i));

  return want > have ? want - have : 0;
}

// Staff every job this settlement offers -- the whole-settlement pass, which a
// scheduled population check would call.
// Whoever is taken on is housed straight away, the resident ones at least.
void staff_vacancies()
{
  mapping * all;
  int i, hired;

  all = query_vacancies();
  for (i = 0; i < sizeof(all); i++)
    hired += _staff(all[i]);

  if (hired)
    this_object()->assign_homes();
}

// Staff only the jobs held at one location, for when the answer is wanted about
// one place rather than the whole settlement.
void staff_vacancies_at(string at)
{
  mapping * here;
  int i, hired;

  here = query_vacancies_at(at);
  for (i = 0; i < sizeof(here); i++)
    hired += _staff(here[i]);

  if (hired)
    this_object()->assign_homes();
}
