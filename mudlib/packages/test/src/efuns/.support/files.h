// Fixtures shared by the tests of the file efuns: the files they read, kept
// in files/ next to this header, and a scratch directory under /tmp for the
// tests that write.

#define FIXTURES_DIR "/packages/test/src/efuns/.support/files/"
#define FILES_TEST_DIR "/tmp/tests/files/"

// "one\ntwo\nthree\nfour\n"
#define LINES_FILE FIXTURES_DIR + "lines.txt"
// "abcdef\nghij\n"
#define BYTES_FILE FIXTURES_DIR + "bytes.txt"
// "\n\nthird\n\nfifth\n"
#define BLANKS_FILE FIXTURES_DIR + "blanks.txt"
// "a\nb"
#define NO_NEWLINE_FILE FIXTURES_DIR + "no-newline.txt"
// "\n"
#define NEWLINE_FILE FIXTURES_DIR + "newline.txt"
#define MISSING_FILE FIXTURES_DIR + "does-not-exist"

// BIG_LINES lines, each big_line(n) and a newline: a string holds at most
// 65535 bytes, the big file is well past that
#define BIG_FILE FIXTURES_DIR + "big.txt"
#define BIG_LINES 8000
#define BIG_LINE_SIZE 11

/**
 * The text of line n of the big file, without its newline: "line 00042".
 */
private string big_line(int n)
{
  string number;

  number = "" + n;
  while (strlen(number) < 5)
    number = "0" + number;

  return "line " + number;
}

/**
 * Starts a test file from a clean scratch file: removes it and writes text.
 */
private void make_file(string file, string text)
{
  remove_file(file);
  write_file(file, text);
}

/**
 * Removes the scratch directory once a test file has removed its files.
 */
private void remove_test_dir()
{
  remove_dir(FILES_TEST_DIR);
  remove_dir("/tmp/tests");
}
