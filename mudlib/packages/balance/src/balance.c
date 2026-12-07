// balance engine: dumps the numbers that balance a game, its races, classes,
// guilds, jobs, the spells and skills that damage, heal or change something
// for a while (buffs and debuffs), the items that declare what they do and
// the npc templates that use them, evaluated by the game's own code on a test
// monster, written as CSV files under /games/<game>/docs/balance/ (one folder
// per game).
//
// Was the admin command /lib/cmds/admin/balance.c; the command is now
// /packages/balance/cmds/admin/balance.c.

#include <living/effects.h>
#include "balance.h"

// the monster that stands for a caster or a player
#define DUMMY_PATH "/lib/monster.c"
// how long a level or a power set on the test caster is held (heart_beats)
#define HOLD_TIME 1000
// spells and skills evaluated in each call_out, to stay within the ticks of
// one call
#define EVALUATED_PER_STEP 2
// what the walk over the game tree reads in each call_out: folders, lpc
// sources, npc templates (all of them, and the ones decoded)
#define DIRS_PER_STEP 20
#define SOURCES_PER_STEP 40
#define TEMPLATES_PER_STEP 100
#define DECODED_PER_STEP 10
// items evaluated in each call_out
#define ITEMS_PER_STEP 2
// a source is read in pieces of this many bytes, as a string can only hold so
// much; each piece repeats the end of the one before, so a text that falls
// across two of them is still found
#define READ_CHUNK 32768
#define READ_OVERLAP 64

private string format_decimal(float value, int scale);
private string category_text(object effect);

// the run in progress: only one at a time
private string game, out_dir;
private object admin, master, dummy;
private string * queue;
// the effects of the step in progress
private string * effect_ids;
private mapping effect_paths;
private int cursor;
private int running;
// the columns of the effects file that depend on the effects: their
// targeting data and the extra numbers some of them add; known after a first
// pass over all of them, which comes before the rows are written
private string * targeting_keys, * extra_keys;
private int scanning;
// who uses each spell or skill (keyed by the spell's path or the skill's id):
// the guilds and jobs that teach or relate it, and how many npc templates name it
private mapping teachers, npc_counts;
// the walk over the game tree: the folders still to read, and what was found
// in them (npc templates, lpc sources, and the sources that may answer the
// dump)
private string * walk_dirs, * template_files, * source_files, * item_files;
// the effect files the spells and skills tables list, and the attack effects
// of the npc templates that no table lists (id -> path)
private string * table_paths;
private mapping other_spells, other_skills;
// the columns of the items file that only some items have
private string * item_extra_keys;

// ===== csv =====

/**
 * The folder of the game being dumped.
 */
private string game_dir()
{
  return "/games/" + game + "/";
}

/**
 * One value as a CSV field: quoted when it holds a comma, a quote or a line
 * break. A float is written with one decimal.
 */
private string csv_field(mixed value)
{
  string text;

  if (value == nil)
    return "";

  if (floatp(value))
    text = format_decimal((float)value, 10);
  else
    text = "" + value;

  if (strsrch(text, ",") != -1 || strsrch(text, "\"") != -1 ||
      strsrch(text, "\n") != -1)
    text = "\"" + replace_string(text, "\"", "\"\"") + "\"";

  return text;
}

/**
 * A float with a fixed number of decimals, given as the power of ten that
 * scales it (10 for one decimal, 100 for two), rounded.
 */
private string format_decimal(float value, int scale)
{
  string frac, sign;
  int whole, parts, digits;

  // the cast of a float to an int already rounds to the nearest; a negative
  // value is written as a minus and its size, as the whole part of -0.5 has
  // no sign to carry
  sign = "";
  if (value < 0.0)
  {
    sign = "-";
    value = -value;
  }

  parts = (int)(value * (float)scale);
  whole = parts / scale;
  frac = "" + (parts % scale);
  digits = strlen("" + scale) - 1;

  while (strlen(frac) < digits)
    frac = "0" + frac;

  if (!parts)
    sign = "";

  return sign + whole + "." + frac;
}

/**
 * A row as a line of CSV, with its line break.
 */
private string csv_line(mixed * fields)
{
  string line;
  int i;

  line = "";
  for (i = 0; i < sizeof(fields); i++)
    line += (i ? "," : "") + csv_field(fields[i]);

  return line + "\n";
}

/**
 * Appends a row to a file of the output folder.
 */
private void put_row(string file, mixed * fields)
{
  write_file(out_dir + file, csv_line(fields));
}

/**
 * Starts a file again, with its header row.
 */
private void start_file(string file, string * header)
{
  remove_file(out_dir + file);
  put_row(file, header);
}

// ===== what there is =====

/**
 * Whether a text ends with another.
 */
private int has_suffix(string text, string suffix)
{
  return strlen(text) >= strlen(suffix) &&
    text[strlen(text) - strlen(suffix)..] == suffix;
}

/**
 * The files of a directory and of the directories under it (one level),
 * full paths with ".c", sorted.
 */
private string * files_under(string dir)
{
  string * names, * files, * more;
  int i, j;

  names = get_dir(dir + "*");
  files = ({ });

  if (!names)
    return files;

  for (i = 0; i < sizeof(names); i++)
  {
    if (file_size(dir + names[i]) == -2)
    {
      more = get_dir(dir + names[i] + "/*.c");
      for (j = 0; more && j < sizeof(more); j++)
        files += ({ dir + names[i] + "/" + more[j] });
    }
    else if (strlen(names[i]) > 2 && names[i][strlen(names[i]) - 2..] == ".c")
      files += ({ dir + names[i] });
  }

  return sort_array(files);
}

