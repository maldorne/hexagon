// Converted to the new command handler system by Morgoth 1/Mar/95
// - cleaned the code a bit :)
// - fixed 'money carried' to show the right amount
// - changed it to use query_al instead of query_alignment, was
//   showing wrong values.
// - Moved back to FR, added the FR'ish stuff to this one.

// Radix added Group name, Jan 1996
// Radix added Race group name, Apr 1996
// Radix removed the spell and command lists, July 1996

// new sheet for CcMud, neverbot 6/03
// new class system added (generic guild), neverbot Jun'03
// new job and deity system added, neverbot Mar'03
// sheet modified for RL-Devel by neverbot Jul'01

// Perception added, neverbot 03/05
// Willpower, neverbot 08/09
// Removed alignment, neverbot 01/2013

#include <mud/cmd.h>
#include <mud/config.h>
#include <living/food.h>
#include <translations/armour.h>
#include <translations/combat.h>
#include <translations/stats.h>
#include <language.h>

inherit CMD_BASE;

#define LOG_SHEET "sheet"

void setup()
{
  set_aliases(_LANG_CMD_SHEET_ALIAS);
  set_usage(_LANG_CMD_SHEET_SYNTAX);
  set_help(_LANG_CMD_SHEET_HELP);
}

static int cmd(string name, object me, string verb)
{
  int debug;
  int i, aux, diff_ac;
  string info;
  
  // social objects
  object guild, guild_class, 
         group, race, race_group, 
         deity, citizenship;
  string family, race_name;
  string * jobs, * job_names;
  object target;

  info = "";

  debug = me->query_coder();
  
  if (debug)
  {
    if (!strlen(name)) 
      target = me;
    else
    {
      name = me->expand_nickname(name);
      // prefer a living present in the same room, so naming somebody shows the
      // one standing here rather than the first living registered anywhere with
      // that name
      target = present(name, environment(me));
      if (!objectp(target) || !living(target))
        target = find_living(name);
      if (!objectp(target))
        target = find_player(name);
      if (!objectp(target))
        target = find_object(name);

      if (!objectp(target))
      {
        notify_fail(_LANG_CMD_SHEET_CANNOT_FIND);
        return 0;
      }

      if (target->query_player())
        log_file(LOG_SHEET, me->query_cap_name() + " looked through "+
           target->query_cap_name() + "'s sheet [" + ctime(time()) + "]\n");
    }
  }
  else 
    target = me;

  race =        load_object(target->query_race_ob());
  guild =       load_object(target->query_guild_ob());
  guild_class = load_object(target->query_class_ob());
  group =       load_object(target->query_group_ob());
  race_group =  load_object(target->query_race_group_ob());
  deity =       load_object(target->query_deity_ob());
  citizenship = load_object(target->query_city_ob());
  family = target->query_family();

  race_name = race ? race->query_sheet_name() : capitalize(_LANG_STATS_NO_RACE);

  info += sprintf("%-32s", _LANG_CMD_SHEET_BASIC_CHARACTERISTICS + ":");
  info += sprintf("%-15s %s", capitalize(_LANG_STATS_RACE) + ":", race_name);
  info += "\n";

  // to show 18/xx
  if (target->query_str() > 18 && target->query_str() < 29)
    info += sprintf("%-15s %-5s (%-+1d) %5s", capitalize(_LANG_STATS_STR) + ":",
                    target->stat_string(target->query_str()),
                    target->query_stat_bonus_to_str(), "");
  else
    info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_STR) + ":",
                    target->stat_string(target->query_str()),
                    target->query_stat_bonus_to_str(), "");
  info += sprintf("%-15s %s", capitalize(_LANG_STATS_GENDER) + ":", 
                  capitalize(target->query_gender_string()));
  info += "\n";

  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_CON) + ":",
                  target->query_con(),
                  target->query_stat_bonus_to_con(), "");
  if (!guild_class)
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_CLASS) + ":", 
                    capitalize(_LANG_STATS_NO_CLASS));
  else    
    info += sprintf("%-15s %s (%d)", capitalize(_LANG_STATS_CLASS) + ":", 
                    capitalize(guild_class->query_short()), 
                    target->query_class_level());
  info += "\n";

  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_DEX) + ":",
                  target->query_dex(),
                  target->query_stat_bonus_to_dex(), "");
  if (!guild)
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_GUILD) + ":", 
                    capitalize(_LANG_STATS_NO_GUILD));
  else    
    info += sprintf("%-15s %s (%d)", capitalize(_LANG_STATS_GUILD) + ":", 
                    capitalize(guild->query_short()), 
                    target->query_guild_level());
  info += "\n";

  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_INT) + ":",
                  target->query_int(),
                  target->query_stat_bonus_to_int(), "");
  if (!deity)
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_DEITY) + ":", 
                    capitalize(_LANG_STATS_NO_DEITY));
  else    
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_DEITY) + ":", 
                    capitalize(deity->query_short()));
  info += "\n";

  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_WIS) + ":",
                  target->query_wis(),
                  target->query_stat_bonus_to_wis(), "");
  if (!citizenship)
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_CITIZENSHIP) + ":", 
                    capitalize(_LANG_STATS_NO_CITIZENSHIP));
  else    
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_CITIZENSHIP) + ":", 
                    capitalize(citizenship->query_short()));
  info += "\n";

  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_CHA) + ":",
                  target->query_cha(),
                  target->query_stat_bonus_to_cha(), "");
  if (!group) // clan, race group, etc
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_GROUP) + ":", 
                    capitalize(_LANG_STATS_NO_GROUP));
  else    
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_GROUP) + ":", 
                    capitalize(group->query_short()));
  info += "\n";

  // new characteristic, neverbot 03/05
  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_PER) + ":",
                  target->query_per(),
                  target->query_stat_bonus_to_per(), "");
  // the house. A surname the families handler resolves, not a social object
  // with a file of its own, so it is printed straight rather than loaded
  if (!family)
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_FAMILY) + ":",
                    capitalize(_LANG_STATS_NO_FAMILY));
  else
    info += sprintf("%-15s %s", capitalize(_LANG_STATS_FAMILY) + ":", family);
  info += "\n";


  // new characteristic, neverbot 03/05
  info += sprintf("%-15s %-2s (%-+1d) %8s", capitalize(_LANG_STATS_WIL) + ":",
                  target->query_wil(),
                  target->query_stat_bonus_to_wil(), "");
  info += "\n";


  info += sprintf("%-15s ( %-3d%% ) %7s", capitalize(_LANG_STATS_WIMPY) + ":",
                  target->query_wimpy(),
                  "");
  info += sprintf("%-15s %d (%s %d)", capitalize(_LANG_STATS_ENCUMBRANCE) + ":",
                  target->query_contents_weight(),
                  _LANG_STATS_OUT_OF,
                  target->query_max_weight());
  info += "\n";

  // 16 for the label, not the 15 used above: a string wider than a left-
  // justified field is word-wrapped rather than allowed to overflow, and this
  // label reaches 16 characters in some languages, which split it in two. The
  // value field gives the character back so the second column stays put.
  info += sprintf("%-16s %-15s", capitalize(_LANG_STATS_COMBAT_MODE) + ":",
                  capitalize(target->query_pretty_combat_mode()));
  info += sprintf("%-15s %s", capitalize(_LANG_STATS_ATTITUDE) + ":",
                  capitalize(target->query_combat_role_string()));
  info += "\n";

  if (target->query_volume(D_ALCOHOL) > 50)
    info += sprintf("%-15s %-30s\n", capitalize(_LANG_STATS_INTOX) + ":",
                    capitalize(target->intox_string()));

  // every job held, gathering first, then crafting and service, on a line of
  // its own: three of them do not fit in the right column
  jobs = target->query_job_obs();
  if (!sizeof(jobs))
    info += sprintf("%-15s %s\n", capitalize(_LANG_STATS_JOBS) + ":", 
                    capitalize(_LANG_STATS_NO_JOB));
  else
  {
    job_names = ({ });
    for (i = 0; i < sizeof(jobs); i++)
      job_names += ({ capitalize((string)jobs[i]->query_short()) + " (" +
                      target->query_job_level(jobs[i]) + ")" });
    info += sprintf("%-15s %s\n", capitalize(_LANG_STATS_JOBS) + ":",
                    implode(job_names, ", "));
  }

  // the title they wear, when they wear one
  if (strlen(target->query_title()))
    info += sprintf("%-15s %s\n", capitalize(_LANG_STATS_TITLE) + ":",
                    target->query_title());

  info += "\n";

  // cheack if all ac are the same
  diff_ac = 0;
  for (i = 0; i < sizeof(AC_TYPES); i++)
  {
    for (aux = 0; aux < i; aux++)
    {
      if (target->query_total_ac(AC_TYPES[i]) != target->query_total_ac(AC_TYPES[aux]) )
      {
        diff_ac = 1;
        break;
      }
    }
  }

  if (diff_ac)
  {
    info += capitalize(_LANG_STATS_AC_AGAINST);
    for (i = 0; i < sizeof(AC_TYPES); i++)
      info += "\n - " + capitalize(table("damage-types", me)->query_damage_type_name(DAMAGE_PHYSICAL_TYPES[i])) +
        " ("+target->query_total_ac(AC_TYPES[i])+")";
    info += "\n";
  } 
  else 
    info += sprintf("%-32s %-16s\n", capitalize(_LANG_STATS_AC) + ":",
                    target->query_total_ac(AC_TYPES[0]));


  info += sprintf("%-32s %-16s\n", capitalize(_LANG_STATS_COMBAT_ABILITY) + ":",
                  target->query_total_wc());

  if (target->query_skill_malus() != 0)
  {
    info += sprintf("%-32s %-16s\n", capitalize(_LANG_STATS_SKILL_MALUS) + ":",
                    target->query_skill_malus());
  }

  // neverbot 6/03, new alignment system
  // Conditional definition 01/13
