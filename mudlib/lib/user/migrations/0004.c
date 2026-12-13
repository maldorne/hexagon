/* ******************************************************
 *
 *  Jobs by kind
 *
 *  The one job a player held, and the history of the
 *   jobs they had, move to the jobs by kind at level 1.
 *   Each job joined is then asked to convert its holder
 *   (convert_holder in /lib/job.c), which gives back the
 *   levels its quests already earned.
 *
 * ****************************************************** */

#include <user/migration.h>

inherit BASE_MIGRATION;

void create()
{
  ::create();
}

int update_player(object player)
{
  string * paths;
  int i;

  player->convert_legacy_job();

  paths = map_indices(player->query_jobs_joined());
  for (i = 0; i < sizeof(paths); i++)
    catch(paths[i]->convert_holder(player));

  return 1;
}