/**
 * Loads an object, nil when it does not compile.
 */
private object try_load(string path)
{
  object ob;

  catch(ob = load_object(path));
  return ob;
}

/**
 * A fresh test monster with every stat at BALANCE_STAT and no racial bonus.
 */
private object make_dummy()
{
  object ob;

  ob = clone_object(DUMMY_PATH);
  ob->set_str(BALANCE_STAT);
  ob->set_con(BALANCE_STAT);
  ob->set_dex(BALANCE_STAT);
  ob->set_int(BALANCE_STAT);
  ob->set_wis(BALANCE_STAT);
  ob->set_cha(BALANCE_STAT);
  ob->reset_bon_stats();
  return ob;
}

/**
 * The id of a class, race or guild file: its name without the folders and
 * the extension.
 */
private string id_of(string path)
{
  string * parts;

  parts = explode(path, "/");
  path = parts[sizeof(parts) - 1];
  return path[0..strlen(path) - 3];
}

/**
 * Whether an object is a spell or a skill (it inherits BASE_EFFECT).
 */
private int is_effect(object ob)
{
  return function_object("query_targeting_keys", ob) != nil;
}

// ===== steps =====

/**
 * The next step of the run, in a call_out of its own so no step runs out of
 * ticks.
 */
private void next_step()
{
  string step;

  if (!sizeof(queue))
  {
    running = 0;
    if (dummy)
      dummy->dest_me();
    tell_object(admin, "Balance dump of '" + game + "' done: " + out_dir + "\n");
    return;
  }

  step = queue[0];
  queue = queue[1..];
  call_out(step, 0);
}

/**
 * What a bonus of the stat gives, for the stat values 1 to 30.
 */
void step_stat_bonuses()
{
  int value;

  start_file("stat_bonuses.csv", ({ "value", "bonus" }));
  for (value = 1; value <= 30; value++)
    put_row("stat_bonuses.csv", ({ value, dummy->query_stat_bonus(value) }));

  next_step();
}

/**
 * The races of the game and what they give.
 */
void step_races()
{
  string * files;
  string rule;
  object race;
  int i;

  start_file("races.csv", ({ "race", "file", "playable", "str", "con", "dex",
    "int", "wis", "cha", "body_size", "regen_rule" }));

  files = files_under(game_dir() + "obj/races/");
  for (i = 0; i < sizeof(files); i++)
  {
    race = try_load(files[i]);
    if (!race || !race->query_is_race_ob())
      continue;

    dummy->reset_bon_stats();
    race->set_racial_bonuses(dummy);

    // a race may keep its members from regenerating where it likes
    rule = "default";
    if (function_object("query_regen_hp", race) != "/lib/race" ||
        function_object("query_regen_gp", race) != "/lib/race")
      rule = "custom";

    put_row("races.csv", ({ race->query_race_id(), files[i],
      race->query_playable() ? "yes" : "no", dummy->query_bonus_str(),
      dummy->query_bonus_con(), dummy->query_bonus_dex(),
      dummy->query_bonus_int(), dummy->query_bonus_wis(),
      dummy->query_bonus_cha(), race->query_body_size(), rule }));
  }

  dummy->reset_bon_stats();
  next_step();
}

/**
 * The classes of the game.
 */
void step_classes()
{
  string * files;
  object class_ob;
  int i;

  start_file("classes.csv", ({ "class", "file", "hit_dice", "gp_dice",
    "hp_bonus", "gp_bonus", "combat_bonus", "xp_cost", "xp_growth" }));

  files = files_under(game_dir() + "obj/classes/");
  for (i = 0; i < sizeof(files); i++)
  {
    class_ob = try_load(files[i]);
    if (!class_ob)
      continue;

    put_row("classes.csv", ({ class_ob->query_class_id(), files[i],
      class_ob->query_hit_dice(), class_ob->query_gp_dice(),
      class_ob->query_hp_bonus(), class_ob->query_gp_bonus(),
      class_ob->query_combat_bonus(), class_ob->query_level_xp_cost(),
      format_decimal(class_ob->query_level_xp_growth(), 100) }));
  }

  next_step();
}

/**
 * Notes that a guild or job teaches (or relates) a spell or skill, for the
 * taught_by column of the modifiers file.
 *
 * @param  key    the spell's path or the skill's id
 * @param  where  "<guild>:<level>", or "<guild>:related"
 */
private void add_teacher(string key, string where)
{
  if (!teachers[key])
    teachers[key] = ({ });

  teachers[key] += ({ where });
}

/**
 * Writes one row for each spell and skill that the guilds or the jobs of the
 * game teach or relate to themselves.
 * @param  csv     the file to write
 * @param  dir     where their objects are, under the game folder
 * @param  guilds  1 for the guilds, 0 for the jobs
 */
