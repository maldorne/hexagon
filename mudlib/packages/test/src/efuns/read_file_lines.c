
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define BIG BIG_FILE

void do_tests()
{
  string * lines;

  TEST("read_file_lines returns the lines without their newlines");
    ASSERT(EQUALS(read_file_lines(LINES_FILE), ({ "one", "two", "three", "four" })));
  END_TEST();

  TEST("read_file_lines keeps blank lines in their place");
    ASSERT(EQUALS(read_file_lines(BLANKS_FILE), ({ "", "", "third", "", "fifth" })));
    ASSERT(EQUALS(read_file_lines(NEWLINE_FILE), ({ "" })));
  END_TEST();

  TEST("read_file_lines takes a last line without a newline");
    ASSERT(EQUALS(read_file_lines(NO_NEWLINE_FILE), ({ "a", "b" })));
  END_TEST();

  TEST("read_file_lines of a missing file or a directory is nil");
    ASSERT(read_file_lines(MISSING_FILE) == nil);
    ASSERT(read_file_lines("/tmp") == nil);
  END_TEST();

  TEST("read_file_lines reads every line of a file past 64 KB");
    lines = read_file_lines(BIG);
    ASSERT(sizeof(lines) == BIG_LINES);
    ASSERT(lines[0] == big_line(1));
    ASSERT(lines[6999] == big_line(7000));
    ASSERT(lines[BIG_LINES - 1] == big_line(BIG_LINES));
  END_TEST();
}
