
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define SMALL FILES_TEST_DIR + "read-file-line-small.txt"
#define BLANKS FILES_TEST_DIR + "read-file-line-blanks.txt"
#define NO_NEWLINE FILES_TEST_DIR + "read-file-line-no-newline.txt"
#define BIG FILES_TEST_DIR + "read-file-line-big.txt"

void do_tests()
{
  make_file(SMALL, "one\ntwo\nthree\nfour\n");
  make_file(BLANKS, "\n\nthird\n\nfifth\n");
  make_big_file(BIG);

  IT("read_file_line(file, 1) returns the first line",
     read_file_line(SMALL, 1) == "one\n");

  IT("read_file_line(file, 0) also starts at the first line",
     read_file_line(SMALL, 0, 2) == "one\ntwo\n");

  IT("read_file_line(file, n) returns one line by default",
     read_file_line(SMALL, 3) == "three\n");

  IT("read_file_line(file, n, count) returns count lines from line n",
     read_file_line(SMALL, 2, 2) == "two\nthree\n");

  IT("read_file_line stops at the end of the file",
     read_file_line(SMALL, 3, 10) == "three\nfour\n");

  TEST("read_file_line past the end returns an empty string");
    ASSERT(read_file_line(SMALL, 5) == "");
    ASSERT(read_file_line(SMALL, 100, 3) == "");
  END_TEST();

  IT("read_file_line with a negative line returns an empty string",
     read_file_line(SMALL, -1) == "");

  IT("read_file_line of a missing file returns an empty string",
     read_file_line(FILES_TEST_DIR + "does-not-exist", 1) == "");

  TEST("read_file_line keeps blank lines in their place");
    ASSERT(read_file_line(BLANKS, 1) == "\n");
    ASSERT(read_file_line(BLANKS, 3) == "third\n");
    ASSERT(read_file_line(BLANKS, 5) == "fifth\n");
    ASSERT(read_file_line(BLANKS, 1, 5) == "\n\nthird\n\nfifth\n");
  END_TEST();

  TEST("read_file_line adds the newline a last line lacks");
    make_file(NO_NEWLINE, "a\nb");
    ASSERT(read_file_line(NO_NEWLINE, 2) == "b\n");
    ASSERT(read_file_line(NO_NEWLINE, 1, 2) == "a\nb\n");
  END_TEST();

  TEST("read_file_line reads the first lines of a file past 64 KB");
    ASSERT(!catch(read_file_line(BIG, 1, 10)));
    ASSERT(read_file_line(BIG, 1) == big_line(1) + "\n");
    ASSERT(read_file_line(BIG, 1, 3) ==
           big_line(1) + "\n" + big_line(2) + "\n" + big_line(3) + "\n");
  END_TEST();

  TEST("read_file_line reads any line of a file past 64 KB");
    ASSERT(read_file_line(BIG, 7000) == big_line(7000) + "\n");
    ASSERT(read_file_line(BIG, BIG_LINES) == big_line(BIG_LINES) + "\n");
    ASSERT(read_file_line(BIG, BIG_LINES + 1) == "");
  END_TEST();

  TEST("read_file_line returns a range that crosses a read chunk whole");
    // 32768 bytes hold 2978 whole lines of 11 bytes
    ASSERT(read_file_line(BIG, 2978, 3) ==
           big_line(2978) + "\n" + big_line(2979) + "\n" + big_line(2980) + "\n");
    ASSERT(sizeof(explode(read_file_line(BIG, 1, 5000), "\n")) == 5000);
  END_TEST();

  remove_file(SMALL);
  remove_file(BLANKS);
  remove_file(NO_NEWLINE);
  remove_file(BIG);
  remove_test_dir();
}
