
#define _LANG_CALENDAR_BIRTHDAY_STRING month(month-1)+" the "+ordinal(day)

// Composition of a year name. References `num`, `gender` and `year`
// (a mixed * with POS_YEAR_NAME / POS_YEAR_ADJECTIVE indices) from
// the caller, which is calendar.c::query_year_name(). English drops
// the gender distinction; the adjective goes before the noun.
#define _LANG_CALENDAR_YEAR_STRING \
  "" + num + ", the year of the " + \
  year[POS_YEAR_ADJECTIVE] + " " + year[POS_YEAR_NAME]

// weather

#define _LANG_WEATHER_MONTHS ({ "january", "february", "march", "april", \
                                "may", "june", "july", "august", \
                                "september", "october", "november", \
                                "december" })

#define _LANG_WEATHER_SEASONS ({ "winter", "spring", "summer", "autumn" })

#define _LANG_WEATHER_DAYNIGHT ({ "day", "night" })

#define _LANG_WEATHER_MOON_PHASES ({ \
  "full", "waning three quarters", "waning half", \
  "waning crescent", "waning crescent", "new", "waxing crescent", \
  "waxing crescent", "waxing half", "waxing three quarters" })

// Single moon name for the shared base handler. Per-game subclasses
// with multiple / coloured moons override moon_string() outright.
#define _LANG_WEATHER_MOON_NAME "moon"

// The weather controller object, as whoever examines it sees it
#define _LANG_WEATHER_NO_CLONING "This object cannot be cloned.\n"
#define _LANG_WEATHER_OB_NAME    "weather"
#define _LANG_WEATHER_OB_SHORT   "Extraordinary weather controller"
#define _LANG_WEATHER_OB_LONG    "This is the extraordinary weather controller!\n"
#define _LANG_WEATHER_OB_ALIAS   "controller"

// Full "The moon is <phase>" sentence. References `phase` from the caller.
// "The" already handles sentence-start capitalisation.
#define _LANG_WEATHER_MOON_STRING \
  "The %^BOLD%^" + _LANG_WEATHER_MOON_NAME + "%^RESET%^ is " + phase + ".\n"

#define _LANG_WEATHER_TEMP_SCORCHING  "scorching heat"
#define _LANG_WEATHER_TEMP_VERY_HOT   "much heat"
#define _LANG_WEATHER_TEMP_HOT        "a hot climate"
#define _LANG_WEATHER_TEMP_WARM       "a warm climate"
#define _LANG_WEATHER_TEMP_PLEASANT   "a pleasant temperature"
#define _LANG_WEATHER_TEMP_COOL       "a cool climate"
#define _LANG_WEATHER_TEMP_COLD       "cold"
#define _LANG_WEATHER_TEMP_VERY_COLD  "much cold"
#define _LANG_WEATHER_TEMP_POLAR      "polar cold"

#define _LANG_WEATHER_WIND_STRONG      "a strong wind"
#define _LANG_WEATHER_WIND_VERY_STRONG "a very strong wind"
#define _LANG_WEATHER_WIND_BLIZZARD    "a blizzard"
#define _LANG_WEATHER_WIND_HURRICANE   "a hurricane"

#define _LANG_WEATHER_RAIN_LIGHT   "light rain"
#define _LANG_WEATHER_RAIN_NORMAL  "rain"
#define _LANG_WEATHER_RAIN_STORM         ({ "a storm", "hail", "snow" })
#define _LANG_WEATHER_RAIN_STRONG_STORM  ({ "a strong storm", "heavy hail", \
                                            "a heavy snowfall" })
#define _LANG_WEATHER_RAIN_HEAVY_STORM   ({ "a very strong storm", "very heavy hail", \
                                            "a very dense snowfall" })

#define _LANG_WEATHER_STRING_OF   " of "
#define _LANG_WEATHER_STRING_WITH " with "
#define _LANG_WEATHER_STRING_SEP  ", "
#define _LANG_WEATHER_STRING_AND  " and "
#define _LANG_WEATHER_STRING_END  ".\n"

