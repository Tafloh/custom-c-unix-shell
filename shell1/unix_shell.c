#include "unix_shell.h"


int redirect_cmd(Command * cmd) {
  int redirectFile = 0;
  // Check the type of redirection (0 for input, 1 for output)
  char * redirectFileName = NULL;
  if (cmd->redirect_type == 0) {
    redirectFileName = cmd->redirect_in;
    // Open the file for reading
    redirectFile      = open(redirectFileName, O_RDONLY);
  } else if (cmd->redirect_type == 1) {
    redirectFileName = cmd->redirect_out;

    // Open the file for writing (create if not exists, 0766 permissions)
    redirectFile = open(redirectFileName, O_WRONLY | O_CREAT, 0766);
  } 
  // Invalid redirection type
  else {
    return 1;
  }

  if (redirectFile < 0) {
    perror("Error opening redirectFile");
    exit(1);
  } else {
    // Redirect the file descriptor
    dup2(redirectFile, cmd->redirect_type);
    close(redirectFile);
  }

  // Free the allocated memory for the redirectFileName
  if (redirectFileName != NULL) 
    free(redirectFileName);
  return 0;
}



// Generate child processes to execute additional shell commands.
void process_cmds_array(Command ** cmds) {
  int curIndex = 0, noOfPipes = 0;
  Command * pipeCmds[100];

  Command * command;
  while ((command = cmds[curIndex++]) != NULL) {
    // check if the command is cd
    int checkIfCd = strcmp(command->com_pathname, "cd");
    if (checkIfCd == 0) {
      // Change the working directory
      input = command->argv[1];
      if (input != NULL) {
        wordexp_t wordEx;
        wordexp(input, &wordEx, 0);

        //Directory does not exist
        int dirRes = chdir(wordEx.we_wordv[0]);
        if (dirRes < 0) 
          printf("There is not directory named:  %s\n", wordEx.we_wordv[0]);
        wordfree(&wordEx);
      } 
      else {
        // Change to the user's home directory
        input = getenv("HOME");
        chdir(input);
      }
    }
    else if (strcmp(command->com_pathname, "prompt") == 0) {
      // Change the shell prompt indicator
      input = command->argv[1];
      if (input != NULL && strlen(input) > 0) 
        shell_indecator = strdup(input);
    }
    else if (strcmp(command->com_pathname, "pwd") == 0) {
      // Print the current working directory
      char curWorkingDirectory[1024];
      getcwd(curWorkingDirectory, 1024);
      printf("%s\n", curWorkingDirectory);
    }
    else if (strcmp(command->com_pathname, "exit") == 0) {
        exit(0);
    }
    else {
      if (command->pipe_to > 0) {
        pipeCmds[noOfPipes] = command;
        noOfPipes++;
      }
      else {
        // Process a single command (not part of a pipeline)
        if (noOfPipes > 0) {
          pipeCmds[noOfPipes++] = command;
          handlePipes(pipeCmds, noOfPipes);

          //Remove all piped commands
          for (int i = 0; i < noOfPipes; i++) 
            pipeCmds[i] = NULL;
          noOfPipes = 0;
        }
        else {
          int status;
          pid_t processId = fork();
          if (processId == 0) {
            // Child process
            if (command->redirect_in != NULL || command->redirect_out != NULL)
              redirect_cmd(command);
            if (execvp(command->com_pathname, command->argv) < 0) {
              fprintf(stderr, "%s: %s\n", command->com_pathname, strerror(errno));
              exit(1);
            }
          } 
          else if (processId < 0) {
            perror("Error forking");
            exit(1);
          }
          //Wait if bg cmd is running
          if (command->bg == 0) {
            waitpid(processId, &status, 0);
          }
        }
      }
    }
  }
  free(command);
}


// Function to create pipes
void create_pipes(int pipes[][2], int count) {
  for (int i = 0; i < count - 1; i++) {
    if (pipe(pipes[i]) < 0) {
      perror("Pipe failed");
      exit(1);
    }
  }
}

//Close all the pipes and wait for child processes to finish
void closePipesAndWait(int pipes[][2], int count, int processIds[], int isBg) {
  for (int i = 0; i < count - 1; i++) {
    close(pipes[i][0]);
    close(pipes[i][1]);
  }

  int status;
  if (isBg == 0) {
    for (int i = 0; i < count; i++){
      waitpid(processIds[i], &status, 0);
    }
  }
}