#ifdef USE_ALIGNMENT  

  info += sprintf("%-32s %s\n", capitalize(_LANG_STATS_EXT_ALIGN) + ":",
                  capitalize(target->query_real_align_string()));
  info += sprintf("%-32s %s\n", capitalize(_LANG_STATS_REAL_ALIGN) + ":",
                  capitalize(target->query_ext_align_string()));

#endif

  if ((target->query_value()/100) > 0)
  {
    info += sprintf("%-32s %d %s\n", capitalize(_LANG_STATS_MONEY) + ":",
                    target->query_value() / 100,
                    ((target->query_value()/100) == 1) ? _LANG_STATS_COIN : _LANG_STATS_COINS);
  }

  info += "\n";

  if (target->query_xp() > 0)
    info += sprintf("%-32s %d\n", capitalize(_LANG_XP_CLASS_LONG) + ":",
                    target->query_xp());

  if (target->query_max_social_points() > 0)
    info += sprintf("%-32s %3d ( %3d )\n", capitalize(_LANG_SOCIAL_POINTS_LONG) + ":",
                    target->query_social_points(),
                    target->query_max_social_points());

  info += sprintf("%-32s %3d ( %3d )\n", capitalize(_LANG_GUILD_POINTS_LONG) + ":",
                  target->query_gp(),
                  target->query_max_gp());
  info += sprintf("%-32s %3d ( %3d )\n", capitalize(_LANG_HEALTH_POINTS_LONG) + ":",
                  target->query_hp(),
                  target->query_max_hp());


  if (this_user()->query_verbose())
  {
    info += "\n";
    info += _LANG_CMD_SHEET_CAN_ALSO_USE;
  }

  // short() (not query_cap_name) so a generated citizen's sheet is titled with
  // its proper name too ("<kind> (<Name>)"); ordinary livings fall back to their
  // short, which reads the same as their name.
  info = handler("frames")->frame(info,
                                  _LANG_CMD_SHEET_NAME + ": %^BOLD%^" + target->short() + "%^RESET%^",
                                  this_user()->query_cols());

  write(info);

  // tell_object(me,"\nEscribe \"hechizos\" o \"comandos\" para ver tus conocimientos "
  //   "o habilidades.\n");
  return 1;
}
