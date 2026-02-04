/**
 * Parses commands into custom data structure, specifying file redirects.
 *
 * @author Allison Liao
 * @date February 4, 2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Cmd {
  char** cmd1argv;
  char** cmd2argv;
  char* cmd1_fds[3];
  char* cmd2_fds[3];
};

// helper function to check if token is a redirect operator
int isRedirect(const char* token) {
  return (strcmp(token, "<") == 0 || strcmp(token, ">") == 0 ||
          strcmp(token, "1>") == 0 || strcmp(token, "2>") == 0);
}

// helper function to parse a command and fill argv and fds
int parseCommand(char* cmd_str, char*** argv, char* fds[3]) {
  char* temp_str = strdup(cmd_str);  // to avoid modifying cmd_str
  if (!temp_str) return 1;

  // first pass: count tokens
  int count = 0;
  char* token = strtok(temp_str, " \t\n");
  while (token) {
    if (isRedirect(token)) {
      // skip redirect + filename
      token = strtok(NULL, " \t\n");
      if (token) token = strtok(NULL, " \t\n");
    } else {
      count++;
      token = strtok(NULL, " \t\n");
    }
  }
  free(temp_str);

  // allocate argv array
  *argv = (char**)malloc((count + 1) * sizeof(char*));
  if (!*argv) return 1;

  int ind = 0;
  token = strtok(cmd_str, " \t\n");
  while (token) {
    if (strcmp(token, "<") == 0) {
      // input redirect
      token = strtok(NULL, " \t\n");
      if (token) {
        fds[0] = (char*)malloc(strlen(token) + 1);
        if (fds[0]) strcpy(fds[0], token);
      }
    } else if (strcmp(token, ">") == 0 || strcmp(token, "1>") == 0) {
      // output redirect
      token = strtok(NULL, " \t\n");
      if (token) {
        fds[1] = (char*)malloc(strlen(token) + 1);
        if (fds[1]) strcpy(fds[1], token);
      }
    } else if (strcmp(token, "2>") == 0) {
      // error redirect
      token = strtok(NULL, " \t\n");
      if (token) {
        fds[2] = (char*)malloc(strlen(token) + 1);
        if (fds[2]) strcpy(fds[2], token);
      }
    } else {
      // no redirect
      (*argv)[ind] = (char*)malloc(strlen(token) + 1);
      if (!(*argv)[ind]) return 1;

      strcpy((*argv)[ind], token);
      ind++;
    }
    token = strtok(NULL, " \t\n");
  }
  (*argv)[ind] = NULL;

  return 0;
}

// function that takes a command line argument and fills struct
int fill(struct Cmd* cmd, char* line) {
  // initialize to NULL
  cmd->cmd1argv = NULL;
  cmd->cmd2argv = NULL;

  for (int i = 0; i < 3; i++) {
    cmd->cmd1_fds[i] = NULL;
    cmd->cmd2_fds[i] = NULL;
  }

  // check for pipe
  char* idx = strchr(line, '|');
  if (idx) {
    size_t first_len = idx - line;
    size_t second_len = strlen(idx + 1);

    char* first = (char*)malloc(first_len + 1);
    char* second = (char*)malloc(second_len + 1);

    if (!first || !second) {
      // allocation failure
      free(first);
      free(second);
      return 1;
    }

    strncpy(first, line, first_len);
    first[first_len] = '\0';
    strcpy(second, idx + 1);

    if (parseCommand(first, &cmd->cmd1argv, cmd->cmd1_fds) != 0) {
      free(first);
      free(second);
      return 1;
    }

    if (parseCommand(second, &cmd->cmd2argv, cmd->cmd2_fds) != 0) {
      free(first);
      free(second);
      return 1;
    }
    free(first);
    free(second);

  } else {
    char* line_copy = strdup(line);
    if (!line_copy) return 1;
    if (parseCommand(line_copy, &cmd->cmd1argv, cmd->cmd1_fds) != 0) {
      free(line_copy);
      return 1;
    }
    free(line_copy);
  }
  return 0;
}

// helper function to free cmd
void freeCmd(struct Cmd* cmd) {
  if (cmd->cmd1argv) {
    for (int i = 0; cmd->cmd1argv[i] != NULL; i++) {
      free(cmd->cmd1argv[i]);
    }
    free(cmd->cmd1argv);
  }

  if (cmd->cmd2argv) {
    for (int i = 0; cmd->cmd2argv[i] != NULL; i++) {
      free(cmd->cmd2argv[i]);
    }
    free(cmd->cmd2argv);
  }

  for (int i = 0; i < 3; i++) {
    free(cmd->cmd1_fds[i]);
    free(cmd->cmd2_fds[i]);
  }
}

// print function for testing
void printCmd(struct Cmd* cmd) {
  printf("cmd1_args: [");
  if (cmd->cmd1argv) {
    for (int i = 0; cmd->cmd1argv[i] != NULL; i++) {
      printf("\"%s\", ", cmd->cmd1argv[i]);
    }
  }
  printf("NULL]\n");

  printf("cmd2_args: ");
  if (cmd->cmd2argv) {
    printf("[");
    for (int i = 0; cmd->cmd2argv[i] != NULL; i++) {
      printf("\"%s\", ", cmd->cmd2argv[i]);
    }
    printf("NULL]\n");
  } else {
    printf("NULL\n");
  }

  printf("\ncmd1_fds[0]: %s\n", cmd->cmd1_fds[0] ? cmd->cmd1_fds[0] : "NULL");
  printf("cmd1_fds[1]: %s\n", cmd->cmd1_fds[1] ? cmd->cmd1_fds[1] : "NULL");
  printf("cmd1_fds[2]: %s\n", cmd->cmd1_fds[2] ? cmd->cmd1_fds[2] : "NULL");

  printf("\ncmd2_fds[0]: %s\n", cmd->cmd2_fds[0] ? cmd->cmd2_fds[0] : "NULL");
  printf("cmd2_fds[1]: %s\n", cmd->cmd2_fds[1] ? cmd->cmd2_fds[1] : "NULL");
  printf("cmd2_fds[2]: %s\n", cmd->cmd2_fds[2] ? cmd->cmd2_fds[2] : "NULL");
}

// int main() {
//   struct Cmd cmd;

//   // Test 1: Plain command
//   printf("Test 1: ls -l\n");
//   char test1[] = "ls -l";
//   fill(&cmd, test1);
//   printCmd(&cmd);
//   freeCmd(&cmd);
//   printf("\n---\n\n");

//   // Test 2: Pipe only
//   printf("Test 2: ls | sort\n");
//   char test2[] = "ls | sort";
//   fill(&cmd, test2);
//   printCmd(&cmd);
//   freeCmd(&cmd);
//   printf("\n---\n\n");

//   // Test 3: Redirects only
//   printf("Test 3: ls -l 1> out.txt 2> error.txt\n");
//   char test3[] = "ls -l 1> out.txt 2> error.txt";
//   fill(&cmd, test3);
//   printCmd(&cmd);
//   freeCmd(&cmd);
//   printf("\n---\n\n");

//   // Test 4: Combined
//   printf("Test 4: grep -i blah < input.txt | sort 1> output.txt\n");
//   char test4[] = "grep -i blah < input.txt | sort 1> output.txt";
//   fill(&cmd, test4);
//   printCmd(&cmd);
//   freeCmd(&cmd);

//   return 0;
// }