#include <files/log.h>
#include "/packages/test/src/test.h"

#define NAME "test-log-file"
#define LOG LOG_DIR + NAME
#define ARCHIVE_DIR LOG_DIR + LOG_ARCHIVE_DIR

/**
 * The names of the archives of the test log.
 */
private string * archives()
{
  return get_dir(ARCHIVE_DIR + NAME + "-*");
}

/**
 * The text an archive starts with, as long as start.
 */
private string archive_start(string name, string start)
{
  return read_file(ARCHIVE_DIR + name, 0, strlen(start));
}

private void remove_archives()
{
  string * names;
  int i;

  names = get_dir(ARCHIVE_DIR + NAME + "-*");
  for (i = 0; i < sizeof(names); i++)
    remove_file(ARCHIVE_DIR + names[i]);
}

void do_tests()
{
  string piece, * names;
  int i, year, month, day, hour, minute;

  remove_file(LOG);
  remove_archives();

  TEST("log_file appends to /log/<name>");
    log_file(NAME, "one\n");
    log_file(NAME, "two\n");
    ASSERT(read_file(LOG) == "one\ntwo\n");
  END_TEST();

  TEST("log_file ignores an empty name, an empty text and a path with ..");
    log_file("", "x\n");
    log_file(NAME, "");
    log_file("../" + NAME, "x\n");
    ASSERT(read_file(LOG) == "one\ntwo\n");
  END_TEST();

  // grow the log past the limit with pieces a string can hold
  piece = "";
  for (i = 0; i < 1000; i++)
    piece += "0123456789012345678901234567890123456789\n";
  while (file_size(LOG) <= MAX_LOG_SIZE)
    log_file(NAME, piece);

  TEST("log_file archives a log past the size limit in old/ and starts anew");
    log_file(NAME, "fresh\n");
    ASSERT(read_file(LOG) == "fresh\n");
    names = archives();
    ASSERT(sizeof(names) == 1);
    ASSERT(file_size(ARCHIVE_DIR + names[0]) > MAX_LOG_SIZE);
    ASSERT(archive_start(names[0], "one\n") == "one\n");
  END_TEST();

  TEST("the archive is named after the log and the date and time: name-YYYY-MM-DD-HHMM");
    ASSERT(sscanf(names[0], NAME + "-%d-%d-%d-%d", year, month, day, hour) == 4);
    minute = hour % 100;
    hour /= 100;
    ASSERT(strlen(names[0]) == strlen(NAME) + 16);
    ASSERT(year >= 2026 && month >= 1 && month <= 12 && day >= 1 && day <= 31);
    ASSERT(hour <= 23 && minute <= 59);
  END_TEST();

  while (file_size(LOG) <= MAX_LOG_SIZE)
    log_file(NAME, piece);

  TEST("a second archive keeps the first one");
    log_file(NAME, "again\n");
    ASSERT(read_file(LOG) == "again\n");
    names = archives();
    ASSERT(sizeof(names) == 2);
    ASSERT(archive_start(names[0], "one\n") == "one\n" ||
           archive_start(names[1], "one\n") == "one\n");
    ASSERT(archive_start(names[0], "fresh\n") == "fresh\n" ||
           archive_start(names[1], "fresh\n") == "fresh\n");
  END_TEST();

  remove_file(LOG);
  remove_archives();
}
