/**
 * Recreation of cat function that works on multiple inputs, including piping.
 *
 * @author Allison Liao
 * @date February 4, 2026
 */

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char** argv) {
  int fd;
  if (argc == 1) {
    // take piped file input
    fd = 0;
  } else {
    // multiple inputs from args that are files
    fd = open(argv[1], O_RDONLY);
    argv++;
    if (fd != -1) {
      while (*argv) {
        fd = open(*argv++, O_RDONLY);
        if (fd == -1) {
          write(STDERR_FILENO, "couldn't open file\n", 19);
          return 1;
        }

        char curr[128];
        ssize_t bytes_read;
        while ((bytes_read = read(fd, curr, sizeof(curr))) > 0) {
          write(STDOUT_FILENO, curr, bytes_read);
        }
        close(fd);
      }

      return 0;
    } else {
      // take text input from stdin
      argv++;  // skip program call
      while (*argv) {
        size_t len = strlen(*argv);
        write(STDOUT_FILENO, *argv, len);
        write(STDOUT_FILENO, " ", 1);
        argv++;
      }
      return 0;
    }
  }

  char curr[128];
  ssize_t bytes_read;
  while ((bytes_read = read(fd, curr, sizeof(curr))) > 0) {
    write(STDOUT_FILENO, curr, bytes_read);
  }

  if (fd != STDIN_FILENO) {
    close(fd);
  }

  return 0;
}
