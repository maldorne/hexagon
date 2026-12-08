
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE FILES_TEST_DIR + "file-exists.txt"

void do_tests()
{
  make_file(FILE, "x");

  IT("file_exists of a file is 1", file_exists(FILE) == 1);
  IT("file_exists of a directory is -1", file_exists("/tmp") == -1);
  IT("file_exists of a missing file is 0",
     file_exists(FILES_TEST_DIR + "does-not-exist") == 0);

  remove_file(FILE);
  remove_test_dir();
}
