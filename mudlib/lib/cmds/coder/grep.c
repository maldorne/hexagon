// - Añadido define para el numero maximo de lineas y subido de 
//   900 a 2000 y arreglos varios.
//   neverbot 08/2008

#include <mud/cmd.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(({ "grep" }));
  set_usage("grep [-in] <pattern> <file(s)>");
  set_help("Search for a pattern in one or multiple files.\n" + 
         "Flags:  -n do not show the line where the pattern was found\n" + 
         "        -i ignore case");
}

/**
 * Whether a line holds the pattern as plain text, not as a sscanf format.
 */
private int has_pattern(string text, string pattern)
{
  return sizeof(explode("x" + text + "x", pattern)) > 1;
}

/**
 * Searches one piece of whole lines of a file and prints every line that
 * holds the pattern, then goes on with the next piece or the next file in a
 * call_out: each piece runs with its own ticks, so a file of any size fits.
 *
 * @param  me           who asked, gets the output
 * @param  files        the files to search
 * @param  index        the file being searched, -1 before the first
 * @param  offset       the byte where its next piece begins
 * @param  line         the number of the first line of that piece
 * @param  pattern      the text to find, in lower case to ignore case
 * @param  ignore_case  compare in lower case
 * @param  show_lines   print the lines found, not only the file names
 * @param  found        what has been found: 1 in an earlier file, 2 in this one
 */
void grep_step(object me, string * files, int index, int offset, int line,
  string pattern, int ignore_case, int show_lines, int found)
{
  int i;
  string text;
  string * lines;
  mixed * piece;

  if (!me)
    return;

  piece = (index >= 0 && index < sizeof(files)) ?
    read_file_chunk(files[index], offset) : nil;

  if (piece)
  {
    // full_explode keeps blank lines; the piece ends with a newline or with
    // the end of the file, and that end opens no line
    lines = full_explode(piece[0], "\n");
    if (piece[0][strlen(piece[0]) - 1] == '\n')
      lines = lines[0..sizeof(lines) - 2];

    text = ignore_case ? lower_case(piece[0]) : piece[0];

    if (has_pattern(text, pattern))
    {
      for (i = 0; i < sizeof(lines); i++)
      {
        text = ignore_case ? lower_case(lines[i]) : lines[i];
        if (!has_pattern(text, pattern))
          continue;

        if (found != 2)
          tell_object(me, "Found in file: " + files[index] + "\n");
        found = 2;

        if (!show_lines)
          break;

        tell_object(me, sprintf("%4d: %s\n", line + i, lines[i]));
      }
    }

    // a file already found needs no more pieces when lines are not shown
    if (found != 2 || show_lines)
    {
      call_out("grep_step", 0, me, files, index, piece[1], line + sizeof(lines),
        pattern, ignore_case, show_lines, found);
      return;
    }
  }

  // the next file that is not empty
  for (index++; index < sizeof(files) && file_size(files[index]) <= 0; index++)
    ;

  if (index < sizeof(files))
  {
    call_out("grep_step", 0, me, files, index, 0, 1, pattern, ignore_case,
      show_lines, found ? 1 : 0);
    return;
  }

  if (!found)
    tell_object(me, "'" + pattern + "' was not found in any file.\n");
}

static int cmd(mixed str, object me, string verb)
{
  int num, ignore_case;
  string *files;
  string s1, s2, flags, rest;

  if (!strlen(str))
  {
    write("Syntax: " + query_usage() + "\n");
    return 1;
  }

  num = 1;
  ignore_case = 0;

  // flags go first, in any order: -n -i, -i -n, -in
  while (sscanf(str, "-%s %s", flags, rest) == 2)
  {
    if (flags == "n")
      num = 0;
    else if (flags == "i")
      ignore_case = 1;
    else if (flags == "in" || flags == "ni")
    {
      num = 0;
      ignore_case = 1;
    }
    else
      break;

    str = rest;
  }

  if (sscanf(str, "%s -n %s", s1, s2) == 2)
  {
    num = 0;
    str = s1 + " " + s2;
  }

  if (sscanf(str, "%s %s", s1, s2) != 2)
  {
    notify_fail(query_help());
    return 0;
  }

  files = get_files(s2);

  if (!sizeof(files))
  {
    notify_fail("File(s) " + s2 + " not found.\n");
    return 0;
  }

  // index -1 sets off the search with the first file that is not empty
  grep_step(me, files, -1, 0, 1, ignore_case ? lower_case(s1) : s1,
    ignore_case, num, 0);

  return 1;
}
