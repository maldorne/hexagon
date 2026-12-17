
// attendable.c

#define _LANG_ATT_NON_ATTENDABLE "For various reasons they cannot assist you at this time.\n"

// shop.c

#define _LANG_SHOP_SIGN_DESC "A small wooden sign.\n"
#define _LANG_SHOP_SIGN_INFO "" + \
    "Shop information:\n" + \
    "  - 'list' to see items on sale.\n" + \
    "  - 'browse <item>' to see item information (price, condition, etc).\n" + \
    "  - 'buy <item>' to buy something.\n"
#define _LANG_SHOP_SIGN_INFO_SELL "" + \
    "  - 'value <item>' to know how much will be paid for something you own.\n" + \
    "  - 'sell <item>' to sell something you own.   \n"
#define _LANG_SHOP_STORE_IN_USE "The storeroom is being used right now, try again in a minute.\n"
#define _LANG_SHOP_STORE_FULL "The storeroom is full, nothing more can be stored.\n"
#define _LANG_SHOP_DEFAULT_SELL_MSGS ({ "You sell $ob$ for $money$.\n", "$client$ sells $ob$.\n" })
#define _LANG_SHOP_DEFAULT_BUY_MSGS ({ "You buy $ob$ for $money$.\n", "$client$ buys $ob$.\n" })
#define _LANG_SHOP_DEFAULT_VALUE_MSG "$ob$ is valued in $money$.\n"
#define _LANG_SHOP_DEFAULT_BROWSE_MSG "$ob$ costs $money$, description:\n$extra$"
#define _LANG_SHOP_NOTHING_TO_VERB "Nothing to " + query_verb() + ".\n"
#define _LANG_SHOP_NOT_FOUND "" + capitalize(str) + " not found.\n"

#define _LANG_SHOP_VERBS_LIST ({ "list" })
#define _LANG_SHOP_LIST_SUMMARY "We have " + query_num(sizeof(all), 20) + " item"+(sizeof(all)==1?"":"s")+" available:\n\n"
#define _LANG_SHOP_LIST_JUST_ONE "Just one " + name_list[i] 
#define _LANG_SHOP_LIST_LOTS "A great selection of " + (string)list[name_list[i]][1]->query_plural()
#define _LANG_SHOP_LIST_EMPTY "The store is empty right now.\n"
#define _LANG_SHOP_CLOSED_ONLY_LOOK "You can see what there is, but to buy or sell you will have to come back when somebody serves.\n"

#define _LANG_SHOP_VERBS_SELL ({ "sell" })
#define _LANG_SHOP_ONLY_SELL "This shop does not buy items.\n"
#define _LANG_SHOP_SELL_SYNTAX "Syntax: sell <items>\n"
#define _LANG_SHOP_NOT_THIS_TYPE "This shop does not buy this kind of items.\n"
#define _LANG_SHOP_SELL_NOT_MORE "It seems they already have enough " + obs[0]->query_plural() + ".\n"
#define _LANG_SHOP_SELL_TOO_MANY "You cannot sell all of that at the same time.\n"
#define _LANG_SHOP_SELL_NOT_THIS_TYPE "You cannot sell your "+obs[i]->short()+", these " + \
          "kind of items cannot be sold.\n"
#define _LANG_SHOP_SELL_CANNOT_SELL "You cannot sell "+query_multiple_short(cannot)+", maybe you are using it, " + \
        "or it's something not accepted here.\n"
#define _LANG_SHOP_SELL_NOTHING "Nothing to sell.\n"

#define _LANG_SHOP_VERBS_BROWSE ({ "browse" })
#define _LANG_SHOP_BROWSE_SYNTAX "Syntax: browse <items>\n"

#define _LANG_SHOP_VERBS_VALUE ({ "value" })
#define _LANG_SHOP_VALUE_SYNTAX "Syntax: value <items>\n"

#define _LANG_SHOP_VERBS_BUY ({ "buy" })
#define _LANG_SHOP_BUY_SYNTAX "Syntax: buy <items>\n"
#define _LANG_SHOP_BUY_TOO_MANY "You cannot buy all of that at the same time.\n"
#define _LANG_SHOP_BUY_CANNOT_MOVE "You cannot get " + query_multiple_short(cannot) + ".\n"
#define _LANG_SHOP_BUY_TOO_EXPENSIVE capitalize(query_multiple_short(too_much)) + " is too expensive.\n"
#define _LANG_SHOP_BUY_NOTHING "Nothing to buy.\n"

#define _LANG_SHOP_VERBS_LOGS ({ "logs" })
#define _LANG_SHOP_LOGS_SYNTAX "Syntax: logs\n"
#define _LANG_SHOP_LOGS_EMPTY "The activity log is empty.\n"
#define _LANG_SHOP_LOGS_NO_PERMISSION "You do not have permission to see the activity log.\n"

// pub.c

