
#include <files/log.h>
#include "/packages/test/src/test.h"

#define NAME "test-log-file"
#define LOG LOG_DIR + NAME

void do_tests()
{
  string piece;
  int i;

  remove_file(LOG);
  remove_file(LOG + ".old");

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

  TEST("log_file moves a log past the size limit to .old and starts anew");
    log_file(NAME, "fresh\n");
    ASSERT(read_file(LOG) == "fresh\n");
    ASSERT(file_size(LOG + ".old") > MAX_LOG_SIZE);
  END_TEST();

  while (file_size(LOG) <= MAX_LOG_SIZE)
    log_file(NAME, piece);

  TEST("log_file replaces an old .old when it rotates again");
    log_file(NAME, "again\n");
    ASSERT(read_file(LOG) == "again\n");
    ASSERT(read_file(LOG + ".old", 0, 6) == "fresh\n");
  END_TEST();

  remove_file(LOG);
  remove_file(LOG + ".old");
}
