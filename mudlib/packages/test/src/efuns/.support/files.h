// Fixtures shared by the tests of the file efuns: a scratch directory under
// /tmp and a numbered file larger than the biggest string DGD can hold.

#define FILES_TEST_DIR "/tmp/tests/files/"

// a string holds at most 65535 bytes, the big file is well past that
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
 * Writes the big file: BIG_LINES lines, each one big_line(n) and a newline.
 */
private void make_big_file(string file)
{
  string chunk;
  int i;

  remove_file(file);
  chunk = "";

  for (i = 1; i <= BIG_LINES; i++)
  {
    chunk += big_line(i) + "\n";
    if (strlen(chunk) > 30000)
    {
      write_file(file, chunk);
      chunk = "";
    }
  }

  if (strlen(chunk))
    write_file(file, chunk);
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
