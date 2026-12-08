/*
  Nanvaent Industries International

  LPC: Search and Replace

  Written by  : Weazel@Nanvaent Nov 92
  Modified by : Bill@Nanvaent Jan 93
  Modified by : Bill@Nanvaent+@Discworld Mar 93
  Modified by : Dimmak@RlMud Apr 99 to allow more complex things
  Modified by : neverbot@CcMud Feb 10 to allow silent mode
*/

#include <mud/cmd.h>

inherit CMD_BASE;

void setup()
{
  set_aliases(({ "sar" }));
  set_usage("sar -s $<text to look for>$ $<text to exchange with>$ <file(s)>");
  set_help("Exchanges a piece of text with another, in one or multiple files.\n" + 
         "Use -s for silent output.");
}

/**
 * Replaces the text in one file, a piece of whole lines at a time, through a
 * scratch copy next to it that takes the place of the file at the end.
 *
 * @param  file  the file to change
 * @param  from  the text to look for, never across lines
 * @param  to    the text to put in its place
 * @return 1 if the file was rewritten, 0 if it was left as it was
 */
private int sar_file(string file, string from, string to)
{
  string copy, text;
  int offset;
  mixed * piece;

  copy = file + ".sar";
  if (file_size(copy) != -1)
    return 0;

  offset = 0;

  while (piece = read_file_chunk(file, offset))
  {
    offset = piece[1];
    text = replace(piece[0], from, to);

    if (strlen(text) && !write_file(copy, text))
    {
      remove_file(copy);
      return 0;
    }
  }

  // nothing read: a file that can not be read is left alone
  if (!offset)
    return 0;

  if (!rm(file))
  {
    remove_file(copy);
    return 0;
  }

  // every line replaced by nothing leaves an empty file
  if (file_size(copy) == -1)
    return write_file(file, "");

  return rename(copy, file);
}

static int cmd(string str, object me, string verb)
{
  int i;
  string *files;
  string s1, s2, s3, s4, s5;
  int silent;

  if (!strlen(str))
  {
    write("Syntax: " + query_usage() + "\n");
    return 1;
  }

  silent = 0;
  
  // if (sscanf(str, s4+"%s"+s4+" "+s4+"%s"+s4+" %s", s1, s2, s3) != 3)
  if (!stringp(str) || (sscanf(str, "$%s$ $%s$ %s", s1, s2, s3) != 3))
  {
    if ((sscanf(str, "%s $%s$ $%s$ %s", s5, s1, s2, s3) == 4) && (s5 == "-s"))
    {
      silent = 1;
    }
    else
    {
      notify_fail("Syntax: sar [-s] $<text to look for>$ $<text to exchange with>$ <file(s)>\n");
      return 0;
    }
  }
  
  s4 = str[0..0];
  
  // No hacemos log de lo que se haga con el sar
  // log_file("sar",me->query_name()+" : "+str+"\n");
  files = (string *)get_files(s3);
  
  if (!sizeof(files))
  {
    notify_fail("Files(s) " + s3 + " not found.\n");
    return 0;
  }
  
  if (silent)
    write("Searching files...\n");
  
  for (i = 0; i < sizeof(files); i++)
  {
    if (file_size(files[i]) <= 0) 
      continue;
      
    if (!silent)
      write("Searching in file '"+files[i]+"'.\n");
      
    if (!sar_file(files[i], s1, s2))
      write("... fail: The file '"+files[i]+"' could not be changed.\n");
  }
  
  if (silent)
    write("\t... finished.\n");
    
  return 1;
}
