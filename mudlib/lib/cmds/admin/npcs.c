#include <mud/cmd.h>
#include <areas/area.h>
#include <areas/vacancy.h>
#include <living/persisted.h>
#include <basic/gender.h>

inherit CMD_BASE;

// The languages a template is written in. A .json cannot be preprocessed, so
// each one exists once per language and the mud reads the sibling matching the
// language it was compiled in -- a missing sibling is a type that stops
// existing the day the mud is booted in the other one.
#define TEMPLATE_LANGS ({ "es", "en" })

// How many people `npcs populate` creates in one step, as the sweep does.
#define POPULATE_BATCH 10

private object area_of(object me);
private int do_orphans(object area, object me, string * args);
private int do_resident(object area, object me, string * args);
private int do_limit(object area, object me, string * args);
private int do_retire(object area, object me, string * args);
private string kind_of(object area, string source);
private string name_of(object area, mapping row);
private string columns(string * * rows);
private string hours_of(object area, mapping e);
private string books_of(object area);
private string seen_from(object area);

void setup()
{
  set_aliases(({ "npcs" }));
  set_usage("npcs [ list [type] | roster | live | populate | rekit [type] |\n" +
            "            orphans [apply] | verify [apply] | retemplate [apply] |\n" +
            "            template check [type] | rehouse <uuid> |\n" +
            "            resident <source> [off] | limit <source> <n|none> |\n" +
            "            retire <name|uuid> ]");
  set_help(
    "Report on the people of the area you are standing in.\n" +
    "\n" +
    "  npcs                 what the area holds, in one screen\n" +
    "  npcs list [type]     everybody in its census, or one kind of them\n" +
    "  npcs retemplate      repair template ids saved under the old rule\n" +
    "  npcs roster          the types it spawns statistically, and their caps\n" +
    "  npcs live            only the people materialized right now\n" +
    "  npcs populate        top the area up to its caps now, without waiting\n" +
    "                       for the sweep, and bring the new arrivals into the\n" +
    "                       locations already loaded\n" +
    "  npcs rekit [type]    give the people of the census (or of one type) the\n" +
    "                       weapons and armour their template, or their job,\n" +
    "                       gives now; the old ones are taken away. Anonymous\n" +
    "                       monsters need none: they take the template on every\n" +
    "                       load\n" +
    "  npcs orphans [apply] people the area no longer accounts for\n" +
    "  npcs verify [apply]  audit the game's NPC savefiles against the census\n" +
    "  npcs rehouse <uuid>  take somebody out of their house, to be housed\n" +
    "                       again by 'houses assign' (or when their area leaves\n" +
    "                       its parent, on their side)\n" +
    "  npcs template check [type]\n" +
    "                       read the templates this area spawns from and say\n" +
    "                       what is wrong with them: fields and paths, no race\n" +
    "                       or class, a guild that would refuse its people and\n" +
    "                       spells they could not use\n" +
    "  npcs resident <source> [off]\n" +
    "                       flag a roster type as a resident one, so that\n" +
    "                       'houses assign' gives its people a house; 'off'\n" +
    "                       takes the flag away. The source is the id shown\n" +
    "                       by 'npcs roster'\n" +
    "  npcs limit <source> <n|none>\n" +
    "                       field at most <n> of that type at once, however\n" +
    "                       many rooms clone it: the rooms become the spots it\n" +
    "                       may be put in. 'none' lifts the limit\n" +
    "  npcs retire <name|uuid>\n" +
    "                       take one person out of the world for good: the\n" +
    "                       body, the census row, their job's seat, their\n" +
    "                       house, their place in the family record and their\n" +
    "                       save folder. A name shared by several lists them\n" +
    "                       and retires nobody\n" +
    "\n" +
    "The census is the area's record of its individuals: each has a uuid and " +
    "a savefile, and only exists in the world while its location is loaded. " +
    "A listing therefore reads the name and level of anybody not materialized " +
    "off their savefile, so it can name them all.\n" +
    "\n" +
    "In a listing, 'location' is where the person is according to the books, " +
    "which for somebody out of the world is where they were when it last " +
    "unloaded; 'works at' is where their job is done, and the two differ for " +
    "anyone at home or on their way there. 'loaded' says whether they exist " +
    "in the world right now.\n" +
    "\n" +
    "'orphans' finds the other direction: somebody on the books that nothing " +
    "asks for any more -- holding no job, and of a type the roster no longer " +
    "counts. Promoting a type to a vacancy leaves exactly this behind, since " +
    "the roster stops counting it while the people it already made stay. " +
    "'apply' takes them off the books; run 'verify apply' afterwards to " +
    "delete the savefiles they leave behind.\n" +
    "\n" +
    "'verify' is the one that spans the whole game rather than one area: it " +
    "reports savefile folders with no census entry -- orphans left when an " +
    "entry was dropped without the person dying -- and 'apply' deletes them.");
}

// The area of the location the player is standing in, or nil.
private object area_of(object me)
{
  object env;

  env = environment(me);
  if (!env || !env->query_location())
    return nil;

  return env->query_area();
}


// The kind word a type answers to, in the form matching a gender id. What
// somebody is called when they were never given a name of their own.
private string kind_of(object area, string source)
{
  mapping template;
  mixed name;

  if (!source || !strlen(source))
    return "";

  template = BESTIARY_HANDLER->query_template(
               game_from_path((string)area->query_area_path()), source);
  if (!template)
    return "";

  name = template["name"];
  // a bimodal type stores its names per gender, keyed by the driver's id; with
  // nobody in the world to ask, the masculine form stands for the type
  if (mappingp(name))
    name = name["" + GENDER_MALE];

  return stringp(name) ? name : "";
}

// What a census row is called, as the listings show it: its own name, or the
// name of its type for a person never given one (a named template's person).
private string name_of(object area, mapping row)
{
  return row["name"] ? row["name"] : kind_of(area, row["source"]);
}

