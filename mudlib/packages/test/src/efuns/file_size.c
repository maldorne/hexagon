
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE LINES_FILE

void do_tests()
{
  IT("file_size of a file is its length in bytes",
     file_size(FILE) == 19);

  TEST("file_size of a directory is -2");
    ASSERT(file_size(FIXTURES_DIR) == -2);
    ASSERT(file_size("/tmp") == -2);
    ASSERT(file_size("/") == -2);
  END_TEST();

  IT("file_size of a missing file is -1",
     file_size(MISSING_FILE) == -1);

  IT("file_length is file_size",
     file_length(FILE) == 19);
}
