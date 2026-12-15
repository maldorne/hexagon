/*
 * titles.c -- every title that can be had, and who gets it.
 * neverbot 09/2026
 *
 * One flat mapping of id to data. Where a title comes from is a field of the
 * entry, not the way the table is indexed:
 *
 *   ([ "<game>:sword-hardened": ([ "text": "Espada Curtida",
 *                                  "from": TITLE_FROM_CLASS,
 *                                  "needs": ([ "class": "fighter",
 *                                              "level": 10 ]) ]),
 *      "<game>:champion":       ([ "text": ({ "Campeón", "Campeona" }),
 *                                  "from": TITLE_FROM_DEED ]) ])
 *
 * `text` is one string when the language or the word does not tell the genders
 * apart, and a pair when it does. An entry with `needs` is granted on its own as
 * soon as a player meets it; one without is granted by whoever awards the deed,
 * with a call to grant().
 *
 * A game has its own handler inheriting this one, which is where its class,
 * guild and job titles live -- classes belong to each game. Only what belongs to
 * no game stays here, so that it survives a character moving between games, and
 * ids carry the game they come from.
 */

#include <living/titles.h>
#include <language.h>

private mapping titles;

// prototypes
void add_title(string id, mapping data);

void create()
{
  titles = ([ ]);

  // finishing a demo game gives a character its first title, and it comes along
  // when they leave the demo for another game
  add_title("demo-finished", ([ "text": _LANG_TITLE_DEMO_FINISHED,
                                "from": TITLE_FROM_DEED ]));
}

void add_title(string id, mapping data)
{
  if (!stringp(id) || !strlen(id) || !mappingp(data))
    return;

  if (!titles)
    titles = ([ ]);

  titles[id] = data;
}

void remove_title(string id) { titles = map_delete(titles, id); }

mapping query_titles() { return titles; }
mapping query_title_data(string id) { return titles[id]; }
int is_title(string id) { return mappingp(titles[id]); }

// The words of a title for somebody of this gender: the only string when there
// is one, the feminine when there are two and the gender asks for it.
string query_title_text(string id, varargs int gender)
{
  mixed text;

  if (!mappingp(titles[id]))
    return nil;

  text = titles[id]["text"];

  if (stringp(text))
    return text;

  if (!pointerp(text) || !sizeof(text))
    return nil;

  if (gender == 2 && sizeof(text) > 1)
    return text[1];

  return text[0];
}

string query_title_from(string id)
{
  if (!mappingp(titles[id]))
    return nil;

  return titles[id]["from"];
}

// Whether a class, guild or job path is the one a title's conditions name: they
// name it by its file, with no directory and no extension.
private int is_source(string path, string name)
{
  string * parts;

  if (!stringp(path) || !strlen(path))
    return 0;

  parts = explode(path, "/");
  return parts[sizeof(parts) - 1] == name + ".c";
}

// The job held whose file is named so, nil when none.
private string held_job(object who, string name)
{
  string * held;
  int i;

  held = who->query_job_obs();
  for (i = 0; i < sizeof(held); i++)
    if (is_source(held[i], name))
      return held[i];

  return nil;
}

// Whether somebody meets what a title asks for. A level is a floor, so the
// titles of every level already passed are granted and kept. A job level is
// the level of the job the title names, or the highest of the jobs held.
private int meets(object who, mapping needs)
{
  string job;

  job = nil;

  if (needs["class"] && !is_source(who->query_class_ob(), needs["class"]))
    return 0;

  if (needs["guild"] && !is_source(who->query_guild_ob(), needs["guild"]))
    return 0;

  if (needs["job"] && !(job = held_job(who, needs["job"])))
    return 0;

  if (needs["level"] && who->query_level() < needs["level"])
    return 0;

  if (needs["guild_level"] && who->query_guild_level() < needs["guild_level"])
    return 0;

  if (needs["job_level"] &&
      (job ? who->query_job_level(job) : who->query_job_level()) < needs["job_level"])
    return 0;

  return 1;
}

// Give somebody a title and tell them so. Answers whether it was new to them.
int grant(object who, string id)
{
  string text;

  if (!who || !mappingp(titles[id]))
    return 0;

  if (!who->grant_title(id))
    return 0;

  text = query_title_text(id, who->query_gender());

  if (interactive(who))
    tell_object(who, _LANG_TITLE_GRANTED);

  return 1;
}

/**
 * Takes a title back from somebody (a level that is no longer theirs). It
 * leaves no message.
 *
 * @return 1 when they had it
 */
int revoke(object who, string id)
{
  if (!who)
    return 0;

  return who->remove_title(id);
}

// Every title somebody now qualifies for, granted at once. Deeds are left
// alone: they have no conditions and are awarded by hand.
int check_titles(object who)
{
  string * ids;
  mapping needs;
  int i, granted;

  if (!who || !who->query_player())
    return 0;

  ids = map_indices(titles);

  for (i = 0; i < sizeof(ids); i++)
  {
    if (who->has_title(ids[i]))
      continue;

    needs = titles[ids[i]]["needs"];

    if (!mappingp(needs) || !map_sizeof(needs))
      continue;

    if (!meets(who, needs))
      continue;

    granted += grant(who, ids[i]);
  }

  return granted;
}

// The titles somebody holds that this game can resolve, in the order they were
// granted. An id from another game is kept in the sheet but not answered here.
string * query_titles_of(object who)
{
  string * held, * result;
  int i;

  result = ({ });

  if (!who)
    return result;

  held = who->query_earned_titles();

  for (i = 0; i < sizeof(held); i++)
    if (mappingp(titles[held[i]]))
      result += ({ held[i] });

  return result;
}