private void write_abilities(string csv, string dir, int guilds)
{
  string * files, * ids;
  mapping abilities;
  object guild, spell;
  string classes, power, categories;
  int i, j, level;

  start_file(csv, ({ guilds ? "guild" : "job", "file", "class", "ability",
    "ability_kind", "level", "power", "categories", "related" }));

  files = files_under(game_dir() + dir);
  for (i = 0; i < sizeof(files); i++)
  {
    guild = try_load(files[i]);
    if (!guild || (guilds ? !guild->query_is_guild() : !guild->query_is_job()))
      continue;

    classes = implode(guild->query_legal_classes() + ({ }), "|");

    abilities = guild->query_ability_spells();
    ids = sort_array(map_indices(abilities));
    for (j = 0; j < sizeof(ids); j++)
    {
      spell = try_load(ids[j]);
      power = "";
      categories = "";
      if (guild->query_ability_spell_power(ids[j]))
        power = ({ "", "minor", "neutral", "major" })[guild->query_ability_spell_power(ids[j])];
      if (spell)
        categories = category_text(spell);

      put_row(csv, ({ id_of(files[i]), files[i], classes,
        guild->query_spell_id(ids[j]), "spell", abilities[ids[j]], power,
        categories, 0 }));
      add_teacher(ids[j], id_of(files[i]) + ":" + abilities[ids[j]]);
    }

    // spells tied to the guild or job but not taught: no level, related = 1
    ids = sort_array(guild->query_related_ability_spells());
    for (j = 0; j < sizeof(ids); j++)
    {
      spell = try_load(ids[j]);
      put_row(csv, ({ id_of(files[i]), files[i], classes,
        guild->query_spell_id(ids[j]), "spell", "", "",
        spell ? category_text(spell) : "", 1 }));
      add_teacher(ids[j], id_of(files[i]) + ":related");
    }

    abilities = guild->query_ability_skills();
    ids = sort_array(map_indices(abilities));
    for (j = 0; j < sizeof(ids); j++)
    {
      level = abilities[ids[j]][0];
      put_row(csv, ({ id_of(files[i]), files[i], classes, ids[j],
        "skill", level, "", "", 0 }));
      add_teacher(ids[j], id_of(files[i]) + ":" + level);
    }

    // skills tied to the guild or job but not taught: no level, related = 1
    ids = sort_array(guild->query_related_ability_skills());
    for (j = 0; j < sizeof(ids); j++)
    {
      put_row(csv, ({ id_of(files[i]), files[i], classes, ids[j],
        "skill", "", "", "", 1 }));
      add_teacher(ids[j], id_of(files[i]) + ":related");
    }
  }
}

/**
 * The guilds of the game and the spells and skills they teach.
 */
void step_guilds()
{
  write_abilities("guilds.csv", "obj/guilds/", 1);
  next_step();
}

/**
 * The jobs of the game and the spells and skills they teach.
 */
void step_jobs()
{
  write_abilities("jobs.csv", "obj/jobs/", 0);
  next_step();
}

/**
 * The categories of a spell with its level in each: "combat:5|elemental:6".
 */
private string category_text(object effect)
{
  mapping levels;
  string * ids, text;
  int i;

  levels = effect->query_category_levels();
  ids = sort_array(map_indices(levels));
  text = "";

  for (i = 0; i < sizeof(ids); i++)
    text += (i ? "|" : "") + ids[i] + ":" + levels[ids[i]];

  return text;
}

/**
 * Hit points of an npc and of a player of each class, and how fast both
 * regenerate, level by level; plus what the game adds.
 */
void step_baselines()
{
  string * class_files, * extra_keys, * header;
  mapping extras;
  object npc, player, class_ob;
  mixed * row;
  int * gains;
  int level, i, start_hp;

  class_files = files_under(game_dir() + "obj/classes/");
  header = ({ "level", "stat", "npc_hp" });
  gains = ({ });

  // the hp per level of each class, from the game's own function
  player = make_dummy();
  for (i = 0; i < sizeof(class_files); i++)
  {
    class_ob = try_load(class_files[i]);
    if (!class_ob)
      continue;

    header += ({ "player_hp_" + class_ob->query_class_id() });
    player->set_class_ob(class_files[i]);
    gains += ({ player->query_level_hp_gain() });
  }
  start_hp = player->query_max_hp();
  player->dest_me();

  extra_keys = ({ });
  if (master && function_object("query_balance_baselines", master))
  {
    extras = master->query_balance_baselines(1);
    if (mappingp(extras))
      extra_keys = sort_array(map_indices(extras));
  }

  header += ({ "regen_seconds_per_hp", "regen_seconds_per_gp" }) + extra_keys;
  start_file("baselines.csv", header);

  // an npc has constitution times level hit points (lib/monster.c)
  npc = make_dummy();

  for (level = 1; level <= BALANCE_LEVELS; level++)
  {
    npc->set_level(level);
    row = ({ level, BALANCE_STAT, npc->query_max_hp() });

    // a player starts with one hit point and gets a level's gain per level
    // (the first levels are given automatically, the gain is the same)
    for (i = 0; i < sizeof(gains); i++)
      row += ({ start_hp + level * gains[i] });

    row += ({ format_decimal(dummy->query_regen_seconds(dummy->query_con()), 100),
              format_decimal(dummy->query_regen_seconds(dummy->query_gp_main_stat()), 100) });

    extras = master && sizeof(extra_keys) ?
      master->query_balance_baselines(level) : ([ ]);
    for (i = 0; i < sizeof(extra_keys); i++)
      row += ({ extras[extra_keys[i]] });

    put_row("baselines.csv", row);
  }

  npc->dest_me();
  next_step();
}

// ===== the game tree =====

/**
 * Whether the walk leaves a folder of the game tree out: the hidden ones, the
 * documents and the rooms, where no item or template lives.
 */
private int skipped_dir(string name)
{
  return !strlen(name) || name[0] == '.' || name == "docs" ||
    has_suffix(name, "rooms");
}

