
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define FILE FILES_TEST_DIR + "write-file.txt"
#define DEEP_DIR FILES_TEST_DIR + "write-file-dir/inner/"

void do_tests()
{
  remove_file(FILE);

  IT("write_file creates a missing file and returns 1",
     write_file(FILE, "abc") == 1 && read_file(FILE) == "abc");

  TEST("write_file appends by default");
    ASSERT(write_file(FILE, "def") == 1);
    ASSERT(read_file(FILE) == "abcdef");
  END_TEST();

  TEST("write_file with a negative offset writes over the file from its end");
    ASSERT(write_file(FILE, "XY", -6) == 1);
    ASSERT(read_file(FILE) == "XYcdef");
    ASSERT(write_file(FILE, "Z", -1) == 1);
    ASSERT(read_file(FILE) == "XYcdeZ");
  END_TEST();

  TEST("write_file creates the missing directories of the path");
    ASSERT(write_file(DEEP_DIR + "file.txt", "x") == 1);
    ASSERT(read_file(DEEP_DIR + "file.txt") == "x");
  END_TEST();

  IT("write_file under a path whose parent is a file returns 0",
     write_file(FILE + "/child.txt", "x") == 0);

  remove_file(DEEP_DIR + "file.txt");
  remove_dir(DEEP_DIR);
  remove_dir(FILES_TEST_DIR + "write-file-dir");
  remove_file(FILE);
  remove_test_dir();
}
