
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define SRC FILES_TEST_DIR + "cp-src.txt"
#define DST FILES_TEST_DIR + "cp-dst.txt"
#define BIG FILES_TEST_DIR + "cp-big.txt"
#define BIG_DST FILES_TEST_DIR + "cp-big-copy.txt"

void do_tests()
{
  int offset, same;

  make_file(SRC, "first\nsecond\n");
  remove_file(DST);

  TEST("cp copies a file and returns 1");
    ASSERT(cp(SRC, DST) == 1);
    ASSERT(read_file(DST) == "first\nsecond\n");
  END_TEST();

  TEST("cp onto a file that exists replaces it");
    make_file(DST, "old content that is longer than the source\n");
    ASSERT(cp(SRC, DST) == 1);
    ASSERT(read_file(DST) == "first\nsecond\n");
  END_TEST();

  IT("cp of a missing file returns -1",
     cp(FILES_TEST_DIR + "does-not-exist", DST) == -1);

  IT("cp of a directory returns -1", cp("/tmp", DST) == -1);

  TEST("cp copies a file past 64 KB whole");
    make_big_file(BIG);
    remove_file(BIG_DST);
    ASSERT(cp(BIG, BIG_DST) == 1);
    ASSERT(file_size(BIG_DST) == file_size(BIG));
    same = 1;
    for (offset = 0; offset < file_size(BIG); offset += 32768)
      if (read_file(BIG, offset, 32768) != read_file(BIG_DST, offset, 32768))
        same = 0;
    ASSERT(same);
  END_TEST();

  remove_file(SRC);
  remove_file(DST);
  remove_file(BIG);
  remove_file(BIG_DST);
  remove_test_dir();
}
