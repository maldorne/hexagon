/*
 * quests.c -- the one place that decides anything about a quest.
 *
 * Quest system for CcMud, neverbot 03/09: the checks lived in a mixin every
 *   provider inherited (global/basic/quests.c), and the rest in the questman
 * Rewritten for Hexagon, neverbot 09/2026: one handler decides, and the sources
 *   only call it
 *
 * Quests are offered from several places: an npc, a monster, a location, a book,
 * or an event with no object behind it. None of them decides: they call offer(),
 * accept(), complete() or abandon() here, and this handler is what checks whether
 * the player may, moves the player's store on and pays the rewards.
 *
 * A game has its own handler inheriting this one, and registers the quests it
 * ships in its create() with add_quest(). Quests are addressed by their id,
 * never by the path of the file that defines them.
 *
 * Rewards are granted here, from the closed vocabulary in <living/quests.h>, and
 * only once a hand-in has been accepted. A quest never hands out anything by
 * itself.
 */

#include <living/quests.h>
#include <mud/time.h>
#include <user/quests.h>
#include <living/persisted.h>
#include <living/skills.h>
#include <living/titles.h>
#include <language.h>

// id -> the path of the file that defines it
private mapping quest_paths;

// prototypes
object query_quest(string id);
int query_objective_progress(object who, string id, int which);
private void pay_item(object who, string path);

void create()
{
  quest_paths = ([ ]);
}

// A game registers each quest it ships. The id comes from the definition, so a
// quest cannot be registered under a name it does not answer to.
void add_quest(string path)
{
  object quest;

  catch(quest = load_object(path));

  if (!quest)
  {
    log_file(QUESTS_LOG, "cannot load " + path + "\n");
    return;
  }

  if (!strlen(quest->query_id()))
  {
    log_file(QUESTS_LOG, "no id in " + path + "\n");
    return;
  }

  quest_paths[quest->query_id()] = path;
}

string * query_quest_ids() { return map_indices(quest_paths); }

// The definition of a quest, or nil if this game has no such quest.
object query_quest(string id)
{
  object quest;

  if (!quest_paths[id])
    return nil;

  catch(quest = load_object(quest_paths[id]));

  return quest;
}

/*
 * The quests of a chain, ordered by the step each one declares. Read from the
 * quests themselves, so a chain is never written down anywhere: adding a step is
 * declaring it in the quest, and nothing in a player's savefile knows about it.
 */
string * query_chain_steps(string chain)
{
  string * ids, * out;
  object quest;
  int * steps;
  int i, j, k;

  ids = query_quest_ids();
  out = ({ });
  steps = ({ });

  for (i = 0; i < sizeof(ids); i++)
  {
    quest = query_quest(ids[i]);

    if (!quest || quest->query_chain() != chain)
      continue;

    // by the step it declares, lowest first
    k = sizeof(out);
    for (j = 0; j < sizeof(out); j++)
      if (quest->query_chain_step() < steps[j])
      {
        k = j;
        break;
      }

    out = out[0 .. k - 1] + ({ ids[i] }) + out[k ..];
    steps = steps[0 .. k - 1] + ({ quest->query_chain_step() }) + steps[k ..];
  }

  return out;
}

// The name of a chain, and what it is all for: whatever its first step that
// declares them says. Empty for a chain whose steps declare nothing.
string query_chain_title(string chain)
{
  string * ids;
  object quest;
  int i;

  ids = query_chain_steps(chain);

  for (i = 0; i < sizeof(ids); i++)
  {
    quest = query_quest(ids[i]);

    if (quest && strlen(quest->query_chain_title()))
      return quest->query_chain_title();
  }

  return "";
}

string query_chain_description(string chain)
{
  string * ids;
  object quest;
  int i;

  ids = query_chain_steps(chain);

  for (i = 0; i < sizeof(ids); i++)
  {
    quest = query_quest(ids[i]);

    if (quest && strlen(quest->query_chain_description()))
      return quest->query_chain_description();
  }

  return "";
}

// Which game a player's quests belong to. Taken from the player, so the same
// character keeps separate progress per game.
private string game_of(object who)
{
  return game_name(who);
}

/**
 * Whether two times fall on the same calendar day of the mud's local time.
 */
private int _is_same_day(int first, int second)
{
  mixed * a, * b;

  a = localtime(first);
  b = localtime(second);
  return a[LT_YEAR] == b[LT_YEAR] && a[LT_YDAY] == b[LT_YDAY];
}

