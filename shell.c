/**
 * Implementation of simple shell, spawning children to handle terminal
 * commands.
 *
 * @author Allison Liao
 * @date February 4, 2026
 */

#include <fcntl.h>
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
      if (strcmp(cmd.cmd1argv[0], "cd") == 0) {
        if (chdir(cmd.cmd1argv[1]) != 0) {
          perror("chdir failed");
        } else {
          getcwd(cwd, sizeof(cwd));
          snprintf(prompt, sizeof(prompt),
                   ANSI_COLOR_PROMPT "%s 🦭.. " ANSI_COLOR_INPUT, cwd);
        }
        freecmd(&cmd);
        free(line);
        continue;
      }

      // set cmd 1 streams
      int istream1 = STDIN_FILENO;
      int ostream1 = STDOUT_FILENO;
      int estream1 = STDERR_FILENO;

      istream1 ? cmd.cmd1_fds[0] : cmd.cmd1_fds[0]; // input
      ostream1 ? cmd.cmd1_fds[1] : cmd.cmd1_fds[1]; // output
      estream1 ? cmd.cmd1_fds[2] : cmd.cmd1_fds[2]; // error

      if (cmd.cmd2argv) {
        // there is a second (piped) command
        int pipefd[2];
        pipe(pipefd);

        // set cmd 2 
        int istream2 = STDIN_FILENO;
        int ostream2 = STDOUT_FILENO;
        int estream2 = STDERR_FILENO;

        istream2 ? cmd.cmd2_fds[0] : cmd.cmd2_fds[0]; // input
        ostream2 ? cmd.cmd2_fds[1] : cmd.cmd2_fds[1]; // output
        estream2 ? cmd.cmd2_fds[2] : cmd.cmd2_fds[2]; // error


        if (fork() == 0) {
          // child process
          dup2(pipefd[1], 1);  // stdout -> pipe out
          close(pipefd[0]);
          close(pipefd[1]);
          if (cmd.cmd1_fds[0]) {
            int fd = open(cmd.cmd1_fds[0], O_RDONLY);
            dup2(fd, istream1);  // stdin -> input file
            close(fd);
          }
          if (cmd.cmd1_fds[2]) {
            // stderr redirect
            int fd = open(cmd.cmd1_fds[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, estream1);  // stderr -> error file
            close(fd);
          }
          execvp(cmd.cmd1argv[0], cmd.cmd1argv);
          exit(1);
        }

        if (fork() == 0) {
          dup2(pipefd[0], 0);
          close(pipefd[0]);
          close(pipefd[1]);
          if (cmd.cmd2_fds[1]) {
            // stdout redirect
            int fd = open(cmd.cmd2_fds[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, ostream2);
            close(fd);
          }
          if (cmd.cmd2_fds[2]) {
            // stderr redirect
            int fd = open(cmd.cmd2_fds[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, estream2);
            close(fd);
          }
          execvp(cmd.cmd2argv[0], cmd.cmd2argv);
          exit(1);
        }
        close(pipefd[0]);
        close(pipefd[1]);
        wait(NULL);
        wait(NULL);
      } else {
        pid_t pid = fork();
        if (pid == 0) {
          // child process
          if (cmd.cmd1_fds[0]) {
            // stdin redirect
            int fd = open(cmd.cmd1_fds[0], O_RDONLY);
            dup2(fd, istream1);
            close(fd);
          }
          if (cmd.cmd1_fds[1]) {
            // stdout redirect
            int fd = open(cmd.cmd1_fds[1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, ostream1);
            close(fd);
          }
          if (cmd.cmd1_fds[2]) {
            // stderr redirect
            int fd = open(cmd.cmd1_fds[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, estream1);
            close(fd);
          }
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
      }
      freecmd(&cmd);
    }
    free(line);
  }
  return 0;
}