#define _LANG_PUB_SIGN_NAME "menu"
#define _LANG_PUB_SIGN_ALIASES ({ "menu" })
#define _LANG_PUB_SIGN_DESC "A small piece of paper.\n"
#define _LANG_PUB_BUY_CMDS ({ "buy" })
#define _LANG_PUB_MENU_FOODS "Food"
#define _LANG_PUB_MENU_DRINKS "Soft drinks"
#define _LANG_PUB_MENU_ALCOHOL "Alcoholic beverages"
#define _LANG_PUB_MENU_INSTRUCTIONS "Use 'buy' to ask for what you want.\n"
#define _LANG_PUB_BUY_WHAT capitalize(query_verb()) + " what?\n"
#define _LANG_PUB_BUY_SYNTAX query_verb() + " <something> [for <player>]"
#define _LANG_PUB_BUY_PREPOSITION "for"
#define _LANG_BUY_FOR_NOT_HERE "That person does not seem to be here.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_ME forwho->query_cap_name() + " rejects your offer.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_THEIR this_player()->query_cap_name() + " invites you, but you reject the offer.\n"
#define _LANG_PUB_BUY_FOR_REJECT_MSG_ENV this_player()->query_cap_name()+" invites " + forwho->query_cap_name() + ", but " + forwho->query_demonstrative() + " rejects the offer.\n"
#define _LANG_PUB_BUY_ITEM_NOT_FOUND "I'm sorry, but '"+str+"' is not available.\n"
#define _LANG_PUB_BUY_CANNOT_AFFORD "You cannot afford something so expensive.\n"
#define _LANG_PUB_BUY_FOR_MSG_ME "You buy " + str + " for " + forwho->query_cap_name() + ".\n"
#define _LANG_PUB_BUY_FOR_MSG_THEIR this_player()->query_cap_name() + " buys " + str + " for you.\n"
#define _LANG_PUB_BUY_FOR_MSG_ENV this_player()->query_cap_name() + " buys " + str " for " + forwho->query_cap_name() + ".\n"

#define _LANG_PUB_DEFAULT_DRINK_MESS_ME "You drink a glass of " + name
#define _LANG_PUB_DEFAULT_DRINK_MESS_OTHERS "drinks a glass of " + name
#define _LANG_PUB_DEFAULT_FOOD_MESS_ME "You eat a full plate of " + name
#define _LANG_PUB_DEFAULT_FOOD_MESS_OTHERS "eats a full plate of " + name
#define _LANG_PUB_DEFAULT_MENU_HEADER "On the menu there is:"

// post office

#define _LANG_POST_OFFICE_MAIL_CMDS ({ "mail" })
#define _LANG_POST_OFFICE_NO_GUESTS "Guests have no mailbox.\n"
#define _LANG_POST_OFFICE_BUSY "Finish what you are doing first.\n"
#define _LANG_POST_OFFICE_SIGN_NAME "sign"
#define _LANG_POST_OFFICE_SIGN_ALIASES ({ "post office sign" })
#define _LANG_POST_OFFICE_SIGN_DESC "A metal sign nailed next to the counter.\n"
#define _LANG_POST_OFFICE_SIGN_TEXT "Post office\n\n" + \
  "mail               open your mailbox\n" + \
  "mail <names>       write a letter\n\n" + \
  "More in 'help mail'. A note on a board is\n" + \
  "answered by letter with 'mudmail <number>'."

// treasury-actions.c

#define _LANG_TREASURY_SIGN_LONG "A sign by the coffers says how the treasury is used.\n"
#define _LANG_TREASURY_SIGN_ALIASES ({ "plaque" })
#define _LANG_TREASURY_SIGN_TITLE "Treasury"
#define _LANG_TREASURY_SIGN_TEXT "" + \
        "  deposit         put coins in the coffers\n" + \
        "  withdraw        take coins out (treasurers)\n" + \
        "  balance         how much is in the coffers (treasurers)\n" + \
        "  treasurers      who keeps the accounts\n" + \
        "  transactions    the last movements (administrators)\n" + \
        "  appoint <name>  name or remove a treasurer (administrators)\n" + \
        "  clear           empty the list of movements (administrators)\n\n" + \
        "Coins are given like this: deposit 10 gold coins."