// The hours a day moves somebody, in order: "6/20" for out at six and back at
// eight. The job's timetable where they hold one that names hours, the type's
// otherwise, as when they are placed in the world; empty for anyone the day
// does not move.
private string hours_of(object area, mapping e)
{
  mapping template, timetable, job;
  string out;
  mixed entry;
  int * hours;
  int h, leaves;

  job = e[CENSUS_VACANCY] ? (mapping)area->query_vacancy(e[CENSUS_VACANCY])
                          : nil;
  if (job && mappingp(job[VACANCY_TIMETABLE]))
    timetable = job[VACANCY_TIMETABLE];
  else
  {
    if (!e["source"] || !strlen(e["source"]))
      return "";

    template = BESTIARY_HANDLER->query_template(
                 game_from_path((string)area->query_area_path()), e["source"]);
    if (!template || !mappingp(template["timetable"]))
      return "";

    timetable = template["timetable"];
  }
  hours = ({ });
  leaves = -1;

  // walk the clock rather than the mapping: its keys come out in no order, and
  // JSON left them as strings on some types and ints on others
  for (h = 0; h < 24; h++)
  {
    entry = undefinedp(timetable[h]) ? timetable["" + h] : timetable[h];
    if (undefinedp(entry))
      continue;

    if (leaves < 0 && mappingp(entry) && entry["goto"] == "work")
      leaves = sizeof(hours);

    hours += ({ h });
  }

  // read the day from the hour they leave for work, so a night watch shows the
  // 18 it goes out at before the 8 it comes back at instead of clock order
  if (leaves > 0)
    hours = hours[leaves ..] + hours[.. leaves - 1];

  out = "";
  for (h = 0; h < sizeof(hours); h++)
    out += (h ? "/" : "") + hours[h];

  return out;
}

// Lay rows out in columns, the first row being the header: every column is as
// wide as its widest cell, and a rule under the header marks where the data
// starts.
// Whose books a report is reading: the census, roster, jobs and houses belong
// to the community, so a sub-area is showing its community's list, not its own.
private string books_of(object area)
{
  object owner;

  owner = (object)area->query_root_area();
  return "'" + (string)((owner ? owner : area)->query_area_name()) + "'";
}

// Where they are being read from, when that is not where they are kept. Goes at
// the end of a header, so a filter still reads next to what it filtered.
private string seen_from(object area)
{
  object owner;

  owner = (object)area->query_root_area();
  if (!owner || owner == area)
    return "";

  return ", seen from '" + area->query_area_name() + "'";
}

private string columns(string * * rows)
{
  string out;
  int * width;
  int i, j, k;

  if (!sizeof(rows))
    return "";

  width = allocate_int(sizeof(rows[0]));
  for (i = 0; i < sizeof(rows); i++)
    for (j = 0; j < sizeof(rows[i]); j++)
    {
      int l;
      l = strlen(rows[i][j], TRUE);
      if (l > width[j])
        width[j] = l;
    }

  out = "";
  for (i = 0; i < sizeof(rows); i++)
  {
    out += " ";
    for (j = 0; j < sizeof(rows[i]); j++)
      out += sprintf(" %-*s", width[j], rows[i][j]);
    out += "\n";

    if (i == 0)
    {
      out += " ";
      for (j = 0; j < sizeof(rows[i]); j++)
      {
        out += " ";
        for (k = 0; k < width[j]; k++)
          out += "-";
      }
      out += "\n";
    }
  }

  return out;
}

// ===== npcs: what the area holds =====
private int do_summary(object area, object me)
{
  mapping census;
  mapping * jobs;
  object parent;
  string * ids;
  string out;
  int * band;
  int i, live, held;

  census = (mapping)area->query_npc_census();
  ids = map_indices(census);
  jobs = (mapping *)area->query_vacancies();
  band = (int *)area->query_area_stats();

  for (i = 0; i < sizeof(ids); i++)
  {
    if (census[ids[i]][CENSUS_VACANCY])
      held++;
  }
  live = sizeof((object *)area->query_live_npcs());

  out = "Area '" + area->query_area_name() + "'\n";

  parent = (object)area->query_parent_area();
  if (parent)
    out += "  part of      " + parent->query_area_name() + "\n";

  out += "  citizenship  " + (string)area->query_citizenship_description() + "\n" +
         "  level band   " + area->query_area_level() + " +/- " +
         area->query_area_spread() +
         ((int)area->query_own_area_level() ? "" : " (inherited)") + "\n" +
         "  stat band    " +
         (band[0] ? band[0] + "-" + band[1] : "(the type's own)") + "\n" +
         "\n" +
         "  census       " + sizeof(ids) + " individual(s): " + held +
         " holding a job, " + (sizeof(ids) - held) + " unattached\n" +
         "  vacancies    " + sizeof(jobs) + " job(s) offered " +
         "('vacancies' reports them)\n" +
         "  live         " + live + " materialized right now\n";

  write(out);
  return 1;
}

// ===== npcs roster =====
private int do_roster(object area, object me)
{
  mapping caps;
  string * sources;
  string out;
  int i, width;

  caps = (mapping)area->query_npc_caps();
  sources = map_indices(caps);
  if (!sizeof(sources))
  {
    write("No types are spawned by " + books_of(area) + ", of its " +
          "own.\n");
    return 1;
  }

  // as wide as the longest id: the id is what 'npcs resident' takes
  width = 0;
  for (i = 0; i < sizeof(sources); i++)
    if (strlen(sources[i]) > width)
      width = strlen(sources[i]);

  out = "Types spawned by " + books_of(area) + ", and their caps" +
        seen_from(area) + ":\n";
  for (i = 0; i < sizeof(sources); i++)
    out += sprintf("  %-*s live %-3s cap %-3s%s%s\n",
                   width, sources[i],
                   "" + (int)area->query_total_live_count(sources[i]),
                   "" + caps[sources[i]]["max"],
                   caps[sources[i]]["resident"] ? " resident" : "",
                   caps[sources[i]]["limit"] ? " limited" : "");

  write(out);
  return 1;
}

