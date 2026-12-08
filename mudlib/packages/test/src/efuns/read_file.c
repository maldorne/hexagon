
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define SMALL FILES_TEST_DIR + "read-file-small.txt"
#define BIG FILES_TEST_DIR + "read-file-big.txt"

void do_tests()
{
  string chunk;

  make_file(SMALL, "abcdef\nghij\n");
  make_big_file(BIG);

  TEST("read_file(file) returns the whole file");
    ASSERT(read_file(SMALL) == "abcdef\nghij\n");
  END_TEST();

  TEST("read_file(file, offset, size) counts bytes, not lines");
    ASSERT(read_file(SMALL, 2, 3) == "cde");
    ASSERT(read_file(SMALL, 7) == "ghij\n");
    ASSERT(read_file(SMALL, 0, 6) == "abcdef");
  END_TEST();

  IT("read_file(file, -n) reads the last n bytes",
     read_file(SMALL, -5) == "ghij\n");

  IT("read_file of a missing file returns nil",
     read_file(FILES_TEST_DIR + "does-not-exist") == nil);

  IT("read_file of a whole file past 64 KB raises an error",
     catch(read_file(BIG)) != nil);

  TEST("read_file reads any part of a big file by offset");
    chunk = read_file(BIG, 0, 32768);
    ASSERT(strlen(chunk) == 32768);
    ASSERT(chunk[0..9] == big_line(1));
    chunk = read_file(BIG, (BIG_LINES - 1) * BIG_LINE_SIZE, BIG_LINE_SIZE);
    ASSERT(chunk == big_line(BIG_LINES) + "\n");
  END_TEST();

  TEST("read_bytes is read_file by bytes");
    ASSERT(read_bytes(SMALL) == read_file(SMALL));
    ASSERT(read_bytes(SMALL, 2, 3) == "cde");
    ASSERT(read_bytes(SMALL, -5) == "ghij\n");
  END_TEST();

  remove_file(SMALL);
  remove_file(BIG);
  remove_test_dir();
}
