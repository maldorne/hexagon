/*
 * Changes for Hexagon, neverbot 01/2025
 * 
 * - shop functions refactored in several files, to be inherited both
 *   from the shop room (/lib/ventures/shop.c) and the shop component
 *   for locations (/lib/location/components/shop.c). More info about
 *   previous changes in the header comments of the original shop file.
 * - new create_vault() and destroy_vault() to allow batch operations
 *   without having to recreate the vault-obj every time. Mainly used from
 *   the ventures handler.
 * - IMPORTANT: if you create a vault with create_vault, the shop won't
 *   be available to use while it exists (the same as when a player 
 *   executes an action, the shop is blocked from start to the end of the
 *   action). BUT with create_vault, the vault won't be destroyed automatically
 *   until you call destroy_vault(). Check the ventures handler to check how
 *   it has been done if any doubts.
 *
 */

#include <room/storage.h>
#include <room/ventures.h>

// items the shop _must_ have
static mapping permanent_goods;

// the filters of what the shop buys and refuses (room/ventures.h); with no
// buy filters the shop buys everything it does not refuse
mixed * shop_buys;
mixed * shop_refuses;

// temporary vault object
static object vault;

// prototypes
// backwards compatibility
int add_thing(string file, int amount);
int add_permanent_goods(string file, int amount);
mapping query_permanent_goods(){ return permanent_goods; }

void create() 
{
  permanent_goods = ([ ]);
  shop_buys = ({ });
  shop_refuses = ({ });
  vault = nil;
}

/**
 * Sets what the shop buys: a list of filters (room/ventures.h), any of which
 * an item must pass. A bare string stands for a SHOP_FILTER_FUNCTION filter.
 * Empty: buys everything.
 */
void set_shop_buys(mixed * filters) { shop_buys = filters ? filters : ({ }); }
mixed * query_shop_buys() { return shop_buys; }

/**
 * Sets what the shop never buys, even when it passes a buy filter: a list of
 * filters like the ones of set_shop_buys.
 */
void set_shop_refuses(mixed * filters) { shop_refuses = filters ? filters : ({ }); }
mixed * query_shop_refuses() { return shop_refuses; }

// Whether a value of a filter key holds for the item. The value may be a list:
// any of its elements is enough.
private int meets_key(object ob, string key, mixed value)
{
  object materials;
  mixed number;
  int i;

  if (arrayp(value))
  {
    for (i = 0; i < sizeof(value); i++)
      if (meets_key(ob, key, value[i]))
        return 1;
    return 0;
  }

  switch (key)
  {
    case SHOP_FILTER_FUNCTION:
      return stringp(value) && call_other(ob, value) ? 1 : 0;
    case SHOP_FILTER_MATERIAL:
      materials = table("materials", ob);
      return materials ? materials->is_material(ob->query_material(), value) : 0;
    case SHOP_FILTER_MIN_VALUE:
      number = ob->query_value();
      return intp(number) && intp(value) && number >= value;
    case SHOP_FILTER_MAX_VALUE:
      number = ob->query_value();
      return intp(number) && intp(value) && number <= value;
    case SHOP_FILTER_WEAPON:
      return ob->query_weapon() &&
             (ob->query_base_weapon() == value || ob->query_weapon_family() == value);
    case SHOP_FILTER_ARMOUR:
      return ob->query_armour() &&
             (ob->query_armour_name() == value || ob->query_armour_type_name() == value);
    case SHOP_FILTER_SHIELD:
      return ob->query_shield() && ob->query_shield_name() == value;
    case SHOP_FILTER_NAME:
      return ob->id(value) ? 1 : 0;
    case SHOP_FILTER_PATH:
      return stringp(value) && strlen(file_name(ob)) >= strlen(value) &&
             file_name(ob)[0 .. strlen(value) - 1] == value;
    case SHOP_FILTER_ENCHANTED:
      number = ob->query_enchant();
      if (!intp(number))
        number = 0;
      return intp(value) && value > 0 ? number > 0 : number <= 0;
  }

  // a key the shop does not know never lets an item through
  return 0;
}

// Whether the item passes one filter: every key of it holds.
private int passes(object ob, mixed filter)
{
  string * keys;
  int i;

  if (stringp(filter))
    return meets_key(ob, SHOP_FILTER_FUNCTION, filter);

  if (!mappingp(filter))
    return 0;

  keys = map_indices(filter);
  for (i = 0; i < sizeof(keys); i++)
    if (!meets_key(ob, keys[i], filter[keys[i]]))
      return 0;

  return 1;
}

/**
 * Whether the shop buys the item: it passes none of the refuse filters, and
 * any of the buy filters when there are some; with none, anything but remains. A shop can override it with a
 * filter of its own.
 */
int check_sell(object ob)
{
  int i;

  if (!ob)
    return 0;

  for (i = 0; i < sizeof(shop_refuses); i++)
    if (passes(ob, shop_refuses[i]))
      return 0;

  // remains (corpses, body parts) are bought only by a shop whose buy filters
  // ask for them
  if (!sizeof(shop_buys))
    return !ob->query_remains();

  for (i = 0; i < sizeof(shop_buys); i++)
    if (passes(ob, shop_buys[i]))
      return 1;

  return 0;
}

// backwards compatibility
int add_thing(string file, int amount) { return add_permanent_goods(file, amount); }