// ===== npcs live =====
private int do_live(object area, object me)
{
  object * live;
  string * * rows;
  int i;

  live = (object *)area->query_live_npcs();
  if (!sizeof(live))
  {
    write("Nobody of '" + area->query_area_name() + "' is loaded.\n");
    return 1;
  }

  rows = ({ ({ "name", "level", "race", "here", "works at", "home" }) });
  for (i = 0; i < sizeof(live); i++)
  {
    mixed race, work, home;

    // no (string) casts: that is a conversion kfun, and an NPC with no home
    // hands back nil
    race = live[i]->query_race_name();
    work = live[i]->query_work();
    home = live[i]->query_home();

    rows += ({ ({
      (string)live[i]->query_cap_name(),
      "" + (int)live[i]->query_level(),
      stringp(race) ? race : "-",
      environment(live[i])
        ? get_path_file_name(environment(live[i])->query_file_name()) : "-",
      (stringp(work) && strlen(work)) ? get_path_file_name(work) : "-",
      (stringp(home) && strlen(home)) ? get_path_file_name(home) : "-"
    }) });
  }

  write("People of '" + area->query_area_name() +
        "' in the world now:\n" + columns(rows));
  return 1;
}

// ===== npcs list =====
private int do_list(object area, object me, string want)
{
  mapping census;
  string * ids;
  string * * rows;
  int i, shown;

  census = (mapping)area->query_npc_census();
  ids = map_indices(census);
  if (!sizeof(ids))
  {
    write("Nobody is on the books of " + books_of(area) + seen_from(area) +
          ".\n");
    return 1;
  }

  rows = ({ ({ "name", "level", "type", "job", "day", "works at", "location",
               "house", "loaded" }) });

  for (i = 0; i < sizeof(ids); i++)
  {
    mapping e, job;
    object npc;
    mixed home, given;
    string name, level, kind, day;

    e = census[ids[i]];
    kind = e["source"] ? get_path_file_name(e["source"]) : "-";

    // a listing can be asked for one kind of person only
    if (strlen(want) && kind != want)
      continue;

    day = hours_of(area, e);

    npc = find_living(ids[i]);
    name = "";
    level = "";
    home = nil;

    if (npc)
    {
      // the proper name, not query_cap_name: that one deliberately answers
      // with the kind word ("Granjero") so room lists never read like players.
      // No (string) cast -- somebody never given a name hands back nil, and
      // the cast is a conversion kfun that errors on it.
      given = npc->query_given_name();
      name = (stringp(given) && strlen(given))
               ? given : (string)npc->query_cap_name();
      level = "" + (int)npc->query_level();
      home = npc->query_home();
    }
    else
    {
      // out of the world there is nobody to ask, so the books answer: the
      // census keeps a copy of who somebody is, refreshed every time they
      // appear. It has nothing for one who has never been in the world yet.
      name = e["name"] ? e["name"] : kind_of(area, e["source"]);
      level = e["level"] ? "" + e["level"] : "";
    }

    // where they live is not on the books and does not need to be: the houses
    // list their residents, and that is the area's own record
    home = area->query_house_of(ids[i]);
    if ((!stringp(home) || !strlen(home)) && e[CENSUS_VACANCY])
    {
      // a job with a house of its own houses whoever holds it
      job = (mapping)area->query_vacancy(e[CENSUS_VACANCY]);
      if (job)
        home = job[VACANCY_HOME];
    }

    shown++;
    rows += ({ ({
      strlen(name) ? capitalize(name) : "?",
      strlen(level) ? level : "?",
      kind,
      e["guard"] ? "guard"
                 : (e[CENSUS_VACANCY] ? e[CENSUS_VACANCY] : "-"),
      strlen(day) ? day : "-",
      e[CENSUS_WORKS_AT] ? get_path_file_name(e[CENSUS_WORKS_AT]) : "-",
      e[CENSUS_LOCATION] ? get_path_file_name(e[CENSUS_LOCATION]) : "-",
      (stringp(home) && strlen(home)) ? get_path_file_name(home) : "-",
      npc ? "yes" : "no"
    }) });
  }

  if (strlen(want) && !shown)
  {
    write("Nobody of " + books_of(area) + " is a " + want +
          seen_from(area) + ".\n");
    return 1;
  }

  write("People of " + books_of(area) +
        (strlen(want) ? " of kind '" + want + "'" : "") +
        " (" + shown + ")" + seen_from(area) + ":\n" + columns(rows));
  return 1;
}

// ===== npcs orphans =====
// Somebody the area no longer accounts for: holding no job, and of a type its
// roster no longer counts. Declaring a vacancy for a type is what usually makes
// them -- the roster drops the type, and the people it had already scattered
// stay on the books with nothing to belong to.
private int do_orphans(object area, object me, string * args)
{
  mapping census, caps;
  string * ids;
  string * * rows;
  int i, apply, taken;

  apply = (sizeof(args) > 1 && args[1] == "apply");

  census = (mapping)area->query_npc_census();
  caps = (mapping)area->query_npc_caps();
  ids = map_indices(census);

  rows = ({ ({ "name", "type", "location", "house" }) });

  for (i = 0; i < sizeof(ids); i++)
  {
    mapping e;
    object npc;
    mixed home;
    string kind, name;

    e = census[ids[i]];

    // holding a post is reason enough to be here, guards included
    if (e[CENSUS_VACANCY] || e["guard"])
      continue;
    // and so is being one the roster still counts
    if (e["source"] && caps[e["source"]])
      continue;

    kind = e["source"] ? get_path_file_name(e["source"]) : "-";
    npc = find_living(ids[i]);
    name = e["name"] ? e["name"] : kind_of(area, e["source"]);
    home = area->query_house_of(ids[i]);

    rows += ({ ({
      strlen(name) ? capitalize(name) : "?",
      kind,
      e[CENSUS_LOCATION] ? get_path_file_name(e[CENSUS_LOCATION]) : "-",
      (stringp(home) && strlen(home)) ? get_path_file_name(home) : "-"
    }) });
    taken++;

    if (apply)
    {
      // out of the world first, so nothing is left standing in a location
      // pointing at a row that no longer exists
      if (npc)
        npc->dest_me();
      area->set_house_of(ids[i], nil);
      area->drop_census_entry(ids[i]);
    }
  }

  if (!taken)
  {
    write("Everybody on the books of " + books_of(area) +
          " is accounted for" + seen_from(area) + ".\n");
    return 1;
  }

  write((apply ? "Taken off the books of " : "Unaccounted for in ") +
        books_of(area) + " (" + taken + ")" + seen_from(area) + ":\n" +
        columns(rows) +
        (apply
          ? "\nTheir savefiles are still there; 'npcs verify apply' removes them.\n"
          : "\n'npcs orphans apply' takes them off the books.\n"));
  return 1;
}