#define _LANG_WEATHER_DATE_STRING \
  "It is " + number_as_string(data[0]) + " o'clock" + \
  " on " + capitalize(handler("calendar", this_object())->query_week_day_string(0, this_object())) + \
  " " + (day_of_month + 1) + " of " + \
  capitalize(month_string()) + \
  ", year " + handler("calendar")->query_year_name(data[4])

// postal

#define _LANG_POSTAL_NEW_MAIL "A letter from " + capitalize(from) + \
  " has arrived for you: " + subject + ".\n"

// weapons

#define _LANG_WEAPONS_SLASH_MSG_ME "You cut"
#define _LANG_WEAPONS_SLASH_MSG_HIM " cuts you"
#define _LANG_WEAPONS_SLASH_MSG_ENV " cuts"
#define _LANG_WEAPONS_PIERCE_MSG_ME "You pierce"
#define _LANG_WEAPONS_PIERCE_MSG_HIM " pierces you"
#define _LANG_WEAPONS_PIERCE_MSG_ENV " pierces"
#define _LANG_WEAPONS_BLUNT_MSG_ME "You blunt"
#define _LANG_WEAPONS_BLUNT_MSG_HIM " blunts you"
#define _LANG_WEAPONS_BLUNT_MSG_ENV " blunts"
#define _LANG_WEAPONS_FIRE_MSG_ME "You burn"
#define _LANG_WEAPONS_FIRE_MSG_HIM " burns you"
#define _LANG_WEAPONS_FIRE_MSG_ENV " burns"
#define _LANG_WEAPONS_COLD_MSG_ME "You freeze"
#define _LANG_WEAPONS_COLD_MSG_HIM " freezes you"
#define _LANG_WEAPONS_COLD_MSG_ENV " freezes"
#define _LANG_WEAPONS_ELEMENTAL_MSG_ME "You harm"
#define _LANG_WEAPONS_ELEMENTAL_MSG_HIM " harms you"
#define _LANG_WEAPONS_ELEMENTAL_MSG_ENV " harms"

// extra elemental damage a weapon adds to a hit (element is the name of the element)
// Elemental damage of a weapon, one line per hit. The weapon is named by its short:
// "Your <short>" for its owner, "<owner>'s <short>" for the rest.
// One entry per element, in the order of DAMAGE_ELEMENTAL_TYPES: the text for the others
// and the text for the defender. The tokens are the ones weapons can use in
// their own messages: $weapon$, $attacker$ and $defender$.
#define _LANG_WEAPONS_EXTRA_DAMAGE_WEAPON_ME "Your "+weapon->query_short()
#define _LANG_WEAPONS_EXTRA_DAMAGE_WEAPON_OTHER attacker->query_cap_name()+"'s "+weapon->query_short()
#define _LANG_WEAPONS_EXTRA_DAMAGE_VERBS ({ \
  ({ "corrodes $defender$", "corrodes you" }), \
  ({ "lashes $defender$ with a gust of wind", "lashes you with a gust of wind" }), \
  ({ "shocks $defender$ with a discharge", "shocks you with a discharge" }), \
  ({ "freezes $defender$", "freezes you" }), \
  ({ "strikes $defender$ with its magic", "strikes you with its magic" }), \
  ({ "wounds the mind of $defender$", "wounds your mind" }), \
  ({ "looses a rain of missiles on $defender$", "looses a rain of missiles on you" }), \
  ({ "poisons $defender$", "poisons you" }), \
  ({ "punishes $defender$ with the force of law", "punishes you with the force of law" }), \
  ({ "batters $defender$ with a surge of water", "batters you with a surge of water" }), \
  ({ "sears $defender$ with holy light", "sears you with holy light" }), \
  ({ "infects $defender$", "infects you" }), \
  ({ "burns $defender$", "burns you" }), \
  ({ "corrupts $defender$ with its malice", "corrupts you with its malice" }), \
  ({ "drains the life of $defender$", "drains your life" }), \
  ({ "crushes $defender$ with the weight of stone", "crushes you with the weight of stone" }), \
  ({ "rends $defender$ with chaos", "rends you with chaos" }), })