/*
 * Whether a player may take a quest. Returns one of the QUEST_* answers, so a
 * caller can tell a player why rather than only that they cannot.
 */
int check_can_take(object who, string id)
{
  object quest;
  string game;
  int i;
  string * needs;

  quest = query_quest(id);

  if (!quest)
    return QUEST_UNKNOWN;

  game = game_of(who);

  if (who->is_doing_quest(game, id))
    return QUEST_ALREADY;

  // a quest that is not repeatable is taken once and never again
  if (who->has_completed_quest(game, id) && !quest->query_repeatable())
    return QUEST_DONE;

  // a daily one waits for the next real day
  if (quest->query_daily() && who->has_completed_quest(game, id) &&
      _is_same_day(who->query_completed_quests(game)[id][QUEST_LAST], time()))
    return QUEST_TODAY;

  if (quest->query_needs_level() &&
      who->query_level() < quest->query_needs_level())
    return QUEST_NEEDS;

  needs = quest->query_needs_quests();

  for (i = 0; i < sizeof(needs); i++)
    if (!who->has_completed_quest(game, needs[i]))
      return QUEST_NEEDS;

  if (!quest->can_take(who))
    return QUEST_NEEDS;

  return QUEST_OK;
}

// Whether every objective of a quest the player is doing has been met.
int objectives_met(object who, string id)
{
  object quest;
  mapping * objectives;
  int * progress;
  int i;

  quest = query_quest(id);
  progress = who->query_progress(game_of(who), id);

  if (!quest || !progress)
    return 0;

  objectives = quest->query_objectives();

  for (i = 0; i < sizeof(objectives); i++)
    if (progress[i] < objectives[i][OBJ_COUNT])
      return 0;

  return 1;
}

int check_can_complete(object who, string id)
{
  object quest;

  quest = query_quest(id);

  if (!quest)
    return QUEST_UNKNOWN;

  if (!who->is_doing_quest(game_of(who), id))
    return QUEST_UNKNOWN;

  if (!objectives_met(who, id))
    return QUEST_INCOMPLETE;

  // a string is the reason the quest refuses
  if (stringp(quest->can_complete(who)) || !quest->can_complete(who))
    return QUEST_INCOMPLETE;

  return QUEST_OK;
}

/**
 * Why a quest being done cannot be handed in, to tell the player.
 * @param who  the player
 * @param id   the quest id
 * @return nil when it can be handed in; otherwise the line to tell: the
 *         objectives still missing, or the reason the quest gives
 */
string query_complete_refusal(object who, string id)
{
  object quest;
  mapping * objectives;
  int * progress;
  string missing;
  mixed answer;
  int i;

  if (check_can_complete(who, id) == QUEST_OK)
    return nil;

  quest = query_quest(id);

  if (!quest || !who->is_doing_quest(game_of(who), id))
    return _LANG_QUEST_REFUSED_GENERIC;

  if (!objectives_met(who, id))
  {
    objectives = quest->query_objectives();
    progress = who->query_progress(game_of(who), id);
    missing = "";

    for (i = 0; i < sizeof(objectives); i++)
      if (progress[i] < objectives[i][OBJ_COUNT] && strlen(objectives[i][OBJ_TEXT]))
        missing += (strlen(missing) ? ", " : "") + objectives[i][OBJ_TEXT] +
                   " (" + progress[i] + "/" + objectives[i][OBJ_COUNT] + ")";

    return strlen(missing) ? _LANG_QUEST_OBJECTIVES_MISSING :
                             _LANG_QUEST_OBJECTIVES_UNMET;
  }

  answer = quest->can_complete(who);

  if (stringp(answer) && strlen(answer))
    return (string)answer + "\n";

  return _LANG_QUEST_REFUSED_GENERIC;
}

/*
 * The object carrying a creature's quest giver code, or nil when it has none: the
 * creature itself when it is a monster inheriting /lib/quests/giver.c, or
 * the quest-giver component when it is an npc -- the way the ventures handler
 * takes either a shop room or a location's shop component. Callers keep the
 * creature, which is what they show and name; this is only for asking.
 */
object giver_of(object ob)
{
  object component;

  if (!ob)
    return nil;

  component = ob->query_component_by_type("quest-giver");

  if (component)
    return component;

  if (ob->query_quest_object())
    return ob;

  return nil;
}