// ===== npcs template check =====
// Every field a template may carry. A misspelled key is ignored in silence when
// the NPC is built, so listing the ones that mean something is the only way to
// catch it.
private string * known_template_fields()
{
  return ({ "gender", "genders", "name", "short", "long", "main_plural",
            "aliases", "plurals", "align", "ext_align", "wimpy", "aggressive",
            "chat", "a_chat", "move_zones", "move_after", "sentient",
            "level", "level_area_modifier", "stat_modifiers", "stats",
            "max_hp", "max_gp", "random_stats", "social_obs", "equipment",
            "money", "components", "timetable", "skills", "spells",
            "extracted_from", "citizenship", "proper_name", "unique",
            "guild_level", "job_level", "swims", "loved", "hated", "liked", "disliked", "liked_message",
            "disliked_message", "join_fight_message", "loyal_to", "join_fights", "pacifist", "guild_abilities", "resistances",
            "unarmed_style", "attack_effects", "effect_chances", "extra_attacks" });
}

// The six fields that may be written once or once per gender.
private string * gendered_template_fields()
{
  return ({ "name", "short", "long", "main_plural", "aliases", "plurals" });
}

// Does this path name an object that can be loaded? A social object is named
// by its full path, ".c" included.
private int loadable(string path)
{
  if (!stringp(path) || strlen(path) < 3 || path[strlen(path) - 2 ..] != ".c")
    return 0;
  return file_size(path) >= 0;
}

// What is wrong with one type's template, as a list of complaints. An empty
// list means it is sound as far as this can tell.
private string * template_complaints(string game, string id)
{
  string * langs, * fields, * keys, * out;
  mixed * paths;
  mapping t, social;
  mixed data;
  int i, j;

  out = ({ });
  langs = TEMPLATE_LANGS;

  for (i = 0; i < sizeof(langs); i++)
  {
    string file;

    file = "/games/" + game + "/" + id + "." + langs[i] + ".json";
    if (file_size(file) < 0)
    {
      out += ({ "no " + langs[i] + " file" });
      continue;
    }

    data = nil;
    catch(data = json_decode(read_file(file)));
    if (!mappingp(data))
      out += ({ langs[i] + " file is not readable json" });
  }

  t = BESTIARY_HANDLER->query_template(game, id);
  if (!t)
    return out;

  keys = map_indices(t);
  fields = known_template_fields();
  for (i = 0; i < sizeof(keys); i++)
    if (member_array(keys[i], fields) < 0)
      out += ({ "unknown field '" + keys[i] + "'" });

  if (undefinedp(t["gender"]) && !pointerp(t["genders"]))
    out += ({ "says neither 'gender' nor 'genders'" });

  fields = gendered_template_fields();
  for (i = 0; i < sizeof(fields); i++)
  {
    if (!mappingp(t[fields[i]]))
      continue;

    keys = map_indices(t[fields[i]]);
    for (j = 0; j < sizeof(keys); j++)
      if (!stringp(keys[j]) ||
          (keys[j] != "0" && keys[j] != "1" && keys[j] != "2"))
        out += ({ fields[i] + " is keyed by '" + keys[j] +
                  "' rather than a gender" });
  }

  // a slot holds one path, or a list of them (race, job)
  social = mappingp(t["social_obs"]) ? t["social_obs"] : ([ ]);
  keys = map_indices(social);
  for (i = 0; i < sizeof(keys); i++)
  {
    paths = pointerp(social[keys[i]]) ? social[keys[i]] : ({ social[keys[i]] });
    for (j = 0; j < sizeof(paths); j++)
      if (!stringp(paths[j]) || !loadable(paths[j]))
        out += ({ keys[i] + " '" + paths[j] + "' does not load" });
  }

  // The area says how strong its people are, so a person's template must not.
  // A creature is the other way round: it carries its own body wherever it
  // turns up, and its range is what the area defers to. One particular person
  // (proper_name or unique) is exactly as strong as their template says,
  // wherever they are.
  if (t["sentient"] && !undefinedp(t["random_stats"]))
    out += ({ "pins a stat range: the area's band owns it, " +
              "use stat_modifiers" });
  if (t["sentient"] && !undefinedp(t["level"]) &&
      !t["proper_name"] && !t["unique"])
    out += ({ "pins a level: the area's band owns it, " +
              "use level_area_modifier" });

  // Where a type's people come from, when it is not the area: only a person has
  // a citizenship, and each one named must exist in this game.
  if (!undefinedp(t["citizenship"]))
  {
    string * named;

    if (!t["sentient"])
      out += ({ "has a citizenship, but only people carry one" });

    named = pointerp(t["citizenship"]) ? t["citizenship"] :
            ({ t["citizenship"] });
    for (i = 0; i < sizeof(named); i++)
      if (!stringp(named[i]))
        out += ({ "citizenship holds something that is not a name" });
      else if (strlen(named[i]) &&
               !loadable("/games/" + game + "/obj/citizenships/" + named[i] +
                         ".c"))
        out += ({ "citizenship '" + named[i] + "' does not exist" });
  }

  return out;
}

/**
 * A body with what a guild judges when a new person of the type joins it: race,
 * class, deity, stats and real alignment, set in the order apply_template sets
 * them. It is never placed anywhere; the caller destructs it.
 *
 * @param game   the game of the template
 * @param t      the template, with the area's stat range folded in
 * @param race   the race object, nil for the default one
 * @param gender the gender id
 * @param best   1 for the highest stat rolls, 0 for the lowest
 * @return the body, nil when it could not be cloned
 */
