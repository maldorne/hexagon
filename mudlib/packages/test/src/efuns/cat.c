
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE LINES_FILE

void do_tests()
{
  IT("cat of a file prints it and returns 1", cat(FILE) == 1);
  IT("cat of a missing file returns 0",
     cat(MISSING_FILE) == 0);
  IT("cat of a directory returns 0", cat("/tmp") == 0);
}
