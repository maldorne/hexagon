
#include <user/migration.h>
#include <mud/secure.h>

// Sheet version of the player: the number of the last migration applied to it;
// newer migrations are applied on login
int last_migration;  

void create()
{
  last_migration = 0; 
}

nomask int query_last_migration() { return last_migration; }
private int update_last_migration(int v) 
{ 
  last_migration = v; 
  return last_migration; 
}

/**
 * The migration files in MIGRATIONS_PATH, by number: ([ number: file ]).
 * Files whose name is not a number (the base migration) are left out.
 */
private mapping query_migration_files()
{
  mapping result;
  string * files, * pieces;
  int i, number;

  result = ([ ]);
  files = get_dir(MIGRATIONS_PATH);

  for (i = 0; i < sizeof(files); i++)
  {
    pieces = explode(files[i], ".");

    // only .c files
    if ((sizeof(pieces) != 2) || (pieces[1] != "c"))
      continue;

    if (sscanf(pieces[0], "%d", number) != 1 || number < 1)
      continue;

    result[number] = files[i];
  }

  return result;
}

/**
 * Applies to this player every migration numbered above its last_migration,
 * in order. Called from the login process only.
 *
 * @return 1 when at least one migration was applied
 */
nomask int update_player()
{
  mapping files;
  int * numbers;
  object migration;
  string error;
  int i, result, applied;

  // for safety reasons, we allow set_role only to be called from /lib/core/login
  if (!SECURE->valid_progname("/lib/core/login"))
    return 0;

  files = query_migration_files();
  // mapping indices come back sorted
  numbers = map_indices(files);

  // first connection, the character is being created: it is already current
  if (this_object()->query_level() < 1)
  {
    if (sizeof(numbers))
      update_last_migration(numbers[sizeof(numbers) - 1]);
    return 0;
  }

  applied = 0;

  for (i = 0; i < sizeof(numbers); i++)
  {
    // only newer migrations
    if (numbers[i] <= last_migration)
      continue;

    error = catch(migration = load_object(MIGRATIONS_PATH + files[numbers[i]]));

    if (error || !migration)
    {
      stderr(" *** migration error in migration file " + files[numbers[i]] + "\n");
      return applied;
    }

    if (catch(result = migration->update_player(this_object())))
    {
      stderr(" *** migration error in user " + object_name(this_object()) +
             ", file " + files[numbers[i]] + "\n");
      return applied;
    }

    if (result <= 0)
    {
      log_file(LOG_MIGRATIONS, "["+ctime(time(), 4)+"] " +
        this_object()->query_cap_name() + " failed to migrate to version " +
        numbers[i] + ". Aborted.\n");

      return applied;
    }

    update_last_migration(numbers[i]);
    applied = 1;

    log_file(LOG_MIGRATIONS, "["+ctime(time(), 4)+"] " +
      this_object()->query_cap_name() + " migrated to version " +
      numbers[i] + ".\n");
  }

  // DO NOT SAVE!! the process of loading the player has not finished yet
  if (applied)
    call_out("save_me", 10);

  return applied;
}

mixed * stats()
{
  return ({
    ({ "Sheet Version", last_migration, }),
      });
}