private object join_probe(string game, mapping t, string race, int gender,
                          int best)
{
  object probe;
  mapping social;
  string * names;
  int i, low, high, value;

  probe = clone_object(GENERIC_NPC);
  if (!probe)
    return nil;

  probe->set_npc_game(game);
  probe->set_gender(gender);
  if (t["align"])
    probe->set_real_align(t["align"]);

  social = mappingp(t["social_obs"]) ? t["social_obs"] : ([ ]);
  if (race && loadable(race))
    probe->set_race_ob(race);
  if (stringp(social["class"]) && loadable(social["class"]))
    probe->set_class_ob(social["class"]);
  if (stringp(social["deity"]) && loadable(social["deity"]))
    probe->set_deity_ob(social["deity"]);

  // a roll of random(low, high) goes from low + 1 to high
  if (mappingp(t["random_stats"]) &&
      !undefinedp(t["random_stats"]["low"]) &&
      !undefinedp(t["random_stats"]["high"]))
  {
    low = t["random_stats"]["low"];
    high = t["random_stats"]["high"];
    value = (best || low == high) ? high : low + 1;

    names = ({ "str", "con", "dex", "int", "wis", "cha", "wil", "per" });
    for (i = 0; i < sizeof(names); i++)
      call_other(probe, "set_" + names[i], value);
  }

  if (mappingp(t["stats"]))
  {
    names = map_indices(t["stats"]);
    for (i = 0; i < sizeof(names); i++)
      call_other(probe, "set_" + names[i], t["stats"][names[i]]);
  }

  if (mappingp(t["stat_modifiers"]))
  {
    names = map_indices(t["stat_modifiers"]);
    for (i = 0; i < sizeof(names); i++)
    {
      if (!intp(t["stat_modifiers"][names[i]]))
        continue;

      value = (int)call_other(probe, "query_real_" + names[i]) +
              (int)t["stat_modifiers"][names[i]];
      call_other(probe, "set_" + names[i], value < 1 ? 1 : value);
    }
  }

  return probe;
}

/**
 * The races a citizen of the type may be born with in the area: the people of
 * the diplomacy node it is born among, or else its citizenship's pool.
 *
 * @param area the area that would census it
 * @param game the game of the template
 * @param t    the template
 * @return race paths, empty when nothing gives one
 */
private string * birth_races(object area, string game, mapping t)
{
  string node, path, root;
  string * people;

  node = stringp(t["citizenship"]) && strlen(t["citizenship"])
           ? t["citizenship"] : (string)area->query_naming_citizenship();
  if (!stringp(node) || !strlen(node))
    return ({ });

  people = (string *)handler("diplomacy", area)->query_people_races(node);
  if (sizeof(people))
    return people;

  // a citizenship under another one draws from the one at the top
  if (stringp(t["citizenship"]) && strlen(t["citizenship"]))
  {
    root = handler("diplomacy", area)->query_root_citizenship(node);
    path = "/games/" + game + "/obj/citizenships/" +
           (root && strlen(root) ? root : node) + ".c";
  }
  else
    path = (string)area->query_naming_citizenship_path();
  if (!stringp(path) || !strlen(path) || !loadable(path))
    return ({ });

  return (string *)load_object(path)->query_races();
}

/**
 * Why a guild would turn a new person of the type away, one complaint for each
 * race and gender the template may give it.
 *
 * @param area  the area that would census it
 * @param game  the game of the template
 * @param t     the template, with the area's stat range folded in
 * @param guild the guild object
 * @param admitted set to 1 in its first element when some variant gets in
 */
private string * guild_complaints(object area, string game, mapping t,
                                  object guild, int * admitted)
{
  string * out;
  mixed * races, * genders;
  mapping social;
  int i, j, best, citizen;

  out = ({ });
  social = mappingp(t["social_obs"]) ? t["social_obs"] : ([ ]);
  races = pointerp(social["race"]) ? social["race"] : ({ social["race"] });
  races -= ({ nil });

  citizen = t["sentient"] && !t["proper_name"] && !t["unique"];

  // a citizen with no race of its own is born with one of its people's
  if (!sizeof(races) && citizen)
    races = birth_races(area, game, t);
  if (!sizeof(races))
    races = ({ nil });

  if (t["gender"])
    genders = ({ t["gender"] });
  else if (pointerp(t["genders"]) && sizeof(t["genders"]))
    genders = t["genders"];
  else
    genders = ({ GENDER_MALE, GENDER_FEMALE });

  for (i = 0; i < sizeof(races); i++)
    for (j = 0; j < sizeof(genders); j++)
    {
      // the best rolls first: a refusal then is certain
      for (best = 1; best >= 0; best--)
      {
        object probe;
        mixed reason;
        string err, variant;

        probe = join_probe(game, t, races[i], genders[j], best);
        if (!probe)
          break;

        reason = nil;
        err = catch(reason = guild->query_join_refusal(probe));
        probe->dest_me();

        variant = (races[i] ? get_path_file_name(races[i]) : "no race") +
                  ", gender " + genders[j];
        if (err)
        {
          out += ({ "guild check failed (" + variant + "): " + err });
          break;
        }
        if (best && !reason)
          admitted[0] = 1;
        if (!stringp(reason))
          continue;

        out += ({ "guild '" + get_path_file_name(base_name(guild)) +
                  "' refuses it" + (best ? "" : " on low stat rolls") +
                  " (" + variant + "): " +
                  implode(explode(reason, "\n"), " ") });
        break;
      }
    }

  return out;
}

// The guild and job objects, among these, that allow an effect.
private int allowed_by_any(object * social, string key)
{
  int i;

  for (i = 0; i < sizeof(social); i++)
    if (social[i]->query_allows(key))
      return 1;

  return 0;
}

/**
 * The job objects a person of the type may belong to: those the template names
 * and those of the area's jobs drawing from it.
 */
private object * type_jobs(object area, string game, string id, mapping t)
{
  object * out;
  object job;
  mapping * jobs;
  string * paths;
  mixed named;
  int i;

  paths = ({ });
  named = mappingp(t["social_obs"]) ? t["social_obs"]["job"] : nil;
  if (stringp(named))
    paths = ({ named });
  else if (pointerp(named))
    paths = named;

  jobs = (mapping *)area->query_vacancies();
  for (i = 0; i < sizeof(jobs); i++)
    if (member_array(id, (string *)area->query_vacancy_source_list(jobs[i])) >= 0)
      paths += ({ "/games/" + game + "/obj/jobs/" + jobs[i][VACANCY_JOB] +
                  ".c" });

