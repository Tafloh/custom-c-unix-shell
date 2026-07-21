#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <wordexp.h>
#include <glob.h>
#include <string.h>


/*Maximum number of arguments.*/
#define MAX_ARGS 1000

/*Whitespaces that are searched for*/
static const char white_space[2] = {(char) 0x20, (char) 0x09};

typedef struct Command_struct {
  char * com_pathname;
  int    argc;
  char * argv[MAX_ARGS];
  char * redirect_in;
  char * redirect_out;
  int pipe_to;
  int bg;
  int redirect_type;
} Command;

void get_cmds_array(char *, int, int, int, Command **);

