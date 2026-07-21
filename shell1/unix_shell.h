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

#include "command.h"

char * input;




char * shell_indecator = "%";
Command * cmds[100];

int redirect_cmd(Command *);
void process_cmds_array(Command **);
void handlePipes(Command **, int);