// what detect magic reads in a weapon. One entry for each element, in the order of
// DAMAGE_ELEMENTAL_TYPES: what the extra damage does with every blow that lands.
#define _LANG_WEAPONS_EXTRA_DAMAGE_DETECT ({ \
  "Corrodes whoever it hits with acid", \
  "Lashes whoever it hits with gusts of wind", \
  "Shocks whoever it hits with electric discharges", \
  "Freezes whoever it hits", \
  "Strikes whoever it hits with magical energy", \
  "Wounds the mind of whoever it hits", \
  "Looses magical missiles on whoever it hits", \
  "Poisons whoever it hits", \
  "Punishes whoever it hits with the force of law", \
  "Batters whoever it hits with surges of water", \
  "Sears whoever it hits with holy light", \
  "Infects whoever it hits with disease", \
  "Burns whoever it hits with magical fire", \
  "Corrupts whoever it hits with its malice", \
  "Drains the life of whoever it hits", \
  "Crushes whoever it hits with the weight of stone", \
  "Rends whoever it hits with chaos", })
#define _LANG_WEAPONS_DETECT_DAMAGE_OF "of damage"
#define _LANG_WEAPONS_DETECT_ENCHANT_PLUS "It has an enchantment that improves its blows: +"
#define _LANG_WEAPONS_DETECT_ENCHANT_MINUS "A curse or a flaw worsens its blows: "
#define _LANG_WEAPONS_DETECT_LEVEL "It was cast by someone of level "

#define _LANG_WEAPONS_NO_EFFECT " without effect"
#define _LANG_WEAPONS_WEAKLY " weakly"
#define _LANG_WEAPONS_WITH_LITTLE_FORCE " with little force"
#define _LANG_WEAPONS_NORMAL ""
#define _LANG_WEAPONS_WITH_FORCE " with force"
#define _LANG_WEAPONS_WITH_MUCH_FORCE " with much force"
#define _LANG_WEAPONS_VIOLENTLY " violentely"
#define _LANG_WEAPONS_INCREDIBLE_FORCE " with an incredible force"
#define _LANG_WEAPONS_SUPERHUMAN_FORCE " with a superhuman force"

#define _LANG_WEAPONS_WHO_ME " "+defender->query_cap_name()
#define _LANG_WEAPONS_WHO_HIM ""
#define _LANG_WEAPONS_WHO_ENV " "+defender->query_cap_name()

#define _LANG_WEAPONS_WHERE_RELATIVE_ME " in "+defender->query_possessive()+" "+where->query_name()
#define _LANG_WEAPONS_WHERE_RELATIVE_HIM " in your "+where->query_name()
#define _LANG_WEAPONS_WHERE_RELATIVE_ENV " in "+defender->query_possessive()+" "+where->query_name()

#define _LANG_WEAPONS_WHERE_ME " "+defender->query_cap_name() + "'s " + where->query_name()
#define _LANG_WEAPONS_WHERE_HIM "r "+where->query_name()
#define _LANG_WEAPONS_WHERE_ENV " "+defender->query_cap_name() + "'s " + where->query_name()

#define _LANG_WEAPONS_LOC_ME " on "+localization
#define _LANG_WEAPONS_LOC_HIM " on "+localization
#define _LANG_WEAPONS_LOC_ENV " on "+localization

// #define _LANG_WEAPONS_NO_LOC_ME " "+defender->query_cap_name()
// #define _LANG_WEAPONS_NO_LOC_ENV " "+defender->query_cap_name()

#define _LANG_WEAPONS_SLASHING_MSG_1 ", making serious cuts"
#define _LANG_WEAPONS_SLASHING_MSG_2 ", provoking terrible bleeding"
#define _LANG_WEAPONS_SLASHING_MSG_3 ", making deep cuts"
#define _LANG_WEAPONS_SLASHING_MSG_4 ", leaving a bleeding wound"
#define _LANG_WEAPONS_SLASHING_MSG_5 ", leaving a light wound"
#define _LANG_WEAPONS_SLASHING_MSG_6 ", making only scratches"
#define _LANG_WEAPONS_SLASHING_MSG_7 ", leaving a mortal wound"
#define _LANG_WEAPONS_NON_SLASHING_MSG_1 ", leaving serious internal wounds"
#define _LANG_WEAPONS_NON_SLASHING_MSG_2 ", making a terrible wound"
#define _LANG_WEAPONS_NON_SLASHING_MSG_3 ", provoking terrible pain"
#define _LANG_WEAPONS_NON_SLASHING_MSG_4 ", provoking great pain"
#define _LANG_WEAPONS_NON_SLASHING_MSG_5 ", provoking serious pain"
#define _LANG_WEAPONS_NON_SLASHING_MSG_6 ", provoking light pain"
#define _LANG_WEAPONS_NON_SLASHING_MSG_7 ", provoking mortal wounds"