  out = ({ });
  for (i = 0; i < sizeof(paths); i++)
  {
    if (!stringp(paths[i]) || !loadable(paths[i]))
      continue;

    job = nil;
    catch(job = load_object(paths[i]));
    if (job)
      out += ({ job });
  }

  return out;
}

/**
 * What a person born of the type would lack: a race, a guild that admits them,
 * and the right to use each spell the template gives them.
 */
private string * body_complaints(object area, string game, string id)
{
  string * out, * names, * attacks;
  object * social;
  object guild, effect;
  mapping t, obs;
  mixed entry, path, taught;
  int * admitted;
  int i, level;

  t = (mapping)area->query_area_template(game, id);
  if (!t)
    return ({ });

  out = ({ });
  obs = mappingp(t["social_obs"]) ? t["social_obs"] : ([ ]);

  // a citizen is given a race by the citizenship, the rest keep the unknown one
  if (!obs["race"] && !(t["sentient"] && !t["proper_name"] && !t["unique"]))
    out += ({ "names no race: it spawns with the unknown one" });

  social = type_jobs(area, game, id, t);

  if (stringp(obs["guild"]) && loadable(obs["guild"]))
  {
    guild = nil;
    catch(guild = load_object(obs["guild"]));
    if (!guild)
      out += ({ "guild '" + obs["guild"] + "' does not load" });
    else
    {
      admitted = ({ 0 });
      out += guild_complaints(area, game, t, guild, admitted);
      if (admitted[0])
        social += ({ guild });
      else
        guild = nil;
    }
  }

  if (!mappingp(t["spells"]))
    return out;

  attacks = ({ });
  if (pointerp(t["attack_effects"]))
    attacks = t["attack_effects"];
  else if (mappingp(t["attack_effects"]))
    attacks = map_indices(t["attack_effects"]);

  level = undefinedp(t["guild_level"]) ? 1 : t["guild_level"];

  names = map_indices(t["spells"]);
  for (i = 0; i < sizeof(names); i++)
  {
    entry = t["spells"][names[i]];
    path = mappingp(entry) ? entry["path"] : entry;

    effect = nil;
    if (stringp(path) && loadable(path))
      catch(effect = load_object(path));
    if (!effect)
    {
      out += ({ "spell '" + names[i] + "' does not load" });
      continue;
    }

    if (effect->is_common_effect() || member_array(path, attacks) >= 0)
      continue;

    if (!allowed_by_any(social, (string)effect->query_effect_key()))
    {
      out += ({ "spell '" + names[i] + "' cannot be used: not common, not " +
                "an attack effect, not allowed by its guild or jobs" });
      continue;
    }

    // usable all the same, but above what the guild would have taught it
    if (guild)
    {
      taught = guild->query_guild_spells()[path];
      if (intp(taught) && taught > level)
        out += ({ "spell '" + names[i] + "' is taught at guild level " +
                  taught + ", the template's is " + level });
    }
  }

  return out;
}

// Every type this area is meant to be able to spawn: what it counts, what its
// jobs draw from, and what its people were made from.
private string * area_types(object area)
{
  mapping census;
  string * out, * ids;
  int i;

  out = map_indices((mapping)area->query_npc_caps()) +
        map_indices((mapping)area->query_vacancy_sources());

  census = (mapping)area->query_npc_census();
  ids = map_indices(census);
  for (i = 0; i < sizeof(ids); i++)
    if (census[ids[i]]["source"])
      out += ({ census[ids[i]]["source"] });

  return unique_array(out);
}

// Read every template the area depends on and say what is wrong with each.
// A template is authored by hand and read only when somebody spawns, so a
// mistake in one is silent until a type quietly stops appearing.
private int do_template_check(object area, object me, string * args)
{
  string game, * types, * bad, * staffed;
  int i, sound;

  game = game_from_path((string)area->query_area_path());
  types = sizeof(args) > 2 ? ({ (string)area->query_template_from_source(args[2]) })
                           : area_types(area);

  if (!sizeof(types))
  {
    write("This area spawns nothing.\n");
    return 1;
  }

  types = sort_array(types);
  staffed = map_indices((mapping)area->query_vacancy_sources());

  for (i = 0; i < sizeof(types); i++)
  {
    bad = template_complaints(game, types[i]);
    bad += body_complaints(area, game, types[i]);

    // A job draws people from a type, so that type has to be one: a template
    // the sweep would treat as fauna cannot staff a settlement. A job's own kit
    // and hours win over the template's, which then nobody reads.
    if (member_array(types[i], staffed) >= 0)
    {
      mapping t;
      mapping * jobs;
      int j, kit_ignored, hours_ignored;

      t = BESTIARY_HANDLER->query_template(game, types[i]);
      if (t && !t["sentient"])
        bad += ({ "a job draws from it, but it is not sentient" });

      jobs = (mapping *)area->query_vacancies();
      for (j = 0; j < sizeof(jobs); j++)
      {
        if (member_array(types[i],
              (string *)area->query_vacancy_source_list(jobs[j])) < 0)
          continue;
        if (pointerp(jobs[j][VACANCY_EQUIPMENT]) ||
            (mappingp(jobs[j][VACANCY_KITS]) &&
             pointerp(jobs[j][VACANCY_KITS][types[i]])))
          kit_ignored = 1;
        if (mappingp(jobs[j][VACANCY_TIMETABLE]))
          hours_ignored = 1;
      }

      if (t && !undefinedp(t["equipment"]) && kit_ignored)
        bad += ({ "names equipment, but the job it staffs gives its own" });
      if (t && !undefinedp(t["timetable"]) && hours_ignored)
        bad += ({ "names a timetable, but the job it staffs keeps its own" });
    }

    if (!sizeof(bad))
    {
      sound++;
      continue;
    }
    write(types[i] + "\n   " + implode(bad, "\n   ") + "\n");
  }

  write("" + sound + " of " + sizeof(types) + " sound.\n");
  return 1;
}