/**
 * Reads the next folders of the game tree: the npc templates (the json files
 * in the language of the mud, in folders named npcs) and the lpc sources are
 * noted, and the folders under them queued, so the tree is read level by
 * level, in the order of the folders. Nothing found is sorted: the lists are
 * long and the order of the walk is already a stable one.
 */
void step_walk()
{
  mixed * entries;
  string dir, name, json;
  int i, n;

  json = "." + mud_language() + ".json";

  for (n = 0; n < DIRS_PER_STEP && sizeof(walk_dirs); n++)
  {
    dir = walk_dirs[0];
    walk_dirs = walk_dirs[1..];
    entries = get_dir(dir + "*", -1);

    for (i = 0; i < sizeof(entries); i++)
    {
      name = entries[i][0];
      if (entries[i][1] == -2)
      {
        if (!skipped_dir(name))
          walk_dirs += ({ dir + name + "/" });
      }
      else if (has_suffix(name, ".c"))
        source_files += ({ dir + name });
      else if (has_suffix(name, json) && has_suffix(dir, "/npcs/"))
        template_files += ({ dir + name });
    }
  }

  if (sizeof(walk_dirs))
  {
    call_out("step_walk", 0);
    return;
  }

  next_step();
}

/**
 * Whether a file holds any of some texts. It is read in pieces (see
 * READ_CHUNK); one that cannot be read holds nothing.
 */
private int file_mentions(string file, string * texts)
{
  string chunk;
  int offset, i;

  for (offset = 0; ; offset += READ_CHUNK - READ_OVERLAP)
  {
    chunk = nil;
    catch(chunk = read_file(file, offset, READ_CHUNK));
    if (!chunk || !strlen(chunk))
      return 0;

    for (i = 0; i < sizeof(texts); i++)
      if (strsrch(chunk, texts[i]) != -1)
        return 1;

    // the last piece
    if (strlen(chunk) < READ_CHUNK)
      return 0;
  }
}

/**
 * Reads the next lpc sources the walk found and keeps the ones that may
 * answer the dump: those that define query_balance or
 * query_balance_modifiers, and the scrolls. Which of them are items is known
 * once they are loaded (see step_items).
 */
void step_sources()
{
  int n;

  for (n = 0; n < SOURCES_PER_STEP && sizeof(source_files); n++)
  {
    if (file_mentions(source_files[0], ({ "query_balance(",
          "query_balance_modifiers(", "set_scroll_spell(" })))
      item_files += ({ source_files[0] });

    source_files = source_files[1..];
  }

  if (sizeof(source_files))
  {
    call_out("step_sources", 0);
    return;
  }

  next_step();
}

// ===== npc templates =====

/**
 * The files of the effects the spells and skills tables list, with ".c".
 */
private string * listed_effect_files()
{
  mapping rows;
  string * ids, * paths;
  int i;

  paths = map_values(table("spells", master)->query_spells());

  rows = table("skills", master)->query_skills();
  ids = map_indices(rows);
  for (i = 0; i < sizeof(ids); i++)
    if (stringp(rows[ids[i]][0]))
      paths += ({ rows[ids[i]][0] + ".c" });

  return paths;
}

/**
 * The file of a skill, from the skills table, nil when it has none.
 */
private string skill_file(string id)
{
  mixed * row;

  row = table("skills", master)->query_skills()[id];
  return row && stringp(row[0]) ? row[0] + ".c" : nil;
}

/**
 * Notes an attack effect of a template that no table lists, to be evaluated
 * with the spells or with the skills.
 */
private void note_other_effect(string path)
{
  object effect;

  if (member_array(path, table_paths) != -1 || other_spells[id_of(path)] ||
      other_skills[id_of(path)])
    return;

  effect = try_load(path);
  if (!effect || !is_effect(effect))
    return;

  if (effect->query_effect_type() == EFFECT_IS_SPELL)
    other_spells[id_of(path)] = path;
  else
    other_skills[id_of(path)] = path;
}

/**
 * The rows of one template: one for each effect it names (its spells, attack
 * effects, skills and the chances of its effects) and one when it knows what
 * its guild teaches. Each effect named is counted once for the npcs column of
 * the modifiers file.
 */