// shutdown.c

#define _LANG_SHUTDOWN_NAME "herald"
#define _LANG_SHUTDOWN_SHORT "The Herald of the Gods"
#define _LANG_SHUTDOWN_LONG "A celestial herald waiting for the Gods to tell him when a new Era will come.\n"
#define _LANG_SHUTDOWN_LONG2 "A celestial herald, of immense beauty, firmly focused on the countdown.\n"
#define _LANG_SHUTDOWN_EXTRA_LONG "The destiny of the world will be decided in "+(time_of_crash - time())+" seconds.\n"
#define _LANG_SHUTDOWN_IN_SECONDS "The destiny of the world will be decided in "+time_to_crash+" seconds."
#define _LANG_SHUTDOWN_IN_MINUTES "The destiny of the world will be decided in "+time_to_crash+" minutes."
#define _LANG_SHUTDOWN_IN_ONE_MINUTE "The destiny of the world will be decided in 1 minute."
#define _LANG_SHUTDOWN_WRONG_PARAM "Wrong argument.\n"
#define _LANG_SHUTDOWN_ALREADY "The shutdown was already scheduled, within "+(time_of_crash - time())+" seconds.\n"
#define _LANG_SHUTDOWN_ACCEPT "Shutdown scheduled, within "+(time_of_crash - time())+" seconds.\n"
#define _LANG_SHUTDOWN_MUD_CLOSING "The mud is closing!\n"
#define _LANG_SHUTDOWN_AUTO_REBOOT "The end of the world is coming...\nA new world will be " + \
    "built on its ashes...\n\n\t%^BOLD%^Within ten minutes%^RESET%^.\n"

// souls.c

#define _LANG_SOULS_HELP_HEADER "These are the available emotions:\n"+ \
    "   # means it accepts arguments.\n"+ \
    "   * means it can only be used with living beings.\n"+ \
    "   + means it can be used with living beings or independently.\n\n"+ \
    "Total number of emotions: "+m_sizeof(soul_data)+".\n\n"
#define _LANG_SOULS_CANNOT_DO "You cannot do that. Write \"help <emotion>\" "+ \
            "to see the available options.\n"
#define _LANG_SOULS_BLOCKING_YOU ((string)target->query_cap_name()) + " is blocking you.\n"
#define _LANG_SOULS_STATUS_NOT_CONNECTED "I'm sorry, but '"+liv+"' is not connected.\n"
#define _LANG_SOULS_STATUS_NOT_THAT_WAY "You cannot use that emotion command that way.\n"
#define _LANG_SOULS_STATUS_CANNOT_DO "You cannot do that.\n"
#define _LANG_SOULS_STATUS_CANNOT_FIND "I cannot find '"+livfail+"'.\n"
#define _LANG_SOULS_HELP_NO_PARAMETERS "The emotion command '"+str+"' has no optional parameters.\n"
#define _LANG_SOULS_HELP_PERSON "<person>"
#define _LANG_SOULS_HELP_PARAMETER "<parameter>"
#define _LANG_SOULS_HELP_SYNTAX "Syntax of the emotion command %^BOLD%^'"+str+"'%^RESET%^:\n"
#define _LANG_SOULS_HELP_NO_LIVINGS "Without applying it to living beings:\n"
#define _LANG_SOULS_HELP_LIVINGS "Applying it to living beings:\n"
#define _LANG_SOULS_HELP_ANY_TEXT "Any text can be used as a parameter.\n"
#define _LANG_SOULS_HELP_WITHOUT_PARAMETERS "It can be used without parameters.\n"
#define _LANG_SOULS_HELP_AVAILABLE_PARAMETERS "The available parameters are: "+implode(bit,", ")+".\n"
#define _LANG_SOULS_HELP_HAS_NO_PARAMETERS "It has no parameters.\n"

