// enchant-service.c -- raising the enchantment of a weapon, armour or shield for
// a price, as an NPC component.
//
// A service somebody sells, like heal-service. The player hands over a weapon
// they hold or an armour or shield they wear and the NPC raises its own
// enchantment to the level it works (+1), keeping the item as it is. Nothing is
// taken until the item is accepted. Items that are already magic, or that are
// not a weapon, armour or shield, are refused.
//
// Attributes, every one optional (store only what differs from the default):
//   "price"    - base coins for each enchantment; without it the service is free
//   "level"    - the enchantment the item is left with (default 1)

#include <language.h>

inherit component "/lib/npc/component.c";
inherit fee "/lib/npc/service-fee.c";

#define ENCHANT_DEFAULT_LEVEL 1

private int enchant_price, enchant_level;

void create()
{
  component::create();
  enchant_price = 0;
  enchant_level = 0;
}

mapping query_component_actions()
{
  mapping out;
  string * verbs;
  int i;

  out = ([ ]);

  verbs = _LANG_ENCHANT_SERVICE_INFO_VERBS;
  for (i = 0; i < sizeof(verbs); i++)
    out[verbs[i]] = "do_info";

  verbs = _LANG_ENCHANT_SERVICE_VERBS;
  for (i = 0; i < sizeof(verbs); i++)
    out[verbs[i]] = "do_enchant";

  return out;
}

/**
 * The enchantment an item is left with: the "level" attribute, or the default.
 */
private int _query_target_level()
{
  return enchant_level > 0 ? enchant_level : ENCHANT_DEFAULT_LEVEL;
}

int do_info(string str)
{
  string price_text;

  if (!query_entity())
    return 0;

  query_entity()->do_say(_LANG_ENCHANT_SERVICE_INFO);

  if (enchant_price > 0)
  {
    price_text = price_words(enchant_price);
    query_entity()->do_say(_LANG_ENCHANT_SERVICE_INFO_PRICE);
  }
  return 1;
}

int do_enchant(string str)
{
  object who, me, payer, item, * found;
  string price_text;
  int i;

  who = this_player();
  me = query_entity();
  if (!who || !me)
    return 0;

  if (!str || !strlen(str))
  {
    me->do_say(_LANG_ENCHANT_SERVICE_WHAT);
    return 1;
  }

  if (who->query_dead())
  {
    me->do_say(_LANG_ENCHANT_SERVICE_DEAD);
    return 1;
  }

  if (who->query_is_fighting() || me->query_is_fighting())
  {
    me->do_say(_LANG_ENCHANT_SERVICE_FIGHTING);
    return 1;
  }

  // among the items the words name, the one in use is the one handed over
  found = all_inventory(who);
  item = nil;
  for (i = 0; i < sizeof(found); i++)
    if (found[i]->id(str) && (!item || (!item->query_in_use() && found[i]->query_in_use())))
      item = found[i];

  if (!item)
  {
    me->do_say(_LANG_ENCHANT_SERVICE_NOT_CARRIED);
    return 1;
  }

  // only equipment has an enchantment to raise
  if (!item->query_weapon() && !item->query_armour() && !item->query_shield())
  {
    me->do_say(_LANG_ENCHANT_SERVICE_CANNOT);
    return 1;
  }

  // it must be in use, so what is handed over is really the player's gear
  if (!item->query_in_use())
  {
    me->do_say(item->query_weapon() ? _LANG_ENCHANT_SERVICE_NOT_HELD :
                                      _LANG_ENCHANT_SERVICE_NOT_WORN);
    return 1;
  }

  if (item->query_enchant() >= _query_target_level())
  {
    me->do_say(_LANG_ENCHANT_SERVICE_ALREADY);
    return 1;
  }

  // Nothing is taken until the player can pay the whole of it
  payer = nil;
  if (enchant_price > 0)
  {
    price_text = price_words(enchant_price);
    payer = find_payer(who, enchant_price, 0);
    if (!payer)
    {
      me->do_say(_LANG_ENCHANT_SERVICE_CANNOT_PAY);
      return 1;
    }
  }

  if (payer)
    take_payment(payer, enchant_price);

  item->set_enchant(_query_target_level());

  tell_object(who, _LANG_ENCHANT_SERVICE_DONE);
  tell_room(environment(who), _LANG_ENCHANT_SERVICE_DONE_ROOM, who);
  return 1;
}

mapping query_auto_load_attributes()
{
  mapping out;

  out = component::query_auto_load_attributes();
  if (enchant_price > 0)
    out["price"] = enchant_price;
  if (enchant_level > 0)
    out["level"] = enchant_level;
  return out;
}

void init_auto_load_attributes(mapping args)
{
  component::init_auto_load_attributes(args);
  if (!args)
    return;
  if (intp(args["price"]))
    enchant_price = args["price"];
  if (intp(args["level"]))
    enchant_level = args["level"];
}