// Of a list of quest ids, the ones somebody could take right now. Sources hold
// the list; deciding is this handler's job, so both the monster mixin and the npc
// component ask here instead of each filtering on its own.
string * takeable(object who, string * ids)
{
  string * out;
  int i;

  out = ({ });

  for (i = 0; i < sizeof(ids); i++)
    if (check_can_take(who, ids[i]) == QUEST_OK)
      out += ({ ids[i] });

  return out;
}

// Of a list of quest ids, the ones somebody could hand in right now.
string * completable(object who, string * ids)
{
  string * out;
  int i;

  out = ({ });

  for (i = 0; i < sizeof(ids); i++)
    if (check_can_complete(who, ids[i]) == QUEST_OK)
      out += ({ ids[i] });

  return out;
}

/*
 * Give a player a quest. `source` is whoever handed it over, remembered so the
 * log can say where it came from. Returns a QUEST_* answer.
 */
int accept(object who, string id, varargs string source)
{
  object quest;
  int answer;

  answer = check_can_take(who, id);

  if (answer != QUEST_OK)
    return answer;

  quest = query_quest(id);

  if (!source)
    source = "";

  who->start_quest(game_of(who), id, quest->query_objective_count(), source);

  tell_object(who, _LANG_QUEST_ACCEPTED);

  // what the giver says as it hands the work over, when it says anything
  if (strlen(quest->query_accept_message()))
    tell_object(who, "\n" + wrap(quest->query_accept_message(),
                                 this_user()->query_cols()));

  quest->event_accepted(who);

  return QUEST_OK;
}

void abandon(object who, string id)
{
  object quest;

  if (!who->is_doing_quest(game_of(who), id))
    return;

  quest = query_quest(id);

  who->abandon_quest(game_of(who), id);

  if (quest)
  {
    tell_object(who, _LANG_QUEST_ABANDONED);

    // whatever the quest set or gave when it was taken
    quest->event_abandoned(who);
  }
}

/*
 * Pay one reward. Every kind the system knows is here and nowhere else, so a
 * quest cannot invent one, and nothing is paid before the hand-in is accepted.
 */
private void pay_reward(object who, mapping reward)
{
  mixed value;

  value = reward[REWARD_VALUE];

  switch (reward[REWARD_KIND])
  {
    case REWARD_XP:
      who->adjust_xp(value);
      break;

    // ({ job path, level }): the job held rises to that level, never lowers
    case REWARD_JOB_LEVEL:
      if (who->has_job(value[0]) && who->query_job_level(value[0]) < value[1])
        who->set_job_level(value[0], value[1]);
      break;

    // ({ amount, currency })
    case REWARD_MONEY:
      who->adjust_money(value[0], value[1]);
      break;

    case REWARD_ITEM:
      pay_item(who, value);
      break;

    case REWARD_TITLE:
      handler(TITLES_HANDLER, who)->grant(who, value);
      break;

    case REWARD_SKILL:
      // a skill id, or ({ id, value }) with the value by the skill's kind
      // (ability, level); a value never lowers what the player already has
      if (pointerp(value))
      {
        who->add_known_skill(value[0]);
        if (who->query_skill_value(value[0]) < value[1])
          who->set_skill_value(value[0], value[1]);
      }
      else
        who->add_known_skill(value);
      break;
  }
}

// An item reward is a path, cloned into the player. It is dropped where they
// stand when they cannot carry it, rather than lost.
private void pay_item(object who, string path)
{
  object item;

  catch(item = clone_object(path));

  if (!item)
  {
    log_file(QUESTS_LOG, "cannot clone the item of a reward: " + path + "\n");
    return;
  }

  if (item->move(who))
    item->move(environment(who));
}

/*
 * Take a finished quest back. Checks first, because a hand-in that is refused
 * must pay nothing, then pays every reward and writes the quest down as done.
 */
int complete(object who, string id)
{
  object quest;
  mapping * rewards;
  int answer, i;

  answer = check_can_complete(who, id);

  if (answer != QUEST_OK)
    return answer;

  quest = query_quest(id);
  rewards = quest->query_rewards();

  who->complete_quest(game_of(who), id);

  // whatever the quest itself does as it is handed in, such as taking back
  // what it asked for
  quest->event_completed(who);

  // what the taker says as it takes the quest back, before whatever it pays
  if (strlen(quest->query_complete_message()))
    tell_object(who, "\n" + wrap(quest->query_complete_message(),
                                 this_user()->query_cols()));

  for (i = 0; i < sizeof(rewards); i++)
    pay_reward(who, rewards[i]);

  tell_object(who, _LANG_QUEST_COMPLETED);

  return QUEST_OK;
}

