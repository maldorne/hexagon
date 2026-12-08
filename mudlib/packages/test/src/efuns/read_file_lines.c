
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define SMALL FILES_TEST_DIR + "read-file-lines-small.txt"
#define BIG FILES_TEST_DIR + "read-file-lines-big.txt"

void do_tests()
{
  string * lines;

  TEST("read_file_lines returns the lines without their newlines");
    make_file(SMALL, "one\ntwo\n");
    ASSERT(EQUALS(read_file_lines(SMALL), ({ "one", "two" })));
  END_TEST();

  TEST("read_file_lines keeps blank lines in their place");
    make_file(SMALL, "\n\nthird\n\nfifth\n");
    ASSERT(EQUALS(read_file_lines(SMALL), ({ "", "", "third", "", "fifth" })));
    make_file(SMALL, "\n");
    ASSERT(EQUALS(read_file_lines(SMALL), ({ "" })));
  END_TEST();

  TEST("read_file_lines takes a last line without a newline");
    make_file(SMALL, "a\nb");
    ASSERT(EQUALS(read_file_lines(SMALL), ({ "a", "b" })));
  END_TEST();

  TEST("read_file_lines of a missing file or a directory is nil");
    ASSERT(read_file_lines(FILES_TEST_DIR + "does-not-exist") == nil);
    ASSERT(read_file_lines("/tmp") == nil);
  END_TEST();

  TEST("read_file_lines reads every line of a file past 64 KB");
    make_big_file(BIG);
    lines = read_file_lines(BIG);
    ASSERT(sizeof(lines) == BIG_LINES);
    ASSERT(lines[0] == big_line(1));
    ASSERT(lines[6999] == big_line(7000));
    ASSERT(lines[BIG_LINES - 1] == big_line(BIG_LINES));
  END_TEST();

  remove_file(SMALL);
  remove_file(BIG);
  remove_test_dir();
}
