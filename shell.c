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
#include <signal.h>

#include "parser.c"

#define ANSI_COLOR_CAT "\x1b[38;5;208m"
#define ANSI_COLOR_PROMPT "\x1b[34m"
#define ANSI_COLOR_ERROR "\x1b[31m"
#define ANSI_COLOR_INPUT "\x1b[0m"

#define PATH_MAX 128
#define MAX_JOBS 64

// job table
typedef enum { RUNNING, STOPPED, DONE } JobState;
pid_t job_pids[MAX_JOBS];
JobState job_states[MAX_JOBS];
char job_cmds[MAX_JOBS][256];
int num_jobs = 0;

int add_job(pid_t pid, const char* cmd, JobState state) {
  for (int i = 0; i < MAX_JOBS; i++) {
    if (job_states[i] == DONE || job_pids[i] == 0) {
      job_pids[i] = pid;
      job_states[i] = state;
      strncpy(job_cmds[i], cmd, 255);
      if (i >= num_jobs) num_jobs = i + 1;
      return i + 1;
    }
  }
  return -1;  // full
}

int find_job_by_num(int job_num) {
  int i = job_num - 1;
  if (i < 0 || i >= num_jobs || job_pids[i] == 0) return -1;
  return i;
}

void remove_job(int i) {
  job_pids[i] = 0;
  job_states[i] = DONE;
  job_cmds[i][0] = '\0';
}

void sigchild_handler(int sig) {
  int status;
  pid_t pid;
  while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0) {
    for (int i = 0; i < num_jobs; i++) {
      if (job_pids[i] == pid) {
        if (WIFSTOPPED(status)) {
          job_states[i] = STOPPED;
        } else {
          printf("\n[%d] Done\t%s\n", i + 1, job_cmds[i]);
          remove_job(i);
        }
        break;
      }
    }
  }
}

