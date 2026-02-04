/**
 * Implementation of simple shell, spawning children to handle terminal
 * commands.
 *
 * @author Allison Liao
 * @date February 4, 2026
 */

#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "parser.c"

#define ANSI_COLOR_CAT    "\x1b[38;5;208m"
#define ANSI_COLOR_PROMPT "\x1b[34m"
#define ANSI_COLOR_ERROR  "\x1b[31m"
#define ANSI_COLOR_INPUT  "\x1b[0m"

#define PATH_MAX 128

int main() {
  printf(ANSI_COLOR_CAT "%s" ANSI_COLOR_PROMPT,
         "           |\\      _,,,---,,_      \n"
         "  simple   /,`.-'`'    -.  ;-;;,_   \n"
         "   shell  |,4-  ) )-,_. ,\\ (  `'-' \n"
         "         '---''(_/--'  `-'\\_)      \n");

  char cwd[PATH_MAX];
  char* line;

  getcwd(cwd, sizeof(cwd));
  if (!cwd) return 1;
  char prompt[PATH_MAX * 2];
  strcpy(prompt, cwd);
  strcat(prompt, " 🦭.. ");
  snprintf(prompt, sizeof(prompt),
           ANSI_COLOR_PROMPT "%s 🦭.. " ANSI_COLOR_INPUT, cwd);

  while ((line = readline(prompt)) != NULL) {
    printf(ANSI_COLOR_INPUT);
    if (strlen(line) != 0) {
      add_history(line);
      struct cmd cmd;
      fill(&cmd, line);
      if (strcmp(cmd.cmd1argv[0], "exit") == 0) {
        freecmd(&cmd);
        free(line);
        return 0;
      }
      pid_t pid = fork();
      if (pid == 0) {
        if (execvp(cmd.cmd1argv[0], cmd.cmd1argv) == -1) {
          printf(ANSI_COLOR_ERROR "command not found 🐴\n" ANSI_COLOR_PROMPT);
          exit(1);
        }
        exit(0);
      } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);

        if (WIFSIGNALED(status)) {
          int signal = WTERMSIG(status);
          printf(ANSI_COLOR_ERROR
                 "abnormal termination: %s 🐴\n" ANSI_COLOR_PROMPT,
                 strsignal(signal));
          if (WCOREDUMP(status)) {
            printf("core dumped\n");
          }
        }
      }
      freecmd(&cmd);
    }
    free(line);
  }
  return 0;
}
