
static string read_file(string file, varargs int offset, int size)
{
  if (!SECURE->valid_read(file, geteuid(), previous_function()))
    return "";

  return ::read_file(file, offset, size);
}

// read_bytes - reads a contiguous series of bytes from a file into a string
// string read_bytes( string path, int start, int length );

// This function reads 'length' bytes beginning at byte # 'start' in the
// file named 'path'.  The bytes are returned as a string.  Note that
// (start + length) must not be past the end of the file or else read_bytes
// will fail.  If the second and third arguments are omitted, the entire file
// is returned.

static string read_bytes(string file, varargs int start, int length)
{
  // returns characters, not bytes
  return read_file(file, start, length);
}

// a DGD string holds at most 64 KB, so long files are read in pieces
#define READ_CHUNK_SIZE 32768

// read_file_chunk - read whole lines of a file from a byte offset
// mixed * read_file_chunk( string file, int offset );

// Returns ({ text, next_offset }): the lines that start at byte 'offset' and
// fit in READ_CHUNK_SIZE bytes, and the offset where the next piece begins.
// Every line but the last of the file keeps its newline; a line longer than
// a piece comes in several pieces. nil past the end of the file, or for a
// file that does not exist or can not be read.

static mixed * read_file_chunk(string file, int offset)
{
  string chunk;
  int cut;

  if (!SECURE->valid_read(file, geteuid(), previous_function()))
    return nil;

  if (offset < 0 || offset >= file_size(file))
    return nil;

  chunk = ::read_file(file, offset, READ_CHUNK_SIZE);
  if (!chunk || !strlen(chunk))
    return nil;

  // a full piece may end inside a line, which goes to the next piece
  if (strlen(chunk) == READ_CHUNK_SIZE)
  {
    for (cut = strlen(chunk) - 1; cut >= 0 && chunk[cut] != '\n'; cut--)
      ;
    if (cut >= 0)
      chunk = chunk[0..cut];
  }

  return ({ chunk, offset + strlen(chunk) });
}

// read_file_lines - read every line of a file into an array
// string * read_file_lines( string file );

// The lines of the file, without their newlines and with the blank ones in
// place, for a file of any size. nil for a file that does not exist or can
// not be read.

static string * read_file_lines(string file)
{
  string * lines, * piece_lines;
  mixed * piece;
  int offset;

  if (!SECURE->valid_read(file, geteuid(), previous_function()))
    return nil;

  if (file_size(file) < 0)
    return nil;

  lines = ({ });
  offset = 0;

  while (piece = read_file_chunk(file, offset))
  {
    offset = piece[1];

    // full_explode keeps blank lines; the piece ends with a newline or with
    // the end of the file, and that end opens no line
    piece_lines = full_explode(piece[0], "\n");
    if (piece[0][strlen(piece[0]) - 1] == '\n')
      piece_lines = piece_lines[0..sizeof(piece_lines) - 2];

    lines += piece_lines;
  }

  return lines;
}

// read_file_line - read lines of a file into a string
// string read_file_line( string file, int start_line, int number_of_lines );

// Lines are numbered from 1 (a start_line of 0 also means the first line)
// and number_of_lines defaults to 1. Every line returned ends with a
// newline. An empty string is returned for a negative start_line, a line
// past the end of the file, or a file that does not exist or can not be read.

static string read_file_line(string file, varargs int start_line, int number_of_lines)
{
  int offset, line, i;
  string ret;
  string * lines;
  mixed * piece;

  if (start_line < 0)
    return "";

  if (!SECURE->valid_read(file, geteuid(), previous_function()))
    return "";

  if (!start_line)
    start_line = 1;
  if (!number_of_lines)
    number_of_lines = 1;

  ret = "";
  line = 1;
  offset = 0;

  while (number_of_lines > 0 && (piece = read_file_chunk(file, offset)))
  {
    offset = piece[1];

    // full_explode keeps blank lines; the piece ends with a newline or with
    // the end of the file, and that end opens no line
    lines = full_explode(piece[0], "\n");
    if (piece[0][strlen(piece[0]) - 1] == '\n')
      lines = lines[0..sizeof(lines) - 2];

    for (i = 0; i < sizeof(lines) && number_of_lines > 0; i++, line++)
    {
      if (line < start_line)
        continue;
      ret += lines[i] + "\n";
      number_of_lines--;
    }
  }

  return ret;
}