private void write_template(string file, mapping data)
{
  mapping named, chances, social;
  mixed field, value;
  string * keys;
  string id, guild, key, path;
  int i;

  id = file[strlen(game_dir())..strlen(file) - strlen("." + mud_language() +
    ".json") - 1];
  social = mappingp(data["social_obs"]) ? data["social_obs"] : ([ ]);
  guild = stringp(social["guild"]) ? id_of(social["guild"]) : "";
  chances = mappingp(data["effect_chances"]) ? data["effect_chances"] : ([ ]);
  // effect key (spell path or skill id) -> ({ field, path, chance })
  named = ([ ]);

  field = data["spells"];
  if (mappingp(field))
  {
    keys = map_indices(field);
    for (i = 0; i < sizeof(keys); i++)
    {
      value = field[keys[i]];
      path = stringp(value) ? value :
        (mappingp(value) && stringp(value["path"]) ? value["path"] : nil);
      if (path)
        named[path] = ({ "spells", path,
          mappingp(value) ? value["chance"] : chances[path] });
    }
  }

  field = data["attack_effects"];
  if (mappingp(field) || arrayp(field))
  {
    keys = mappingp(field) ? map_indices(field) : field;
    for (i = 0; i < sizeof(keys); i++)
      if (stringp(keys[i]))
      {
        value = mappingp(field) ? field[keys[i]] : nil;
        named[keys[i]] = ({ "attack_effects", keys[i],
          intp(value) ? value : chances[keys[i]] });
        note_other_effect(keys[i]);
      }
  }

  field = data["skills"];
  if (mappingp(field) || arrayp(field))
  {
    keys = mappingp(field) ? map_indices(field) : field;
    for (i = 0; i < sizeof(keys); i++)
      if (stringp(keys[i]))
        named[keys[i]] = ({ "skills", skill_file(keys[i]), chances[keys[i]] });
  }

  // a chance of its own for something no other field names
  keys = map_indices(chances);
  for (i = 0; i < sizeof(keys); i++)
    if (!named[keys[i]])
      named[keys[i]] = ({ "effect_chances", has_suffix(keys[i], ".c") ?
        keys[i] : skill_file(keys[i]), chances[keys[i]] });

  // the indices of a mapping come sorted
  keys = map_indices(named);
  for (i = 0; i < sizeof(keys); i++)
  {
    key = keys[i];
    put_row("npcs.csv", ({ id, named[key][0],
      has_suffix(key, ".c") ? id_of(key) : key, named[key][2], guild,
      data["guild_level"], data["level"], named[key][1], file }));
    npc_counts[key] = (npc_counts[key] ? npc_counts[key] : 0) + 1;
  }

  if (data["guild_abilities"])
    put_row("npcs.csv", ({ id, "guild_abilities", "", nil, guild,
      data["guild_level"], data["level"], nil, file }));
}

/**
 * Reads the next npc templates the walk found, a few each time: what each one
 * names goes to npcs.csv.
 */
void step_npcs()
{
  mixed data;
  string text, file;
  int n, decoded;

  if (!table_paths)
  {
    table_paths = listed_effect_files();
    start_file("npcs.csv", ({ "template", "field", "effect", "chance",
      "guild", "guild_level", "level", "effect_file", "file" }));
  }

  decoded = 0;
  for (n = 0; n < TEMPLATES_PER_STEP && decoded < DECODED_PER_STEP &&
       sizeof(template_files); n++)
  {
    file = template_files[0];
    template_files = template_files[1..];

    // only a template that names effects is decoded; one too long to read is
    // left out
    text = nil;
    catch(text = read_file(file));
    if (!text || (strsrch(text, "\"spells\"") == -1 &&
                  strsrch(text, "\"attack_effects\"") == -1 &&
                  strsrch(text, "\"skills\"") == -1 &&
                  strsrch(text, "\"effect_chances\"") == -1 &&
                  strsrch(text, "\"guild_abilities\"") == -1))
      continue;

    decoded++;
    data = nil;
    catch(data = json_decode(text));
    if (mappingp(data))
      write_template(file, data);
  }

  if (sizeof(template_files))
  {
    call_out("step_npcs", 0);
    return;
  }

  next_step();
}

// ===== spells and skills =====

/**
 * The spells (or skills) to evaluate, id -> path. The file and its header wait
 * for the first pass (see scan_effect), which finds the columns.
 */
private void start_effects(mapping found)
{
  effect_paths = found;
  effect_ids = sort_array(map_indices(found));
  cursor = 0;
  targeting_keys = ({ });
  extra_keys = ({ });
  scanning = 1;
}

/**
 * Writes the header of the effects file once the first pass has found the
 * columns: the fixed ones, the targeting data every effect declares and the
 * extra numbers of some.
 */
private void start_effects_file(string file)
{
  start_file(file, ({ "spell", "name", "file", "base", "categories", "kind" }) +
    targeting_keys + ({ "damage_type", "level", "power", "average", "minimum",
    "maximum", "rounds", "cost" }) + extra_keys + ({ "note" }));
}

/**
 * Starts the file of the changes that last (modifiers.csv), which the spells
 * and the skills fill.
 */
private void start_modifiers_file()
{
  start_file("modifiers.csv", ({ "effect", "name", "type", "kind", "modifier",
    "what", "on", "level", "power", "average", "minimum", "maximum", "seconds",
    "cost", "target_type", "reach", "intent", "lockout_time", "taught_by",
    "npcs", "categories", "file", "note" }));
}

/**
 * What a macro of the headers of the game (or of the effects) stands for,
 * when it is a string: the path of a base such as CLERIC_SPELL.
 */
private string macro_value(string name)
{
  string * dirs, * files, * lines;
  string text, def, value;
  int i, j, k;

  dirs = ({ game_dir() + "include/", "/include/living/" });

  for (i = 0; i < sizeof(dirs); i++)
  {
    files = get_dir(dirs[i] + "*.h");
    for (j = 0; files && j < sizeof(files); j++)
    {
      text = read_file(dirs[i] + files[j]);
      if (!text || strsrch(text, "#define " + name + " ") == -1)
        continue;

      lines = explode(text, "\n");
      for (k = 0; k < sizeof(lines); k++)
        if (sscanf(lines[k], "#define %s %s", def, value) == 2 && def == name)
        {
          value = trim(value);
          if (strlen(value) > 1 && value[0] == '"')
            return value[1..strsrch(value[1..], "\"")];
          return nil;
        }
    }
  }

  return nil;
}

/**
 * The file a spell or skill inherits: the one of its first inherit
 * statement, a path or the macro that stands for one. Nil when it cannot be
 * told.
 */