#define _LANG_TREASURY_VERBS_DEPOSIT ({ "deposit" })
#define _LANG_TREASURY_VERBS_WITHDRAW ({ "withdraw" })
#define _LANG_TREASURY_VERBS_BALANCE ({ "balance", "funds" })
#define _LANG_TREASURY_VERBS_TREASURERS ({ "treasurers", "tes" })
#define _LANG_TREASURY_VERBS_MOVEMENTS ({ "transactions", "transaction", "tran", "log", "logs" })
#define _LANG_TREASURY_VERBS_ADD_TREASURER ({ "appoint" })
#define _LANG_TREASURY_VERBS_ADD_ADMIN ({ "administrator", "admin" })
#define _LANG_TREASURY_VERBS_CLEAR ({ "clear" })
#define _LANG_TREASURY_VERBS_PLUNDER ({ "plunder" })
#define _LANG_TREASURY_COIN_FORMATS ({ "%d %s coins", "%d %s coin", "%d %s" })
#define _LANG_TREASURY_LOG_AT " on "
#define _LANG_TREASURY_SYNTAX_COINS "Syntax: " + query_verb() + " <amount> <type> coins\n"
#define _LANG_TREASURY_NOT_LEGAL_TENDER "Those coins are not legal tender in the Realms.\n"
#define _LANG_TREASURY_NOT_ENOUGH_COINS "You do not carry that many coins.\n"
#define _LANG_TREASURY_LOG_DEPOSIT who->query_cap_name() + " deposited " + coins_text(coins[2])
#define _LANG_TREASURY_DEPOSITED "You deposit " + coins_text(coins[2]) + " in the treasury.\n"
#define _LANG_TREASURY_DEPOSITED_OTHERS who->query_cap_name() + " deposits some money in the treasury.\n"
#define _LANG_TREASURY_WITHDRAW_NOT_KEEPER "Only treasurers and administrators may take money out of the coffers.\n"
#define _LANG_TREASURY_WITHDRAW_ZERO "Very well, if you only want 0 you already have it.\n"
#define _LANG_TREASURY_NOT_ENOUGH_MONEY "There is not enough money in the treasury.\n"
#define _LANG_TREASURY_LOG_WITHDRAW who->query_cap_name() + " withdrew " + coins_text(coins[2])
#define _LANG_TREASURY_WITHDRAWN "You take " + coins_text(coins[2]) + " out of the treasury.\n"
#define _LANG_TREASURY_WITHDRAWN_OTHERS who->query_cap_name() + " takes some money out of the treasury.\n"
#define _LANG_TREASURY_BALANCE_NOT_KEEPER "Only treasurers and administrators may estimate the balance.\n"
#define _LANG_TREASURY_EMPTY "The coffers of the treasury are empty.\n"
#define _LANG_TREASURY_BALANCE "There is " + coins_text(coppers) + " in the treasury.\n"
#define _LANG_TREASURY_TREASURERS_HEADER "The treasurers of this treasury are:\n" + \
        "------------------------------------\n"
#define _LANG_TREASURY_ADMINS_HEADER "\nThe administrators of this treasury are:\n" + \
        "------------------------------------------\n"
#define _LANG_TREASURY_MOVEMENTS_NOT_ALLOWED "You are not allowed to see the transactions.\n"
#define _LANG_TREASURY_MOVEMENTS_NONE "There is no record of actions in the treasury.\n"
#define _LANG_TREASURY_TREASURER_SYNTAX "Syntax: " + query_verb() + " <name>\n\n" + \
        "Note: If <name> is already a treasurer, they will be removed from the list. " + \
        "Only administrators may use this command.\n"
#define _LANG_TREASURY_NOT_ONLINE "Nobody with that name is connected right now.\n"
#define _LANG_TREASURY_LOG_TREASURER_ADDED "TREASURER: " + who->query_cap_name() + " added " + \
        capitalize(name) + " as treasurer"
#define _LANG_TREASURY_TREASURER_ADDED capitalize(name) + " has been added as treasurer.\n"
#define _LANG_TREASURY_LOG_TREASURER_REMOVED "TREASURER: " + who->query_cap_name() + " removed " + \
        capitalize(name) + " as treasurer"
#define _LANG_TREASURY_TREASURER_REMOVED capitalize(name) + " has been removed as treasurer.\n"
#define _LANG_TREASURY_ADMIN_NOT_CODER "Only immortals may add or remove administrators.\n"
#define _LANG_TREASURY_ADMIN_NOT_ONLINE capitalize(name) + " has to be connected to be " + \
        "made an administrator.\n"
#define _LANG_TREASURY_LOG_ADMIN_ADDED "ADMINISTRATOR: " + who->query_cap_name() + " added " + \
        capitalize(name) + " as administrator"
#define _LANG_TREASURY_ADMIN_ADDED capitalize(name) + " is now an administrator of the treasury.\n"
#define _LANG_TREASURY_ADMIN_ADDED_TARGET "You are an administrator of this treasury.\n"
#define _LANG_TREASURY_LOG_ADMIN_REMOVED "ADMINISTRATOR: " + who->query_cap_name() + " removed " + \
        capitalize(name) + " as administrator"
#define _LANG_TREASURY_ADMIN_REMOVED capitalize(name) + " has been removed as administrator.\n"
#define _LANG_TREASURY_CLEAR_NOT_ADMIN "Only the administrators of the treasury may clear the transactions.\n"
#define _LANG_TREASURY_CLEARING "Clearing the record of transactions...\n"
#define _LANG_TREASURY_NO_PLUNDER "This treasury cannot be plundered.\n"