void setupAndExecuteCommand(Command *command, int pipes[][2], int i, int count) {
  if (i == 0) 
    dup2(pipes[i][1], 1);  
  else if (i == count - 1)
    dup2(pipes[i - 1][0], 0);
  else {
    dup2(pipes[i - 1][0], 0);
    dup2(pipes[i][1], 1);
  }

  if (command->redirect_in != NULL || command->redirect_out != NULL)
    redirect_cmd(command);

  for (int j = 0; j < count - 1; j++) {
    close(pipes[j][0]);
    close(pipes[j][1]);
  }

  int exeRes = execvp(command->com_pathname, command->argv);
  //Error while running the command
  if (exeRes < 0) {
    fprintf(stderr, "%s: %s\n", command->com_pathname, strerror(errno));
    exit(1);
  }
}



// Creates child processes.
void handlePipes(Command ** pipeCmds, int count) {
  int pipes[count - 1][2];
  create_pipes(pipes, count);
  //Create new child processes
  int processIds[count];
  int isBg = 0;
  for (int i = 0; i < count; i++) {
    Command * command = pipeCmds[i];
    pid_t processId = fork();
    if (command->bg == 1) isBg = 1;
    if (processId == 0) {
      setupAndExecuteCommand(command, pipes, i, count);
    }
    processIds[i] = processId;
  }
  closePipesAndWait(pipes, count, processIds, isBg);
}


void signal_handler(int signal_number) {
  if (signal_number == SIGCHLD) {
    int collect = 1;
    int status;
    pid_t processId;

    while (collect) {
      processId = waitpid(-1, &status, WNOHANG);
      if (processId <= 0) 
        collect = 0;
    }
  }
}

int main(int argc, char * argv[]) {
  int size = 256;
  char input[size];
  char * userInput = NULL;

  //Setup signals
  struct sigaction act;
  sigset_t sigSet;
  act.sa_flags = 0;
  act.sa_handler = signal_handler;
  if (sigaction(SIGCHLD, &act, NULL) != 0) {
    perror("sigaction error");
    exit(1);
  }
  sigemptyset(&sigSet);
  sigaddset(&sigSet, SIGINT);
  sigaddset(&sigSet, SIGQUIT);
  sigaddset(&sigSet, SIGTSTP);
  if (sigprocmask(SIG_SETMASK, &sigSet, NULL) < 0) {
    perror("sigprocmask error");
    exit(1);
  }


  while (1) {
    printf("%s ", shell_indecator);

    userInput = fgets(input, size, stdin);
    while (userInput == NULL && errno == EINTR) 
      userInput = fgets(input, size, stdin);

    input[strlen(input) - 1] = '\0';
    if (strlen(input) > 0) {
      //Block Signals
      sigset_t sigSet;
      sigemptyset(&sigSet);
      sigaddset(&sigSet, SIGCHLD);

      if (sigprocmask(SIG_BLOCK, &sigSet, NULL) < 0) {
        perror("Error while signal block");
        exit(1);
      }


      get_cmds_array(input, 0, 0, 0, cmds);
      process_cmds_array(cmds);

      //Cleanup
      int cmdIndex = 0;
      int curArgument = 0;
      while (cmds[cmdIndex] != NULL) {
        while (cmds[cmdIndex]->argv[curArgument] != NULL) {
          cmds[cmdIndex]->argv[curArgument] = NULL;
          curArgument++;
        }
        if (cmds[cmdIndex]->com_pathname != NULL)
          free(cmds[cmdIndex]->com_pathname);
        if (cmds[cmdIndex]->redirect_in != NULL)
          free(cmds[cmdIndex]->redirect_in);
        if (cmds[cmdIndex]->redirect_out != NULL)
          free(cmds[cmdIndex]->redirect_out);

        free(cmds[cmdIndex]);
        cmds[cmdIndex] = NULL;
        cmdIndex++;
      }

      //Un Block Signals
      sigemptyset(&sigSet);
      sigaddset(&sigSet, SIGCHLD);

      if (sigprocmask(SIG_UNBLOCK, &sigSet, NULL) < 0) {
        perror("Error while signal unblock");
        exit(1);
      }
    }
  }

  exit(0);
}
