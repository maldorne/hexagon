// backstabber.c -- an NPC that stabs whoever fights it, as an NPC component.
//
// When a blow is exchanged in the NPC's place and the NPC is in it, the
// backstab skill is fired on the NPC's behalf (run_now): no energy, lockout,
// weapon nor roll, since in a fight there is nothing left to sneak up on. Then
// the NPC rests for a cooldown before it may stab again. Only the skill
// object is needed, not that the NPC knows it; how hard it stabs follows its
// level, its dexterity and its ability, if it knows the skill.
//
// Attributes, all optional (an attribute is stored only when it differs from
// its default):
//   when      "attacked": stabs whoever attacks it                ("attacked")
//             "fighting": also stabs whoever it attacks
//   cooldown  seconds between two stabs of this NPC               (20)

#include <living/skills.h>

inherit component "/lib/npc/component.c";

#define BACKSTAB_SKILL_PATH "/lib/obj/skills/backstab.c"

#define DEFAULT_COOLDOWN 20

#define WHEN_ATTACKED "attacked"
#define WHEN_FIGHTING "fighting"

private string when;
private int cooldown;

// time() of the last stab, 0 if none
static int last_stab;

void create()
{
  component::create();
  when = WHEN_ATTACKED;
  cooldown = DEFAULT_COOLDOWN;
  last_stab = 0;
}

/**
 * A blow in the place: when the NPC is in it, on the side its attribute names,
 * and it is rested, it stabs the other fighter.
 *
 * @param ob the one attacked
 * @param fighters ({ attacked, attacker })
 */
void event_fight_in_progress(object ob, object * fighters)
{
  object npc, victim;

  npc = query_entity();
  if (!npc || npc->query_dead() || !pointerp(fighters) || sizeof(fighters) < 2)
    return;

  if (fighters[0] == npc)
    victim = fighters[1];
  else if (when == WHEN_FIGHTING && fighters[1] == npc)
    victim = fighters[0];
  else
    return;

  if (!victim || victim->query_dead() || environment(victim) != environment(npc))
    return;

  if (last_stab && time() - last_stab < cooldown)
    return;
  last_stab = time();

  load_object(BACKSTAB_SKILL_PATH)->run_now(npc, victim);
}

mapping query_auto_load_attributes()
{
  mapping attrs;

  attrs = component::query_auto_load_attributes();

  if (when != WHEN_ATTACKED)
    attrs["when"] = when;
  if (cooldown != DEFAULT_COOLDOWN)
    attrs["cooldown"] = cooldown;

  return attrs;
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!args)
    return;

  if (stringp(args["when"]))
    when = args["when"];
  if (intp(args["cooldown"]))
    cooldown = args["cooldown"];
}

mixed * stats()
{
  return component::stats() + ({ ({ "When", when }), ({ "Cooldown", cooldown }) });
}
