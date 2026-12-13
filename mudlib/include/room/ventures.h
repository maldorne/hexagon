// neverbot, august 2008

#define VENTURES_HANDLER "/lib/handlers/ventures.c"

// the chat globe every pub puts up
#define GLOBE_OB "/lib/obj/globe.c"

/* Hamlet, August 1995.  */

/* PAY_RATES is broken into pairs.  First number is minimum of each
   value-range.  Second is the fraction of the value that will be given.
   To better explain, 500 copper, sells for 1/2.  1500 copper sells for
   1/3.  Values inside the range can be determined by calculating the
   end-points of the line-segments described and then drawing a line and
   looking up your point.  if you don't understand, get graph paper and
   try it.  it's not as hard as it sounds.
   UPGRADE NOTICE:  Probably best to let me do it.  But if you must,
   ((PAY_RATES[i] / PAY_RATES[i+1]) < (PAY_RATES[i+2] / PAY_RATES[i+3]))
   This property must hold true for any 4 elements where i is even.
   If you don't know why, again, graph paper will make things clear.
   *sigh*, there's another rule too.  
   PAY_RATES[i+2] * ( (PAY_RATES[i+2] / PAY_RATES[i+3]) - 
                      (PAY_RATES[i] / PAY_RATES[i+1]) ) < INT_MAX
   TRUST me on this one.  It must hold true.
*/

#define PAY_RATES ({ 0, 1, 500, 2, 1500, 3, 4000, 4, 14000, 7, 40000, 10, \
                     104000, 13, 204000, 17, 336000, 21, 500000, 25, \
                     667000, 29, 825000, 33, 999000, 37, 1168500, 41, \
                     1350000, 45, 1519000, 49, 1696000, 53, 1881000, 57, \
                     2074000, 61, 2147483647, 2074000 \
                  })

// maximum price that will be paid in a shop
// 100 platinum coins... ;)
#define MAX_AMOUNT 50000

// max objects in buy/sell - to prevent over-evalling
#define MAX_OBS 8

#define CHA_AD 15
#define AVG_CHA 11

// #define GOOD_RACES ({ "elf","dwarf","halfling","half-elf" })
// #define NEUTRAL_RACES ({ "human","gnome","lizard-man" })
// #define EVIL_RACES ({ "drow","duergar","orc","half-orc","goblin"})

// absurdly high number to check results
#define MAX_AMOUNT_OF_THINGS 10000

// max file size for save file of shops
// change, you die
#define FILE_SIZE 30000

// minimum sell price in shops
#define MIN_PRICE 10

// What a shop buys (set_shop_buys) or refuses (set_shop_refuses): a list of
// filters, mappings of these keys. An item passes a filter when it meets every
// key in it, and a key holding a list when it meets any of its values.
#define SHOP_FILTER_FUNCTION    "function"     // the item answers nonzero to it
#define SHOP_FILTER_MATERIAL    "material"     // made of it or of a subtype of it
#define SHOP_FILTER_MIN_VALUE   "min_value"    // worth at least this much
#define SHOP_FILTER_MAX_VALUE   "max_value"    // worth at most this much
#define SHOP_FILTER_WEAPON      "weapon"       // base weapon or weapon family
#define SHOP_FILTER_ARMOUR      "armour"       // base armour or armour type
#define SHOP_FILTER_SHIELD      "shield"       // base shield
#define SHOP_FILTER_NAME        "name"         // answers id() to it
#define SHOP_FILTER_PATH        "path"         // its file is under this directory
#define SHOP_FILTER_ENCHANTED   "enchanted"    // 1 only enchanted, -1 never enchanted
