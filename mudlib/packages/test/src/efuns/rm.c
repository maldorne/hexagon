
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE FILES_TEST_DIR + "rm.txt"

void do_tests()
{
  make_file(FILE, "foo");

  TEST("rm removes a file and returns 1");
    ASSERT(file_size(FILE) == 3);
    ASSERT(rm(FILE) == 1);
    ASSERT(file_size(FILE) == -1);
  END_TEST();

  IT("rm of a missing file returns 0", rm(FILE) == 0);

  TEST("remove_file is rm");
    make_file(FILE, "foo");
    ASSERT(remove_file(FILE) == 1);
    ASSERT(file_size(FILE) == -1);
  END_TEST();
  remove_test_dir();
}