// channels
//
// A channel is stored and asked for by its id, an English word. The words a
// player types are here, and so is the name the channel is shown under.
// `name` in these messages is the display name of the channel.

#define _LANG_CHANNEL_VERBS ([ \
  "emergency"  : "emergency", \
  "guild"      : "guild", \
  "clan"       : "clan", \
  "race"       : "race", \
  "adventurer" : "adventurer", \
])

#define _LANG_CHANNEL_NAMES ([ ])

#define _LANG_CHANNEL_ANY "<channel>"

#define _LANG_CHANNEL_OPENED "Ok, you open the " + name + " channel.\n"
#define _LANG_CHANNEL_CLOSED "Ok, you close the " + name + " channel.\n"
#define _LANG_CHANNEL_ALREADY_ON "The '" + name + "' channel is already on!\n"
#define _LANG_CHANNEL_ALREADY_OFF "The '" + name + "' channel is already off!\n"
#define _LANG_CHANNEL_NOT_LISTENING "You are not listening to that channel.\n"
#define _LANG_CHANNEL_DISABLED "Your channel has been disabled.\n"
#define _LANG_CHANNEL_NO_PERMISSION "You are not allowed to use the '" + name + "' channel.\n"
#define _LANG_CHANNEL_NEEDS_MESSAGE "It works better if you give it a message.\n"

#define _LANG_CHANNEL_NO_GUILD "You are not a member of any guild.\n"
#define _LANG_CHANNEL_GUILD_NO_CHANNEL "Your guild does not have that ability.\n"
#define _LANG_CHANNEL_NO_CLAN "You are not a member of any clan.\n"
#define _LANG_CHANNEL_CLAN_NO_CHANNEL "Your clan does not have that ability.\n"
#define _LANG_CHANNEL_NO_RACE_GROUP "You are not a member of any racial group.\n"
#define _LANG_CHANNEL_RACE_NO_CHANNEL "Your racial group does not have that ability.\n"
#define _LANG_CHANNEL_NO_PARTY "You have to belong to a party to use this channel.\n"
#define _LANG_CHANNEL_PARTY_AUTOMATIC "You cannot open or close your party channel, it works by itself.\n"

#define _LANG_CHANNEL_HISTORY_HEADER "History of the '" + name + "' channel:\n"
#define _LANG_CHANNEL_HISTORY_EMPTY "The channel is empty.\n"
#define _LANG_CHANNEL_HISTORY_NOT_ALLOWED "Attempt to read the history of a channel you are not allowed to use.\n"
#define _LANG_CHANNEL_HELP_HEADER "Help for the '" + name + "' channel:\n"
#define _LANG_CHANNEL_WHO_HEADER "People listening to the '" + name + "' channel:"

#define _LANG_CHANNEL_HELP_MESSAGE "\t" + name + " <message> : Sends a message to everybody listening.\n"
#define _LANG_CHANNEL_HELP_HELP "\t" + name + " ?     : Shows this help message.\n"
#define _LANG_CHANNEL_HELP_HISTORY "\t" + name + " !     : Shows the last " + number_as_string(MAX_CHANNEL_HISTORY) + " messages sent to the channel.\n"
#define _LANG_CHANNEL_HELP_WHO "\t" + name + " .     : Lists who is listening to the channel.\n"

// titles

#define _LANG_TITLE_DEMO_FINISHED "Newly Arrived"
#define _LANG_TITLE_GRANTED "%^BOLD%^You have earned the title '" + text + "'.%^RESET%^ " + \
                              "Type 'title' to choose the one you wear.\n"

// quests