int main() {
  memset(job_pids, 0, sizeof(job_pids));
  memset(job_states, 0, sizeof(job_states));  // DONE
  memset(job_cmds, 0, sizeof(job_cmds));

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

  setpgid(0, 0);
  tcsetpgrp(STDIN_FILENO, getpid());
  signal(SIGTSTP, SIG_IGN);
  signal(SIGTTIN, SIG_IGN);
  signal(SIGTTOU, SIG_IGN);
  signal(SIGCHLD, sigchild_handler);

  while ((line = readline(prompt)) != NULL) {
    printf(ANSI_COLOR_INPUT);
    if (strlen(line) == 0) {
      free(line);
      continue;
    }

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

    if (strcmp(cmd.cmd1argv[0], "jobs") == 0) {
      for (int i = 0; i < num_jobs; i++) {
        if (job_pids[i] != 0) {
          if (job_states[i] == RUNNING) {
            char* s = "Running";
            printf("[%d]  %-10s %s\n", i + 1, s, job_cmds[i]);
          } else {
            char* s = "Stopped";
            printf("[%d]  %-10s %s\n", i + 1, s, job_cmds[i]);
          }
        }
      }
      freecmd(&cmd);
      free(line);
      continue;
    }

    if (strcmp(cmd.cmd1argv[0], "fg") == 0) {
      if (!cmd.cmd1argv[1] || cmd.cmd1argv[1][0] != '%') {
        fprintf(stderr, "fg: usage: fg %%<job_num>\n");
      } else {
        int job_num = atoi(cmd.cmd1argv[1] + 1);
        int i = find_job_by_num(job_num);
        if (i < 0) {
          fprintf(stderr, "fg: no such job\n");
        } else {
          printf("%s\n", job_cmds[i]);
          tcsetpgrp(STDIN_FILENO, job_pids[i]);
          kill(-job_pids[i], SIGCONT);
          job_states[i] = RUNNING;
          int status;
          waitpid(job_pids[i], &status, WUNTRACED);
          tcsetpgrp(STDIN_FILENO, getpgrp());
          if (WIFSTOPPED(status)) {
            job_states[i] = STOPPED;
            printf("\n[%d]+ Stopped\t%s\n", job_num, job_cmds[i]);
          } else {
            remove_job(i);
          }
        }
      }
      freecmd(&cmd);
      free(line);
      continue;
    }

    if (strcmp(cmd.cmd1argv[0], "bg") == 0) {
      if (!cmd.cmd1argv[1] || cmd.cmd1argv[1][0] != '%') {
        fprintf(stderr, "bg: usage: bg %%<job_num>\n");
      } else {
        int job_num = atoi(cmd.cmd1argv[1] + 1);
        int i = find_job_by_num(job_num);
        if (i < 0) {
          fprintf(stderr, "bg: no such job\n");
        } else if (job_states[i] != STOPPED) {
          fprintf(stderr, "bg: job already running\n");
        } else {
          job_states[i] = RUNNING;
          kill(-job_pids[i], SIGCONT);
          printf("[%d]+ %s &\n", job_num, job_cmds[i]);
        }
      }
      freecmd(&cmd);
      free(line);
      continue;
    }

    if (strcmp(cmd.cmd1argv[0], "kill") == 0) {
      int sig = SIGTERM;
      int arg_idx = 1;
      if (cmd.cmd1argv[1] && strcmp(cmd.cmd1argv[1], "-9") == 0) {
        sig = SIGKILL;
        arg_idx = 2;
      }
      if (!cmd.cmd1argv[arg_idx] || cmd.cmd1argv[arg_idx][0] != '%') {
        fprintf(stderr, "kill: usage: kill [-9] %%<job_num>\n");
      } else {
        int job_num = atoi(cmd.cmd1argv[arg_idx] + 1);
        int i = find_job_by_num(job_num);
        if (i < 0)
          fprintf(stderr, "kill: no such job\n");
        else
          kill(-job_pids[i], sig);
      }
      freecmd(&cmd);
      free(line);
      continue;
    }

    // set cmd 1 streams
    int istream1 = STDIN_FILENO;
    int ostream1 = STDOUT_FILENO;
    int estream1 = STDERR_FILENO;

    istream1 ? cmd.cmd1_fds[0] : cmd.cmd1_fds[0];  // input
    ostream1 ? cmd.cmd1_fds[1] : cmd.cmd1_fds[1];  // output
    estream1 ? cmd.cmd1_fds[2] : cmd.cmd1_fds[2];  // error

    if (cmd.cmd2argv) {
      // there is a second (piped) command
      int pipefd[2];
      pipe(pipefd);

      // set cmd 2
      int istream2 = STDIN_FILENO;
      int ostream2 = STDOUT_FILENO;
      int estream2 = STDERR_FILENO;

      istream2 ? cmd.cmd2_fds[0] : cmd.cmd2_fds[0];  // input
      ostream2 ? cmd.cmd2_fds[1] : cmd.cmd2_fds[1];  // output
      estream2 ? cmd.cmd2_fds[2] : cmd.cmd2_fds[2];  // error

      pid_t pid1 = fork();
      if (pid1 == 0) {
        setpgid(0, 0);

        // child process
        dup2(pipefd[1], 1);  // stdout -> pipe out
        close(pipefd[0]);
        close(pipefd[1]);
        if (cmd.cmd1_fds[0]) {
          int fd = open(cmd.cmd1_fds[0], O_RDONLY);
          // check for bad fd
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
      setpgid(pid1, pid1);

      pid_t pid2 = fork();
      if (pid2 == 0) {
        setpgid(0, pid1);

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
      setpgid(pid2, pid1);

      close(pipefd[0]);
      close(pipefd[1]);
      // wait(NULL);
      // wait(NULL);

      if (cmd.bg) {
        int jnum = add_job(pid1, line, RUNNING);
        printf("[%d] %d\n", jnum, pid1);
      } else {
        tcsetpgrp(STDIN_FILENO, pid1);
        int stat;
        waitpid(pid1, &stat, WUNTRACED);
        waitpid(pid2, &stat, WUNTRACED);
        tcsetpgrp(STDIN_FILENO, getpgrp());
      }

    } else {
      pid_t pid = fork();
      if (pid == 0) {
        setpgid(0, 0);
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
        setpgid(pid, pid);
        if (cmd.bg) {
          int jnum = add_job(pid, line, RUNNING);
          printf("[%d] %d\n", jnum, pid);
        } else {
          tcsetpgrp(STDIN_FILENO, pid);
          int status;
          waitpid(pid, &status, WUNTRACED);
          // int signal = WTERMSIG(status);
          tcsetpgrp(STDIN_FILENO, getpgrp());
          if (WIFSTOPPED(status)) {
            int jnum = add_job(pid, line, STOPPED);
            printf("\n[%d]+ Stopped\t%s\n", jnum, line);
          } else if (WIFSIGNALED(status)) {
            printf(ANSI_COLOR_ERROR
                   "abnormal termination: %s\n" ANSI_COLOR_PROMPT,
                   strsignal(WTERMSIG(status)));
            if (WCOREDUMP(status)) printf("core dumped\n");
          }
        }
      }
    }
    freecmd(&cmd);

    free(line);
  }
  return 0;
}
