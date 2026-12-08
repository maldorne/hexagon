
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FROM FILES_TEST_DIR + "rename-from.txt"
#define TO FILES_TEST_DIR + "rename-to.txt"

void do_tests()
{
  remove_file(TO);
  make_file(FROM, "Hmm.");

  TEST("rename moves a file and returns 1");
    ASSERT(rename(FROM, TO) == 1);
    ASSERT(file_size(FROM) == -1);
    ASSERT(read_file(TO) == "Hmm.");
  END_TEST();

  TEST("rename onto a file that exists returns 0 and leaves both");
    make_file(FROM, "new");
    ASSERT(rename(FROM, TO) == 0);
    ASSERT(read_file(FROM) == "new");
    ASSERT(read_file(TO) == "Hmm.");
  END_TEST();

  IT("rename of a missing file returns 0",
     rename(FILES_TEST_DIR + "does-not-exist", FILES_TEST_DIR + "other") == 0);

  remove_file(FROM);
  remove_file(TO);
  remove_test_dir();
}