#define _LANG_QUEST_ACCEPTED "You take the quest: " + quest->query_title() + ".\n"
#define _LANG_QUEST_ABANDONED "You give up the quest: " + quest->query_title() + ".\n"
#define _LANG_QUEST_COMPLETED "%^BOLD%^You have finished " + quest->query_title() + ".%^RESET%^\n"
#define _LANG_QUEST_OBJECTIVE_DONE "Quest %^BOLD%^" + quest->query_title() + \
      "%^RESET%^\n  " + objectives[j][OBJ_TEXT] + ": %^BOLD%^done%^RESET%^."
#define _LANG_QUEST_OBJECTIVE_PROGRESS "Quest %^BOLD%^" + quest->query_title() + \
      "%^RESET%^\n  " + objectives[j][OBJ_TEXT] + ": " + after + " of " + \
      objectives[j][OBJ_COUNT] + "."
#define _LANG_QUEST_OBJECTIVES_MET "\n  You can hand it in now ('quests deliver')."
#define _LANG_QUEST_OBJECTIVES_UNMET "You have not met every objective of this quest yet.\n"
#define _LANG_QUEST_OBJECTIVES_MISSING "You have not met every objective of this quest yet. Still missing: " + missing + ".\n"
#define _LANG_QUEST_REFUSED_GENERIC "You do not meet the conditions to hand in this quest.\n"

// books. `page` and `pages` are the page shown and how many there are, `book`
// the title of the book and `reader` who is reading it

#define _LANG_BOOKS_FOOTER "[Page " + (page + 1) + " of " + pages + \
        ": Enter goes on, - goes back, <number> goes to a page, h help, q closes]"
#define _LANG_BOOKS_OPEN "You open the book.\n"
#define _LANG_BOOKS_OPEN_OTHERS reader->query_cap_name() + " opens a book and starts reading.\n"
#define _LANG_BOOKS_CLOSE "You close the book.\n"
#define _LANG_BOOKS_UNREADABLE "The pages of this book are blank, or too damaged to read.\n"
#define _LANG_BOOKS_NO_SUCH_PAGE "The book has no such page.\n"
#define _LANG_BOOKS_HELP_KEYS ({ "h", "help", "?" })
#define _LANG_BOOKS_HELP "While reading a book:\n" + \
        "  Enter or + : turn to the next page.\n" + \
        "  -          : go back to the previous one.\n" + \
        "  <number>   : go to that page.\n" + \
        "  h          : show this help.\n" + \
        "  q          : close the book (anything else does too).\n"
#define _LANG_BOOKS_FILED "%^BOLD%^You note this book down in your diary's encyclopedia " + \
        "('diary encyclopedia' to read it again).%^RESET%^\n"

// crimes

#define _LANG_CRIMES_SEEN_CRIMINAL "Somebody saw what you did, and the law of this place will remember it.\n"
#define _LANG_CRIMES_SEEN_VICTIM "The law of this place will know that $criminal$ is to blame.\n"

// crimes: justice

#define _LANG_CRIMES_PASSED_OUT_PROP "You are unconscious after the guards' beating.\n"
#define _LANG_CRIMES_BEATEN "The guards beat you until you lie on the ground, senseless.\n"
#define _LANG_CRIMES_BEATEN_ROOM "$who$ falls to the ground, beaten by the guards.\n"
#define _LANG_CRIMES_ARRESTED "The guards drag you to the prison.\n"
#define _LANG_CRIMES_ARRESTED_ROOM "The guards drag $who$ away.\n"
#define _LANG_CRIMES_FINED_ON_SPOT "The guards search your purse and take the fine: $amount$ coins.\n"
#define _LANG_CRIMES_LET_GO "The guards leave you lying where you fell.\n"
#define _LANG_CRIMES_RELEASED "You have served your sentence. You may leave.\n"
#define _LANG_CRIMES_BAILED "Somebody has paid your bail: you are free.\n"
#define _LANG_CRIMES_PUT_BACK "The guards take you back to your cell: you have not served your sentence yet.\n"

// crimes: capture of a beaten target

