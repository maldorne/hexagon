
#include <files/log.h>
#include <mud/secure.h>

// Code by Aragorn, who likes his log files...

static nomask void log_file( string file, string text )
{
  string logfile;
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

  // rename_file never overwrites, so the previous .old goes first
  if ( file_size( logfile ) > MAX_LOG_SIZE )
  {
    if ( file_size( logfile + ".old" ) >= 0 )
      remove_file( logfile + ".old" );
    rename( logfile, logfile + ".old" );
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
