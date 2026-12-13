
// Player sheet migrations: numbered files in MIGRATIONS_PATH (0001.c, 0002.c...).
// On login every migration with a number above the player's last_migration is
// applied in order; the highest number found is the current sheet version.

#define MIGRATIONS_PATH "/lib/user/migrations/"
#define BASE_MIGRATION MIGRATIONS_PATH + "base-migration"

#define LOG_MIGRATIONS "migrations"