#define _LANG_CRIMES_CAPTURE_NO_LAW "The law that asked for this capture does not rule here: nobody will take $who$ away, who will come round in time, and this victory does not count.\n"
#define _LANG_CRIMES_CAPTURE_NO_CELL "The law of this place has no cell for $who$, who will come round in time, and this victory does not count.\n"
#define _LANG_CRIMES_CAPTURE_NO_GUARD "No free guard is close enough to take $who$ away. $who$ will come round and this victory does not count.\n"
#define _LANG_CRIMES_CAPTURE_COMING "A guard is coming to take charge of $who$.\n"
#define _LANG_CRIMES_CAPTURE_HELD "You are unconscious, at the guards' mercy.\n"
#define _LANG_CRIMES_CAPTURE_FAILED "The arrest of $who$ has failed.\n"
#define _LANG_CRIMES_CAPTURE_JAILED "The guards have locked $who$ up.\n"
#define _LANG_CRIMES_CAPTURE_JAILED_ROOM "The guard throws $who$ into the cell and locks it behind.\n"
#define _LANG_CRIMES_CAPTIVE_GONE "$who$ serves the sentence and leaves the cell for good.\n"

// rules (the normas of a guild or a job). `level` is the guild level a skill
// is taught from; `next`, `cost` and `have` the reader's next level, what it
// costs and the experience they have

#define _LANG_RULES_TITLE_GUILD "Rules of the guild: "
#define _LANG_RULES_TITLE_JOB "Rules of the job: "
#define _LANG_RULES_WHO_HEADER "%^BOLD%^Who may join%^RESET%^\n"
#define _LANG_RULES_RACES "  Races: "
#define _LANG_RULES_CLASSES "  Classes: "
#define _LANG_RULES_ANY "any"
#define _LANG_RULES_ALIGNMENT "  Alignment: "
#define _LANG_RULES_ALIGN_NEUTRAL "neutral"
#define _LANG_RULES_ALIGN_GOOD "good"
#define _LANG_RULES_ALIGN_EVIL "evil"
#define _LANG_RULES_ALSO "  Also: "
#define _LANG_RULES_YOU_MEET "  You meet these conditions.\n"
#define _LANG_RULES_YOU_DO_NOT_MEET "  You do not meet these conditions.\n"
#define _LANG_RULES_SKILLS_HEADER "%^BOLD%^Skills it teaches%^RESET%^\n"
#define _LANG_RULES_SKILL_FROM_LEVEL "from guild level " + level
#define _LANG_RULES_SKILL_FROM_JOB_LEVEL "from job level " + level
#define _LANG_RULES_SPELLS_HEADER "%^BOLD%^Spells it teaches (learned with «learn»)%^RESET%^\n"
#define _LANG_RULES_RELATED_SKILLS_HEADER "%^BOLD%^Skills tied to the guild (learned elsewhere)%^RESET%^\n"
#define _LANG_RULES_RELATED_SPELLS_HEADER "%^BOLD%^Spells tied to the guild (learned elsewhere)%^RESET%^\n"
#define _LANG_RULES_RELATED_JOB_SKILLS_HEADER "%^BOLD%^Skills tied to the job (learned elsewhere)%^RESET%^\n"
#define _LANG_RULES_RELATED_JOB_SPELLS_HEADER "%^BOLD%^Spells tied to the job (learned elsewhere)%^RESET%^\n"
#define _LANG_RULES_LEVEL_HEADER "%^BOLD%^Your next level%^RESET%^\n"
#define _LANG_RULES_NOT_MEMBER_GUILD "  You are not a member of this guild.\n"
#define _LANG_RULES_NOT_MEMBER_JOB "  This is not your job.\n"
#define _LANG_RULES_MAX_LEVEL "  You have already reached the highest level.\n"
#define _LANG_RULES_GUILD_COST "  To advance to level " + next + " you need " + \
        cost + " experience points (you have " + have + ") and " + price_text + ".\n"
#define _LANG_RULES_JOB_NEXT "  You hold level " + have + " of this job. Each level is " + \
        "gained with a quest of the job.\n"
#define _LANG_RULES_JOB_KIND_NAMES ([ "gathering": "gathering", "crafting": "crafting", \
        "service": "service" ])
#define _LANG_RULES_JOB_KIND(kind, top) "A " + _LANG_RULES_JOB_KIND_NAMES[kind] + \
        " job, with " + top + (top == 1 ? " level" : " levels") + \
        ". One job of each kind may be held: gathering, crafting and service.\n"