// ===== npcs verify =====
// ===== npcs retemplate =====
// A one-off repair for worlds saved while a template id was written without the
// source's own directory. Reports what it would change; `apply` writes it.
private int do_retemplate(object area, object me, string * args)
{
  int apply, fixed;

  apply = (sizeof(args) > 1 && args[1] == "apply");
  fixed = (int)area->repair_template_ids(apply);

  if (!fixed)
  {
    write("Every stored template id already names a template.\n");
    return 1;
  }

  write("" + fixed + " stored template id(s) name no template" +
        (apply ? " -- repaired." : "; run 'npcs retemplate apply' to fix.") +
        "\n");
  return 1;
}

/**
 * One step of `npcs populate`, run from a call_out: first the books are filled
 * a batch at a time, then the loaded locations are populated one per step, so
 * no single execution has to create and place everybody at once.
 *
 * @param area     the area being topped up
 * @param me       who asked, told the result at the end
 * @param assigned how many have been assigned so far
 * @param filling  whether the books may still be missing people
 * @param next     the index of the next loaded location to populate
 */
void continue_populate(object area, object me, int assigned,
                       int filling, int next)
{
  object * locs;
  int n;

  if (!area || !me)
    return;

  if (filling)
  {
    n = (int)handler("population", me)->populate_area(area, POPULATE_BATCH);
    if (n > 0)
      assigned += n;
    call_out("continue_populate", 0, area, me, assigned,
             n == POPULATE_BATCH, 0);
    return;
  }

  locs = (object *)area->query_loaded_locations();
  if (next < sizeof(locs))
  {
    if (locs[next])
      area->populate_location(locs[next]);
    call_out("continue_populate", 0, area, me, assigned, 0, next + 1);
    return;
  }

  tell_object(me, "" + assigned + " NPC(s) assigned; " + sizeof(locs) +
              " loaded location(s) populated.\n");
}

// Top the area under our feet up to its caps now instead of waiting for the
// sweep to come round to it. The sweep only fills the books, and a location
// brings its people in when it loads, so the ones already loaded are populated
// here as well. The work runs in steps (continue_populate): placing everybody
// in every loaded location in one execution runs out of ticks.
private int do_populate(object area, object me)
{
  int assigned;

  assigned = (int)handler("population", me)->populate_area(area,
                                                            POPULATE_BATCH);
  if (assigned < 0)
  {
    write("This area has no caps to fill.\n");
    return 1;
  }

  write("Populating; you will be told when it is done.\n");
  call_out("continue_populate", 0, area, me, assigned,
           assigned == POPULATE_BATCH, 0);
  return 1;
}

// Re-roll the kit of everybody on the books, or of one type. The work is the
// area's; this only walks the census and reports.
private int do_rekit(object area, object me, string want)
{
  mapping census, e;
  string * ids, * kit, * shorts;
  string kind, name;
  int i, j, done;

  census = (mapping)area->query_npc_census();
  ids = map_indices(census);

  for (i = 0; i < sizeof(ids); i++)
  {
    e = census[ids[i]];
    kind = e["source"] ? get_path_file_name(e["source"]) : "-";
    if (strlen(want) && kind != want)
      continue;

    kit = (string *)area->rekit_npc(ids[i]);
    name = e["name"] ? e["name"] : kind_of(area, e["source"]);
    if (!kit)
    {
      write(name + " (" + kind + "): could not be loaded, left as is.\n");
      continue;
    }

    shorts = allocate(sizeof(kit));
    for (j = 0; j < sizeof(kit); j++)
      shorts[j] = get_path_file_name(kit[j]);

    done++;
    write(name + " (" + kind + "): " +
          (sizeof(kit) ? implode(shorts, ", ") : "nothing") + "\n");
  }

  write("" + done + " person(s) re-kitted" +
        (strlen(want) ? " of type '" + want + "'" : "") + ".\n");
  return 1;
}

private int do_verify(object me, string * args)
{
  object env;
  string game;
  int apply;

  apply = (sizeof(args) > 1 && args[1] == "apply");

  env = environment(me);
  if (!env || !env->query_file_name())
  {
    notify_fail("Stand in a game location to pick the game to verify.\n");
    return 0;
  }
  game = game_from_path(env->query_file_name());
  if (!game)
  {
    notify_fail("Cannot tell which game you are in.\n");
    return 0;
  }

  // Runs in the background (it may span thousands of areas / folders); the
  // summary is sent when it finishes.
  load_object(AREA_HANDLER)->verify_npc_saves(game, apply, me);
  write("Verifying NPC saves for '" + game + "'" +
        (apply ? " (deleting orphans)" : "") +
        " in the background; the summary will follow.\n");

  return 1;
}

// ===== npcs rehouse =====

/**
 * Takes somebody of the census out of their house. The housing pass gives them
 * one again -- an admin's 'houses assign', or the one run on each side when an
 * area leaves its parent -- which is how a person whose job and house would
 * end up in two communities is settled.
 */
private int do_rehouse(object area, object me, string uuid)
{
  mapping row;
  string house;

  row = area->query_npc_census()[uuid];
  if (!row)
  {
    notify_fail("Nobody with the uuid '" + uuid + "' is in this area's " +
                "census.\n");
    return 0;
  }

  house = area->query_house_of(uuid);
  if (!house || !strlen(house))
  {
    notify_fail((row["name"] ? capitalize(row["name"]) : uuid) +
                " has no house.\n");
    return 0;
  }

  area->set_house_of(uuid, nil);
  // the last one out takes the family with them: an empty house is free again
  if (!sizeof(area->query_house_residents(house)))
    area->set_house_owner(house, nil);
  area->log_event((row["name"] ? capitalize(row["name"]) : uuid) +
                  " leaves " + house + ", to be housed again.");
  tell_object(me, (row["name"] ? capitalize(row["name"]) : uuid) +
              " no longer lives in " + house + ".\n");
  return 1;
}

