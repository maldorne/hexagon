
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE LINES_FILE

void do_tests()
{
  IT("file_exists of a file is 1", file_exists(FILE) == 1);
  IT("file_exists of a directory is -1", file_exists("/tmp") == -1);
  IT("file_exists of a missing file is 0",
     file_exists(MISSING_FILE) == 0);
}