//  with the new shop system, the items bought and sold are _always_ saved, so
//  we need a way to restock some basic objects if we want them to always be
//  available
int add_permanent_goods(string file, int amount)
{
  object ob;
  ob = load_object(file);
  
  if (!ob)
  {
    debug("shops", " invalid add_permanent_goods in " + file_name(this_object()) + " : " + file + "\n");
  
    // create new issue, same message as npcs equipment
    if (package("issues"))
      package("issues")->add_issue("Cannot clone " + file, this_object());
  
    return 0;
  }
  
  permanent_goods[base_name(ob)] = amount;
}

// the vault object will normally be created when needed, every time we 
// execute any of the actions in shop-actions.c

// important!!! we need to destroy the object after we finish doing whatever
// we are doing, because while there is a vault obj in a shop, other
// actions are blocked

object query_vault_ob() { return vault; }

object create_vault()
{
  if (vault)
    return vault;

  // has already a vault in the inventory
  if (this_object()->query_property(VAULT_USE_PROP)) 
    return nil;

  vault = clone_object(VAULT_FILES_PATH + "vault-obj.c");
  vault->move(this_object());
  vault->set_save_file(this_object()->query_save_file_name());

  return vault;
}

void destroy_vault()
{
  if (vault)
    vault->dest_me();
}

void dest_me()
{
  if (vault)
    vault->dest_me();
}

// ************************************************************
//  start of ventures handler related functions
//  
//  important!: functions in here require create_vault had been
//  called before using them, and destroy_vault after
// ************************************************************

// called only from the venture handlers
int load_objects_from_handler(object * obs)
{
  int i; 

  if (!sizeof(obs)) 
    return 0;

  debug("shops", base_name(this_object()) + " : " + sizeof(obs) + " new items\n");

  if (!vault)
  {
    for (i = 0; i < sizeof(obs); i++)
      if (obs[i])
        obs[i]->dest_me();
    return 0;
  }

  // shop inventory object
  vault = create_vault();

  for (i = 0; i < sizeof(obs); i++)
  {
    // Extra check for security!!!!!!
    // By some problem when checking the content of the shops from the shop_handler, 
    // sometimes the shop reports that it does not have an object when it DOES have it.
    // We check again here in case that error has occurred.
    // if (sizeof(find_match(obs[i]->query_main_plural(), vault)) >= permanent_goods[base_name(obs[i])])
    // {
    //   tell_object(find_living("folken"), "(SHOP) Pillado error de objetos de mas!!!!!\n");
    //     obs[i]->dest_me();
    //     continue;
    // }
      
    if (obs[i])
      obs[i]->move(vault);
  }

  return 1;
}

/**
 * How many goods of a file the shop holds. Goods are counted by their file:
 * a name or a plural may match one item only, or items of other files.
 *
 * @param file the file of the goods, as a base name
 * @return how many there are, or MAX_AMOUNT_OF_THINGS while the vault is busy
 */
int query_how_many_in_inventory(string file)
{
  if (!vault)
  {
    // We do not return zero, this function is called from the ventures handler to repopulate the list
    // of objects for sale, if we return zero it will try to clone new objects
    return MAX_AMOUNT_OF_THINGS;
  }

  // shop inventory object
  vault = create_vault();

  return vault->count_goods(file);
}

// remove non permanent_goods
// will be called every once in a while from the ventures handler, 
// although we can call it by our own if we want
void reset_stock()
{
  object * obs;
  int i, j;
  string * permanents;
  string name;
  int found;

  found = 0;
    
  if (!vault)
    return;

  // shop inventory object
  vault = create_vault();

  obs = all_inventory(vault);
  
  permanents = keys(permanent_goods);
  
  for (i = 0; i < sizeof(obs); i++)
  {
    name = base_name(obs[i]);
    
    // non basic obs stay in the shop
    if (member_array("baseobs", explode(name, "/")) == -1)
      continue;
    
    found = 0;

    // test if our item is a permanent_good
    for (j = 0; j < sizeof(permanents); j++)
    {
      if (base_name(load_object(permanents[j])) == name)
      {
        found = 1;
        break;
      }
    }
    
    if (found)
      continue;
    
    debug("shops", base_name(this_object()) + " : reset_stock, removing " + 
      base_name(obs[i]) + "\n");
      
    // here, obs[i] is a basic object and not a permanent_good... 
    // we can remove it
    obs[i]->dest_me();    
  }
}

// ************************************************************
//  end of ventures handler related functions
// ************************************************************

// Autoload contract — only used by the location component shop.
mapping query_auto_load_attributes()
{
  return ([
    "shop_permanent_goods" : permanent_goods,
    "shop_buys" : shop_buys,
    "shop_refuses" : shop_refuses,
  ]);
}

void init_auto_load_attributes(mapping args)
{
  if (!undefinedp(args["shop_permanent_goods"]))
    permanent_goods = args["shop_permanent_goods"];

  if (!undefinedp(args["shop_buys"]))
    shop_buys = args["shop_buys"];
  if (!undefinedp(args["shop_refuses"]))
    shop_refuses = args["shop_refuses"];
}

mixed * stats()
{
  return ({
    ({ "Permanent Goods", permanent_goods }),
    ({ "Buys", shop_buys }),
    ({ "Refuses", shop_refuses }),
  });
}