private string base_of(string path)
{
  string * lines;
  string text, token;
  int i;

  text = read_file(path);
  if (!text)
    return nil;

  lines = explode(text, "\n");
  for (i = 0; i < sizeof(lines); i++)
  {
    if (sscanf(lines[i], "inherit %s;", token) != 1)
      continue;

    token = trim(token);
    if (strlen(token) > 1 && token[0] == '"')
      return token[1..strlen(token) - 2];

    return macro_value(token);
  }

  return nil;
}

/**
 * Sets the level and the power a cast is evaluated at on the test caster, the
 * way a scroll holds them.
 */
private void hold_cast(int level, int power)
{
  dummy->remove_timed_property(PROPERTY_CAST_LEVEL);
  dummy->remove_timed_property(PROPERTY_CAST_POWER);
  dummy->add_timed_property(PROPERTY_CAST_LEVEL, level, HOLD_TIME);
  if (power)
    dummy->add_timed_property(PROPERTY_CAST_POWER, power, HOLD_TIME);
}

/**
 * What a spell or skill does at one level and power, nil when it neither
 * damages nor heals (or fails to answer).
 */
private mapping evaluate(object effect, int level, int power)
{
  mapping balance;
  string error;

  hold_cast(level, power);
  error = catch(balance = effect->query_balance(dummy));
  if (error)
  {
    tell_object(admin, "balance: " + object_name(effect) + " level " + level +
      ": " + error + "\n");
    return nil;
  }

  return balance;
}

/**
 * What a spell or skill changes for a while at one level and power, nil when
 * it changes nothing (or fails to answer). An effect compiled before the
 * function existed has none.
 */
private mapping * evaluate_modifiers(object effect, int level, int power)
{
  mapping * changes;
  string error;

  if (!function_object("query_balance_modifiers", effect))
    return nil;

  hold_cast(level, power);
  error = catch(changes = effect->query_balance_modifiers(dummy));
  if (error)
  {
    tell_object(admin, "balance: " + object_name(effect) + " level " + level +
      " (modifiers): " + error + "\n");
    return nil;
  }

  return arrayp(changes) && sizeof(changes) ? changes : nil;
}

/**
 * Whether a change helps or harms whoever carries it, from the sign of its
 * amount (see make_modifier).
 */
private string modifier_kind(mixed average)
{
  float value;

  if (intp(average))
    value = (float)(int)average;
  else if (floatp(average))
    value = (float)average;
  else
    return "";

  return value > 0.0 ? "buff" : (value < 0.0 ? "debuff" : "");
}

/**
 * The guilds and jobs that teach or relate a spell or skill, as one field.
 */
private string teachers_text(string key)
{
  return teachers[key] ? implode(teachers[key], "|") : "";
}

/**
 * Writes the rows of what a spell or skill changes for a while, one for each
 * change at each level and power; nothing at a level where it changes nothing
 * (one that needs a higher level). The rows of an effect are written at once.
 *
 * @param  key     the spell's path or the skill's id, for its users
 * @param  powers  whether the power changes the numbers (a spell) or not
 */
private void dump_modifiers(string id, string path, string key, object effect,
                            int powers)
{
  mapping * changes;
  mapping targeting;
  mixed * common;
  string lines, users, categories, owner;
  int level, power, last, i;

  // one that keeps the default of BASE_EFFECT changes nothing
  owner = function_object("query_balance_modifiers", effect);
  if (!owner || owner + ".c" == BASE_EFFECT)
    return;

  targeting = effect->query_targeting();
  users = teachers_text(key);
  categories = category_text(effect);
  last = powers ? BALANCE_POWERS : 0;
  lines = "";

  for (level = 1; level <= BALANCE_LEVELS; level++)
  {
    for (power = powers ? 1 : 0; power <= last; power++)
    {
      changes = evaluate_modifiers(effect, level, power);
      if (!changes)
        continue;

      // the cast is still held at this level and power: the cost follows them
      common = ({ level, powers ? power : nil });

      for (i = 0; i < sizeof(changes); i++)
        if (mappingp(changes[i]))
          lines += csv_line(({ id, effect->query_effect_name(),
            powers ? "spell" : "skill",
            modifier_kind(changes[i]["average"]), changes[i]["modifier"],
            changes[i]["what"], changes[i]["on"] }) + common + ({
            changes[i]["average"], changes[i]["minimum"],
            changes[i]["maximum"], changes[i]["seconds"],
            effect->query_balance_cost(dummy), targeting["target_type"],
            targeting["reach"], targeting["intent"],
            targeting["lockout_time"], users, npc_counts[key], categories,
            path, changes[i]["note"] }));
    }

    // a level at a time, as a string can only hold so much
    if (strlen(lines))
      write_file(out_dir + "modifiers.csv", lines);
    lines = "";
  }
}

/**
 * First pass over a spell or skill: takes the names of its targeting data and
 * of the extra numbers it adds, to make the columns of the file.
 */
private void scan_effect(string path, int powers)
{
  mapping balance;
  object effect;
  string * keys;
  int i;

  effect = try_load(path);
  if (!effect || !function_object("query_balance", effect))
    return;

  balance = evaluate(effect, 1, powers ? 1 : 0);
  if (!balance)
    return;

  if (!sizeof(targeting_keys))
    targeting_keys = effect->query_targeting_keys();

  if (!mappingp(balance["extra"]))
    return;

  keys = map_indices(balance["extra"]);
  for (i = 0; i < sizeof(keys); i++)
    if (member_array(keys[i], extra_keys) == -1)
      extra_keys += ({ keys[i] });

  extra_keys = sort_array(extra_keys);
}

