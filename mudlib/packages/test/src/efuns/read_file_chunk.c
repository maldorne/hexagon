
#include "/packages/test/src/test.h"
#include "/packages/test/src/efuns/.support/files.h"

#define SMALL FILES_TEST_DIR + "read-file-chunk-small.txt"
#define BIG FILES_TEST_DIR + "read-file-chunk-big.txt"

void do_tests()
{
  mixed * piece;
  int offset, pieces, lines, whole;

  make_file(SMALL, "one\n\nthree");
  make_big_file(BIG);

  TEST("read_file_chunk of a small file returns it whole and its size");
    piece = read_file_chunk(SMALL, 0);
    ASSERT(piece[0] == "one\n\nthree");
    ASSERT(piece[1] == 10);
  END_TEST();

  IT("read_file_chunk from a byte offset starts there",
     read_file_chunk(SMALL, 5)[0] == "three");

  TEST("read_file_chunk past the end, before the start or of a missing file is nil");
    ASSERT(read_file_chunk(SMALL, 10) == nil);
    ASSERT(read_file_chunk(SMALL, -1) == nil);
    ASSERT(read_file_chunk(FILES_TEST_DIR + "does-not-exist", 0) == nil);
  END_TEST();

  TEST("read_file_chunk of a big file returns whole lines");
    piece = read_file_chunk(BIG, 0);
    ASSERT(strlen(piece[0]) <= 32768);
    ASSERT(piece[0][strlen(piece[0]) - 1] == '\n');
    ASSERT(strlen(piece[0]) % BIG_LINE_SIZE == 0);
    ASSERT(piece[1] == strlen(piece[0]));
  END_TEST();

  TEST("read_file_chunk walks a big file to its end");
    offset = 0;
    pieces = 0;
    lines = 0;
    whole = 1;
    while (piece = read_file_chunk(BIG, offset))
    {
      if (piece[0][0..9] != big_line(lines + 1))
        whole = 0;
      lines += strlen(piece[0]) / BIG_LINE_SIZE;
      offset = piece[1];
      pieces++;
    }
    ASSERT(whole);
    ASSERT(offset == file_size(BIG));
    ASSERT(lines == BIG_LINES);
    ASSERT(pieces == 3);
  END_TEST();

  remove_file(SMALL);
  remove_file(BIG);
  remove_test_dir();
}
