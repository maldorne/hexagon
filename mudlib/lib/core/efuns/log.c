
#include <files/log.h>
#include <mud/secure.h>
#include <mud/time.h>

// Code by Aragorn, who likes his log files...

/**
 * A number as two digits: 7 -> "07".
 */
private string two_digits(int n)
{
  return (n < 10 ? "0" : "") + n;
}

/**
 * The position of the last '/' of a path, -1 when it has none.
 */
private int last_slash(string path)
{
  int i;

  i = strlen(path) - 1;
  while (i >= 0 && path[i] != '/')
    i--;
  return i;
}

/**
 * The directory a full log is archived in: old/ next to the log.
 */
private string log_archive_dir(string logfile)
{
  return logfile[0..last_slash(logfile)] + LOG_ARCHIVE_DIR;
}

/**
 * Where a full log goes: "<dir>/old/<name>-YYYY-MM-DD-HHMM", with the date
 * and time it is archived. A second archive in the same minute gets a -2,
 * -3... suffix.
 */
private string log_archive_name(string logfile)
{
  string archive;
  mixed * now;
  int n;

  now = localtime(time());
  archive = log_archive_dir(logfile) + logfile[last_slash(logfile) + 1..] +
            "-" + now[LT_YEAR] + "-" + two_digits(now[LT_MON] + 1) +
            "-" + two_digits(now[LT_MDAY]) + "-" + two_digits(now[LT_HOUR]) +
            two_digits(now[LT_MIN]);

  if (file_size(archive) == -1)
    return archive;

  n = 2;
  while (file_size(archive + "-" + n) != -1)
    n++;
  return archive + "-" + n;
}

static nomask void log_file( string file, string text )
{
  string logfile, archive;
  string oldeiud;

  if ( !strlen( file ) || !strlen( text ) ) 
    return; // syntax error

  if ( -1 != strsrch( file, ".." ) ) 
    return; // security error
  
  // do not append /log/ before if the file starts with /save
  // let's accept now logs will go in /save/something or in /log/something

  if ((strlen(file) >= 5) && (file[0..4] == "/save"))
    logfile = file;
  else
    logfile = LOG_DIR + file; // would 'sprintf' be much better here?

  oldeiud = geteuid();
  seteuid(ROOT);

  // a full log is archived, never deleted, and a new one begins
  if ( file_size( logfile ) > MAX_LOG_SIZE )
  {
    archive = log_archive_name( logfile );
    mkdir( log_archive_dir( logfile ) );
    rename( logfile, archive );
  }
  
  write_file( logfile, text );
  
  seteuid(oldeiud);
}

// log_attacks.c
// Logs all attacks on a player from a player. with level.
// This is used to look after playerkillers.
// Baldrick, feb '95

// void log_attack(string attacker, int att_level, string victim, int vic_level)
// {
//   log_file("attacks", "["+ctime(time(), 4)+"] " + attacker + " with level: " + att_level + " attacked " +
//          victim + " with level: " + vic_level +"\n");
// } 