/**
 * Writes the rows of a spell or skill, one per level and power, in the file
 * of what it damages or heals and in the file of what it changes for a
 * while; nothing for one that does neither.
 *
 * @param  file    the file to write to
 * @param  powers  whether the power changes the numbers (a spell) or not
 */
private void dump_effect(string file, string id, string path, int powers)
{
  mapping balance;
  object effect;
  string base;
  mixed * row;
  int level, power, last, i;

  effect = try_load(path);
  if (!effect || !function_object("query_balance", effect))
    return;

  if (evaluate(effect, 1, powers ? 1 : 0))
  {
    base = base_of(path);
    last = powers ? BALANCE_POWERS : 0;

    for (level = 1; level <= BALANCE_LEVELS; level++)
      for (power = powers ? 1 : 0; power <= last; power++)
      {
        balance = evaluate(effect, level, power);
        if (!balance)
          continue;

        row = ({ id, effect->query_effect_name(), path, base,
          category_text(effect), balance["kind"] });

        for (i = 0; i < sizeof(targeting_keys); i++)
          row += ({ balance[targeting_keys[i]] });

        row += ({ balance["damage_type"], level,
          powers ? power : nil, balance["average"], balance["minimum"],
          balance["maximum"], balance["rounds"], balance["cost"] });

        // the extra numbers this effect has, empty for the columns it lacks
        for (i = 0; i < sizeof(extra_keys); i++)
          row += ({ mappingp(balance["extra"]) ?
                    balance["extra"][extra_keys[i]] : nil });

        row += ({ balance["note"] });
        put_row(file, row);
      }
  }

  // the users of a spell are keyed by its path, those of a skill by its id
  dump_modifiers(id, path, powers ? path : id, effect, powers);

  dummy->remove_timed_property(PROPERTY_CAST_LEVEL);
  dummy->remove_timed_property(PROPERTY_CAST_POWER);
}

/**
 * Goes through the next effects of the list, a few each time: first to find
 * the columns, then to write the rows.
 *
 * @param  step    the function to call again for the next ones
 * @param  powers  whether the power changes the numbers (a spell) or not
 */
private void step_effects(string step, string file, int powers)
{
  int end;

  end = cursor + EVALUATED_PER_STEP;
  for (; cursor < end && cursor < sizeof(effect_ids); cursor++)
    if (scanning)
      scan_effect(effect_paths[effect_ids[cursor]], powers);
    else
      dump_effect(file, effect_ids[cursor], effect_paths[effect_ids[cursor]],
        powers);

  if (scanning && cursor >= sizeof(effect_ids))
  {
    scanning = 0;
    cursor = 0;
    start_effects_file(file);
  }

  if (cursor < sizeof(effect_ids))
  {
    call_out(step, 0);
    return;
  }

  effect_ids = nil;
  next_step();
}

/**
 * The next spells of the game, a few each time: the ones the spells table
 * lists and the attack effects of the npc templates that no table lists.
 */
void step_spells()
{
  if (!effect_ids)
  {
    start_modifiers_file();
    start_effects(table("spells", master)->query_spells() + other_spells);
  }

  step_effects("step_spells", "effects.csv", 1);
}

/**
 * The next skills of the game, a few each time, and the attack effects that
 * are skills and no table lists.
 */
void step_skills()
{
  mapping rows, found;
  string * ids;
  int i;

  if (!effect_ids)
  {
    rows = table("skills", master)->query_skills();
    found = ([ ]);
    ids = map_indices(rows);
    for (i = 0; i < sizeof(ids); i++)
      if (stringp(rows[ids[i]][0]))
        found[ids[i]] = rows[ids[i]][0] + ".c";

    start_effects(found + other_skills);
  }

  step_effects("step_skills", "skills.csv", 0);
}

// ===== items =====

/**
 * The rows of one entry of an item: what one use of it gives (an amount of
 * query_balance, kind damage, heal or gp) or one change it makes for a while
 * (a modifier of query_balance_modifiers).
 *
 * @param  common  ({ level, power }) of the row
 * @param  spell   the spell a scroll casts, nil for any other item
 */
private string item_line(object item, mapping entry, int modifier,
                         mixed * common, string spell)
{
  mixed * row;
  int i;

  row = ({ id_of(base_name(item) + ".c"), item->query_name() });

  if (modifier)
    row += ({ modifier_kind(entry["average"]), entry["modifier"],
              entry["what"], entry["on"] });
  else
    row += ({ entry["kind"], "", entry["damage_type"], "" });

  row += common + ({ entry["average"], entry["minimum"], entry["maximum"],
    modifier ? entry["seconds"] : nil, item->query_value(), spell });

  for (i = 0; i < sizeof(item_extra_keys); i++)
    row += ({ !modifier && mappingp(entry["extra"]) ?
              entry["extra"][item_extra_keys[i]] : nil });

  return csv_line(row + ({ base_name(item) + ".c", entry["note"] }));
}

/**
 * What an item does at one level, as the entries item_line writes: the
 * amount of query_balance first, then the changes of query_balance_modifiers.
 * A scroll answers with the spell it casts, at the level and the power it is
 * written with.
 *
 * @return ({ ({ entry, modifier }), ... })
 */