// ===== npcs resident <source> [off] =====
// The design-time switch for who gets a house: only the sources flagged here
// are housed by 'houses assign'.
private int do_resident(object area, object me, string * args)
{
  string source;
  int flag;

  if (sizeof(args) < 2 || sizeof(args) > 3 ||
      (sizeof(args) == 3 && args[2] != "off" && args[2] != "no" &&
       args[2] != "0"))
  {
    notify_fail("Usage: npcs resident <source> [off]\n");
    return 0;
  }

  source = args[1];
  flag = (sizeof(args) < 3);
  if (!area->set_npc_resident(source, flag))
  {
    notify_fail("No intended NPC source '" + source + "' in this area.\n");
    return 0;
  }

  write("Source '" + source + "' is " +
        (flag ? "now a resident source; 'houses assign' will house it."
              : "no longer a resident source.") + "\n");
  return 1;
}

// ===== npcs limit <source> <n|none> =====
// Fewer people than spots: the rooms that clone a type say where it may
// appear, the limit how many of it are alive at once.
private int do_limit(object area, object me, string * args)
{
  string source;
  int limit;

  if (sizeof(args) != 3 ||
      (args[2] != "none" && (sscanf(args[2], "%d", limit) != 1 || limit < 1)))
  {
    notify_fail("Usage: npcs limit <source> <n|none>\n");
    return 0;
  }

  source = args[1];
  if (args[2] == "none")
    limit = 0;
  if (!area->set_npc_limit(source, limit))
  {
    notify_fail("No intended NPC source '" + source + "' in this area.\n");
    return 0;
  }

  write("Source '" + source + "' " +
        (limit ? "is limited to " + limit + " at once."
               : "has no limit any more: its cap is the rooms' sum.") + "\n");
  return 1;
}

// ===== npcs retire <name|uuid> =====
private int do_retire(object area, object me, string * args)
{
  mapping census, row;
  string * ids, * matches;
  string out, name;
  int i;

  if (sizeof(args) != 2)
  {
    notify_fail("Usage: npcs retire <name|uuid>\n");
    return 0;
  }

  // a uuid names one person; a given name may name several
  census = (mapping)area->query_npc_census();
  if (census[args[1]])
    matches = ({ args[1] });
  else
  {
    matches = ({ });
    ids = map_indices(census);
    for (i = 0; i < sizeof(ids); i++)
      if (lower_case(name_of(area, census[ids[i]])) == lower_case(args[1]))
        matches += ({ ids[i] });
    matches = sort_array(matches);
  }

  if (!sizeof(matches))
  {
    notify_fail("Nobody called '" + args[1] + "' is in the census of " +
                books_of(area) + ".\n");
    return 0;
  }

  if (sizeof(matches) > 1)
  {
    out = "More than one person is called '" + args[1] + "'; retire one " +
          "by uuid:\n";
    for (i = 0; i < sizeof(matches); i++)
    {
      row = census[matches[i]];
      out += "  " + matches[i] + "  " +
             (row["source"] ? get_path_file_name(row["source"]) : "-") +
             ", job " + (row[CENSUS_VACANCY] ? row[CENSUS_VACANCY] : "-") +
             "\n";
    }
    notify_fail(out);
    return 0;
  }

  row = census[matches[0]];
  name = strlen(name_of(area, row)) ? capitalize(name_of(area, row)) : "?";
  if (!area->retire_person(matches[0]))
  {
    notify_fail("Could not retire " + name + ".\n");
    return 0;
  }

  write("Retired " + name + " (" + matches[0] + ") from " + books_of(area) +
        ".\n");
  return 1;
}

static int cmd(string str, object me, string verb)
{
  string * args;
  object area;

  args = (str && strlen(str)) ? explode(str, " ") - ({ "" }) : ({ });

  // the game-wide audit is the one report that does not need an area
  if (sizeof(args) && args[0] == "verify")
  {
    if (sizeof(args) > 1 && (sizeof(args) > 2 || args[1] != "apply"))
    {
      notify_fail("'npcs verify' takes 'apply' or nothing.\n");
      return 0;
    }
    return do_verify(me, args);
  }

  area = area_of(me);
  if (!area)
  {
    notify_fail("Stand in a location (not a plain room) to report on its " +
                "people.\n");
    return 0;
  }

  if (!sizeof(args))
    return do_summary(area, me);
  if (args[0] == "list")
    return do_list(area, me,
                   sizeof(args) > 1 ? args[1] : "");
  if (args[0] == "rekit")
    return do_rekit(area, me, sizeof(args) > 1 ? args[1] : "");
  if (args[0] == "resident")
    return do_resident(area, me, args);
  if (args[0] == "limit")
    return do_limit(area, me, args);
  if (args[0] == "retire")
    return do_retire(area, me, args);
  if (args[0] == "rehouse")
  {
    if (sizeof(args) != 2)
    {
      notify_fail("'npcs rehouse' takes the uuid of somebody in the census.\n");
      return 0;
    }
    return do_rehouse(area, me, args[1]);
  }

  // every report is about the area under our feet, so none of them takes one
  // as an argument; a stray word means the caller expected otherwise and
  // deserves to be told rather than shown a report of somewhere else
  if ((args[0] == "roster" || args[0] == "live" || args[0] == "populate") &&
      sizeof(args) > 1)
  {
    notify_fail("'npcs " + args[0] + "' reports on the area you are standing " +
                "in and takes no argument.\n");
    return 0;
  }

  // the three that act take 'apply' and nothing else
  if ((args[0] == "orphans" || args[0] == "retemplate") &&
      sizeof(args) > 1 && (sizeof(args) > 2 || args[1] != "apply"))
  {
    notify_fail("'npcs " + args[0] + "' takes 'apply' or nothing.\n");
    return 0;
  }

  if (args[0] == "roster")
    return do_roster(area, me);
  if (args[0] == "live")
    return do_live(area, me);
  if (args[0] == "populate")
    return do_populate(area, me);
  if (args[0] == "orphans")
    return do_orphans(area, me, args);
  if (args[0] == "retemplate")
    return do_retemplate(area, me, args);
  if (args[0] == "template" && sizeof(args) > 1 && args[1] == "check")
    return do_template_check(area, me, args);

  notify_fail("Usage: npcs [ list [type] | roster | live | populate | " +
              "rekit [type] | " +
              "template check [type] | orphans [apply] | verify [apply] | " +
              "retemplate [apply] | rehouse <uuid> | resident <source> [off] |\n" +
              "retire <name|uuid> |\n" +
              "limit <source> <n|none> ]\n");
  return 0;
}
