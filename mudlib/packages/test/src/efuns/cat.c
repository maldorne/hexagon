
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE FILES_TEST_DIR + "cat.txt"

void do_tests()
{
  make_file(FILE, "cat test line\n");

  IT("cat of a file prints it and returns 1", cat(FILE) == 1);
  IT("cat of a missing file returns 0",
     cat(FILES_TEST_DIR + "does-not-exist") == 0);
  IT("cat of a directory returns 0", cat("/tmp") == 0);

  remove_file(FILE);
  remove_test_dir();
}