private mixed * item_entries(object item, int level)
{
  object answers;
  mixed balance, changes;
  mixed * out;
  string error;
  int i;

  answers = item;
  if (item->query_scroll() && stringp(item->query_scroll_spell()))
  {
    answers = try_load(item->query_scroll_spell());
    if (!answers)
      return ({ });
    hold_cast(item->query_scroll_level(), item->query_scroll_power());
  }
  else
    dummy->set_level(level);

  out = ({ });
  error = catch(balance = answers->query_balance(dummy));
  if (!error && function_object("query_balance_modifiers", answers))
    error = catch(changes = answers->query_balance_modifiers(dummy));

  if (error)
  {
    tell_object(admin, "balance: " + object_name(item) + " level " + level +
      ": " + error + "\n");
    return out;
  }

  if (mappingp(balance))
    out += ({ ({ balance, 0 }) });
  for (i = 0; arrayp(changes) && i < sizeof(changes); i++)
    if (mappingp(changes[i]))
      out += ({ ({ changes[i], 1 }) });

  return out;
}

/**
 * The items among the sources that may answer the dump: not the spells and
 * skills (their own files list them), and only what answers something.
 * Their extra numbers make the columns of the items file.
 */
private void find_items()
{
  string * found;
  mixed * entries;
  object item;
  string * keys;
  int i, j, k;

  found = ({ });
  for (i = 0; i < sizeof(item_files); i++)
  {
    item = try_load(item_files[i]);
    if (!item || is_effect(item))
      continue;

    entries = item_entries(item, 1);
    if (!sizeof(entries))
      continue;

    found += ({ item_files[i] });
    for (j = 0; j < sizeof(entries); j++)
    {
      if (entries[j][1] || !mappingp(entries[j][0]["extra"]))
        continue;

      keys = map_indices(entries[j][0]["extra"]);
      for (k = 0; k < sizeof(keys); k++)
        if (member_array(keys[k], item_extra_keys) == -1)
          item_extra_keys += ({ keys[k] });
    }
  }

  item_files = found;
  item_extra_keys = sort_array(item_extra_keys);
}

/**
 * The items of the game that declare what they do, a few each time: one row
 * for each entry at each level of whoever uses them (1 to BALANCE_LEVELS), or
 * at the level a scroll is written with.
 */
void step_items()
{
  mixed * entries, * common;
  object item;
  string lines, spell;
  int end, level, i;

  // the first call finds them and their columns
  if (!item_extra_keys)
  {
    item_extra_keys = ({ });
    find_items();
    cursor = 0;
    start_file("items.csv", ({ "item", "name", "kind", "modifier", "what",
      "on", "level", "power", "average", "minimum", "maximum", "seconds",
      "value", "spell" }) + item_extra_keys + ({ "file", "note" }));
  }

  end = cursor + ITEMS_PER_STEP;
  for (; cursor < end && cursor < sizeof(item_files); cursor++)
  {
    item = try_load(item_files[cursor]);
    if (!item)
      continue;

    lines = "";
    if (item->query_scroll())
    {
      spell = id_of(item->query_scroll_spell());
      common = ({ item->query_scroll_level(), item->query_scroll_power() });
      entries = item_entries(item, 0);
      for (i = 0; i < sizeof(entries); i++)
        lines += item_line(item, entries[i][0], entries[i][1], common, spell);
    }
    else
      for (level = 1; level <= BALANCE_LEVELS; level++)
      {
        entries = item_entries(item, level);
        for (i = 0; i < sizeof(entries); i++)
          lines += item_line(item, entries[i][0], entries[i][1],
            ({ level, nil }), nil);

        // a level at a time, as a string can only hold so much
        if (strlen(lines))
          write_file(out_dir + "items.csv", lines);
        lines = "";
      }

    if (strlen(lines))
      write_file(out_dir + "items.csv", lines);
  }

  dummy->remove_timed_property(PROPERTY_CAST_LEVEL);
  dummy->remove_timed_property(PROPERTY_CAST_POWER);

  if (cursor < sizeof(item_files))
  {
    call_out("step_items", 0);
    return;
  }

  next_step();
}

// ===== the entry point =====

/**
 * Starts a dump of a game, in steps; the admin is told when it is done.
 *
 * @param  me    the admin who asked
 * @param  name  the game, by its folder name
 * @return an error to show, or "" when the dump started
 */
string start_dump(object me, string name)
{
  if (running)
    return "A balance dump is already running.\n";

  if (!strlen(name) || file_size("/games/" + name + "/master.c") < 0)
    return "There is no game '" + name + "'.\n";

  game = name;
  admin = me;
  master = try_load("/games/" + game + "/master.c");
  out_dir = "/games/" + game + "/docs/balance/";
  mkdir("/games/" + game + "/docs");
  mkdir(out_dir);

  dummy = make_dummy();
  effect_ids = nil;
  teachers = ([ ]);
  npc_counts = ([ ]);
  walk_dirs = ({ game_dir() });
  template_files = ({ });
  source_files = ({ });
  item_files = ({ });
  table_paths = nil;
  other_spells = ([ ]);
  other_skills = ([ ]);
  item_extra_keys = nil;

  queue = ({ "step_stat_bonuses", "step_races", "step_classes", "step_guilds",
             "step_jobs", "step_baselines", "step_walk", "step_sources",
             "step_npcs", "step_spells", "step_skills", "step_items" });
  running = 1;

  tell_object(me, "Dumping the balance of '" + game + "' into " + out_dir + "...\n");
  next_step();
  return "";
}
