#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
  FILE* file;
  if (argc == 1) {
    // take piped file input
    file = stdin;

  } else if ((file = fopen(argv[1], "r"))) {
    // multiple inputs from args that are files
    argv++;
    while (*argv) {
      file = fopen(*argv++, "r");
      if (!file) { 
        printf("couldn't open file\n");
        return 1;
      }

      char curr[128];
      while ((fgets(curr, 128, file)) != NULL) {
        printf("%s", curr);
      }
      fclose(file);
    }
    return 0;
  } else {
    // take text input from stdin
    argv++;  // skip program call
    while (*argv) {
      printf("%s ", *argv);
      argv++;
    }
    return 0;
  }

  if (!file) {
    printf("couldn't open file2\n");
    return 1;
  }

  char curr[128];
  while ((fgets(curr, 128, file)) != NULL) {
    printf("%s", curr);
  }

  fclose(file);
  return 0;
}
