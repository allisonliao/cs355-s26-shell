#include <errno.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "parser.c"

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_GREEN "\x1b[32m"
#define ANSI_COLOR_YELLOW "\x1b[33m"
#define ANSI_COLOR_BLUE "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN "\x1b[36m"
#define ANSI_COLOR_RESET "\x1b[0m"

#define ANSI_COLOR_ORANGE "\x1b[38;5;208m"

#define PATH_MAX 128

int main() {
  printf(ANSI_COLOR_ORANGE "%s" ANSI_COLOR_RESET,
         "           |\\      _,,,---,,_      \n"
         "  simple   /,`.-'`'    -.  ;-;;,_   \n"
         "   shell  |,4-  ) )-,_. ,\\ (  `'-' \n"
         "         '---''(_/--'  `-'\\_)      \n");

  char cwd[PATH_MAX];
  char* line;

  getcwd(cwd, sizeof(cwd));
  if (!cwd) return 1;
  char prompt[PATH_MAX + 3];
  strcpy(prompt, cwd);
  strcat(prompt, " 🦭.. ");
  
  while ((line = readline(prompt)) != NULL) {
    if (strlen(line) != 0) {
      add_history(line);
      struct Cmd cmd;
      fill(&cmd, line);
      if (strcmp(cmd.cmd1argv[0], "exit") == 0) {
        return 0;
      }
      pid_t pid = fork();
      if (pid == 0) {
        if (execvp(cmd.cmd1argv[0], cmd.cmd1argv) == -1) {
          printf(ANSI_COLOR_RED "command not found 🐴\n" ANSI_COLOR_RESET);
          exit(1);
        }
        exit(0);
      } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);

        if (WIFSIGNALED(status)) {
          int signal = WTERMSIG(status);
          printf(ANSI_COLOR_RED "abnormal termination: %s 🐴\n" ANSI_COLOR_RESET, strsignal(signal));
          if (WCOREDUMP(status)) {
            printf("core dumped\n");
          }
        }
      }
    }
  }
  return 0;
}
