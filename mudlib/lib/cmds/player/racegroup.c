// racegroup -- the group (clan, house, tribe) you belong to, and who leads it
//
// Shows your group, your rank and the members of the group that hold a rank,
// with those who are here marked. For an administrator the same verb also takes
// the administration subcommands of /lib/cmds/admin/racegroups.c.

#include <mud/cmd.h>
#include <living/race-groups.h>
#include <language.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(_LANG_CMD_RACEGROUP_ALIAS);
  set_usage(_LANG_CMD_RACEGROUP_SYNTAX);
  set_help(_LANG_CMD_RACEGROUP_HELP);
}

static int cmd(string str, object me, string verb)
{
  object handler_ob, grp;
  mapping member;
  string name, id, text, * holders, first;
  int i;

  if (me->query_admin() && str && strlen(str))
  {
    first = explode(str, " ")[0];

    if (member_array(first, _LANG_CMD_RACEGROUP_ADMIN_WORDS) != -1)
      return "/lib/cmds/admin/racegroups"->admin_cmd(str, me);
  }

  handler_ob = handler(RACE_GROUPS_HANDLER, me);
  name = lower_case(me->query_name());
  id = handler_ob->query_member_group(name);

  if (!strlen(id))
  {
    tell_object(me, _LANG_CMD_RACEGROUP_NONE);
    return 1;
  }

  grp = handler_ob->query_group(id);
  member = handler_ob->query_member(name);

  text = sprintf(_LANG_CMD_RACEGROUP_YOURS, grp->query_short(),
                 grp->query_rank_title(member[MEMBER_RANK], me->query_gender()));

  holders = handler_ob->query_rank_holders(id);

  if (!sizeof(holders))
    text += _LANG_CMD_RACEGROUP_NO_HOLDERS;
  else
    text += _LANG_CMD_RACEGROUP_HOLDERS;

  for (i = 0; i < sizeof(holders); i++)
  {
    member = handler_ob->query_member(holders[i]);
    text += sprintf(_LANG_CMD_RACEGROUP_HOLDER_LINE, capitalize(holders[i]),
                    grp->query_rank_title(member[MEMBER_RANK], member[MEMBER_GENDER]),
                    find_player(holders[i]) ? _LANG_CMD_RACEGROUP_HERE : "");
  }

  tell_object(me, text);
  return 1;
}
