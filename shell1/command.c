#include "command.h"

// Processes a command line entry, extracts jobs and cmd_Arr, and then saves these cmd_Arr into an array containing Command structs.
void get_cmds_array(char *input, int bg, int pipe, int curItr, Command **cmd_Arr) {
  static int noOfCmds;
  if (curItr == 0) noOfCmds = 0;

  // Check for command separators (;, &, or |)
  char * sep  = NULL, *curTok = NULL;
  if ((sep = index(input, * ";")) != NULL)
    sep = ";";
  else if ((sep = index(input, * "&")) != NULL)
    sep =  "&";
  else if ((sep = index(input, * "|")) != NULL)
    sep = "|";

  // If a separator is found, split the input
  int isBg = 0, isPipe = 0;
  if (sep  != NULL) {
    curTok = strtok(input, sep);
    curTok = strtok(NULL, "");

    if (strcmp(sep, "&") == 0)
      isBg = 1;

    if (strcmp(sep, "|") == 0)
      isPipe = noOfCmds + 1;

    // Recursive call for processing the remaining input
    get_cmds_array(input, isBg, isPipe, 1, cmd_Arr);
  }
  else {
    char * curTok = NULL;
    // Create a new Command
    Command * curCmd       = calloc(1, sizeof(Command));

    //Check for output redirection
    if (index(input, * ">") != NULL) {
      curTok = strtok(input, ">");
      curTok = strtok(NULL, " ");
      curCmd->redirect_type = 1;
      curCmd->redirect_out = strdup(curTok);
    }
    //Check for input redirection
    else if (index(input, * "<") != NULL) {
      curTok = strtok(input, "<");
      curTok = strtok(NULL, " ");
      curCmd->redirect_type = 0;
      curCmd->redirect_in = strdup(curTok);
    }

    curTok = NULL;
    int noOfArgs = 0;

    // Split the input by whitespace
    curTok = strtok(input, white_space);
    while (curTok != NULL) {
      // Check for wildcard characters (* and ?) and expand them
      if (index(curTok, '*') != NULL || index(curTok, '?') != NULL) {
        glob_t globRes;
        glob(curTok, 0, NULL, &globRes);
        for (int i = 0; i < globRes.gl_pathc; i++) {
          curCmd->argv[noOfArgs] = strdup(globRes.gl_pathv[i]);
          noOfArgs++;
        }
        globfree(&globRes);
      } else {
        curCmd->argv[noOfArgs] = strdup(curTok);
        noOfArgs++;
      }
      curTok = strtok(NULL, white_space);
    }

    //Set command attributes
    curCmd->argc = noOfArgs;
    curCmd->com_pathname = curCmd->argv[0];
    curCmd->bg = bg;
    curCmd->pipe_to = pipe;

    if (curCmd->argc > 0) {
      cmd_Arr[noOfCmds] = curCmd;
    } 
    else {
      free(curCmd);
      cmd_Arr[noOfCmds] = NULL;
    }
    noOfCmds++;
  }

  //Recursive all if there is more input
  if (curTok != NULL) get_cmds_array(curTok, bg, pipe, 1, cmd_Arr);
}