#define _LANG_RULES_CAPS_HEADER "%^BOLD%^How far use improves them%^RESET%^\n"
#define _LANG_RULES_CAP_AT_LEVEL(level, cap) "level " + level + ": " + cap + "%"
#define _LANG_RULES_NO_BOOK "There are no more written rules.\n"

// race-groups.c
#define _LANG_RACE_GROUPS_NOT_MEMBER "You do not belong to any group.\n"
#define _LANG_RACE_GROUPS_NO_RIGHT "Your rank does not let you do that.\n"
#define _LANG_RACE_GROUPS_NOT_ON_ROSTER "%s does not belong to any group.\n"
#define _LANG_RACE_GROUPS_NOT_SAME_GROUP "%s is not of your group.\n"
#define _LANG_RACE_GROUPS_CANNOT_TOUCH "%s holds a rank as high as yours, or higher.\n"
#define _LANG_RACE_GROUPS_NO_SUCH_RANK "The group has no rank called '%s'.\n"
#define _LANG_RACE_GROUPS_NO_SUCH_GROUP "There is no such group.\n"
#define _LANG_RACE_GROUPS_USE_DEMOTE "That is the lowest rank: take the rank of %s away instead.\n"
#define _LANG_RACE_GROUPS_NO_RANK "%s holds no rank.\n"
#define _LANG_RACE_GROUPS_TOP_COMPUTED "Nobody is appointed to the highest rank: it goes to whoever the group's rule says.\n"
#define _LANG_RACE_GROUPS_WRONG_GENDER "That is not open to %s.\n"
#define _LANG_RACE_GROUPS_RANK_FULL "There is no room left in that rank.\n"
#define _LANG_RACE_GROUPS_PROMOTED_ME "You are now %s of %s.\n"
#define _LANG_RACE_GROUPS_DEMOTED_ME "You no longer hold a rank in %s.\n"
#define _LANG_RACE_GROUPS_NEW_LEADER "%s is now %s of %s.\n"
#define _LANG_RACE_GROUPS_ALREADY_EXILED "%s is already cast out.\n"
#define _LANG_RACE_GROUPS_REASON_NEEDED "Say why.\n"
#define _LANG_RACE_GROUPS_NO_EXILED_GROUP "That group has nowhere to cast anybody out to.\n"
#define _LANG_RACE_GROUPS_EXILED_ME "You have been cast out of %s: %s\n"
#define _LANG_RACE_GROUPS_NOT_EXILED "%s is not cast out of any group of yours.\n"
#define _LANG_RACE_GROUPS_NOT_FROM_YOURS "%s was not cast out of your group.\n"
#define _LANG_RACE_GROUPS_READMITTED_ME "%s takes you back.\n"
#define _LANG_RACE_GROUPS_ADMITTED_ME "%s takes you in.\n"
#define _LANG_RACE_GROUPS_ALREADY_GROUP "You already belong to a group.\n"
#define _LANG_RACE_GROUPS_JOINED_ANNOUNCE "%s joins %s.\n"
#define _LANG_RACE_GROUPS_OPT_LEADS "%s leads the war"
#define _LANG_RACE_GROUPS_OPT_SPONSORED "sponsored by %s"
#define _LANG_RACE_GROUPS_NOT_ONLINE "%s is not here.\n"
#define _LANG_RACE_GROUPS_TARGET_HAS_GROUP "%s already belongs to a group.\n"
#define _LANG_RACE_GROUPS_WRONG_RACE "%s could not belong to your group.\n"
#define _LANG_RACE_GROUPS_NOT_SPONSORABLE "%s is past the point where a group is chosen.\n"
#define _LANG_RACE_GROUPS_SPONSORED_ME "%s vouches for you: you may take %s.\n"
#define _LANG_RACE_GROUPS_SPONSORED "You vouch for %s before %s.\n"
#define _LANG_RACE_GROUPS_NO_SPONSORSHIP "There is no sponsorship to withdraw.\n"
#define _LANG_RACE_GROUPS_WAR_LEADER "%s now leads the war.\n"
