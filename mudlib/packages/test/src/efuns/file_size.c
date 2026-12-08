
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE FILES_TEST_DIR + "file-size.txt"

void do_tests()
{
  make_file(FILE, "This is a test");

  IT("file_size of a file is its length in bytes",
     file_size(FILE) == 14);

  TEST("file_size of a directory is -2");
    ASSERT(file_size(FILES_TEST_DIR) == -2);
    ASSERT(file_size("/tmp") == -2);
    ASSERT(file_size("/") == -2);
  END_TEST();

  IT("file_size of a missing file is -1",
     file_size(FILES_TEST_DIR + "does-not-exist") == -1);

  IT("file_length is file_size",
     file_length(FILE) == 14);

  remove_file(FILE);
  remove_test_dir();
}