/*
 * Progress. Every event that can advance a quest ends up here: the handler walks
 * the player's active quests and credits the objectives whose target matches,
 * so no caller has to know what anybody is doing.
 */
private void advance(object who, string kind, string target, int amount)
{
  string game;
  string * ids;
  object quest;
  mapping * objectives;
  int i, j, before, after;
  string message;

  game = game_of(who);
  ids = map_indices(who->query_active_quests(game));

  for (i = 0; i < sizeof(ids); i++)
  {
    quest = query_quest(ids[i]);

    if (!quest)
      continue;

    objectives = quest->query_objectives();

    for (j = 0; j < sizeof(objectives); j++)
    {
      if (objectives[j][OBJ_KIND] != kind ||
          objectives[j][OBJ_TARGET] != target)
        continue;

      before = query_objective_progress(who, ids[i], j);
      after = who->adjust_progress(game, ids[i], j, amount,
                                   objectives[j][OBJ_COUNT]);

      if (after == before)
        continue;

      if (after >= objectives[j][OBJ_COUNT])
        message = _LANG_QUEST_OBJECTIVE_DONE;
      else
        message = _LANG_QUEST_OBJECTIVE_PROGRESS;

      if (objectives_met(who, ids[i]))
        message += _LANG_QUEST_OBJECTIVES_MET;

      // queued with the rest of what the player is told at the end of the
      // round, such as a death blow, so they read together
      if (interactive(who))
        who->user()->add_notification("quest", message);
      else
        tell_object(who, message + "\n");
    }
  }
}

int query_objective_progress(object who, string id, int which)
{
  int * progress;

  progress = who->query_progress(game_of(who), id);

  if (!progress || which < 0 || which >= sizeof(progress))
    return 0;

  return progress[which];
}

// The stable id objectives name a creature by: its template id, taken from the
// source an npc was spawned from, or from the file of a monster.
private string creature_id(object who, object creature)
{
  string source;

  source = creature->query_npc_source();

  if (!source || !strlen(source))
    source = base_name(creature);

  return BESTIARY_HANDLER->template_id(game_of(who), source);
}

// A player took part in killing something.
void killed(object who, object creature)
{
  advance(who, OBJECTIVE_KILL, creature_id(who, creature), 1);
}

// A player won a practice fight against something, without killing it.
void beaten(object who, object creature)
{
  advance(who, OBJECTIVE_BEAT, creature_id(who, creature), 1);
}

/**
 * The citizenship whose guards would take a creature to a cell for a player:
 * that of the first quest the player is doing with a capture objective on the
 * creature not met yet. The crimes handler asks it after the player beats a
 * creature.
 *
 * @param who the player
 * @param creature the creature
 * @return the quest's capture citizenship, or "" when no quest wants it
 */
string query_capture_citizenship(object who, object creature)
{
  string game, target;
  string * ids;
  object quest;
  mapping * objectives;
  int i, j;

  if (!who || !creature)
    return "";

  game = game_of(who);
  target = creature_id(who, creature);
  ids = map_indices(who->query_active_quests(game));

  for (i = 0; i < sizeof(ids); i++)
  {
    quest = query_quest(ids[i]);
    if (!quest || !strlen(quest->query_capture_citizenship()))
      continue;

    objectives = quest->query_objectives();
    for (j = 0; j < sizeof(objectives); j++)
      if (objectives[j][OBJ_KIND] == OBJECTIVE_CAPTURE &&
          objectives[j][OBJ_TARGET] == target &&
          query_objective_progress(who, ids[i], j) < objectives[j][OBJ_COUNT])
        return quest->query_capture_citizenship();
  }

  return "";
}

/**
 * Something a player beat was brought into a cell.
 */
void captured(object who, object creature)
{
  advance(who, OBJECTIVE_CAPTURE, creature_id(who, creature), 1);
}

// A player reached a place.
void reached(object who, string where)
{
  advance(who, OBJECTIVE_REACH, where, 1);
}

// A player talked to somebody.
void talked(object who, string target)
{
  advance(who, OBJECTIVE_TALK, target, 1);
}

// A player picked something up, or parted with it: an amount of -1 is what takes
// the counter back down.
void carried(object who, string target, int amount)
{
  advance(who, OBJECTIVE_GET, target, amount);
}
