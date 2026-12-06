#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  int fd[2];

  // Create the pipe before creating the child.
  if (pipe(fd) == -1) {
    perror("pipe");
    return EXIT_FAILURE;
  }

  pid_t pid = fork();

  if (pid < 0) {
    perror("fork");
    close(fd[0]);
    close(fd[1]);
    return EXIT_FAILURE;
  }

  if (pid == 0) {
    // CHILD: only needs the write end.
    close(fd[0]);

    int64_t result = 42;

    ssize_t n = write(fd[1], &result, sizeof(result));

    close(fd[1]);

    if (n != (ssize_t)sizeof(result)) {
      _exit(EXIT_FAILURE);
    }

    _exit(EXIT_SUCCESS);
  }

  // PARENT: only needs the read end.
  close(fd[1]);

  int64_t received;
  ssize_t n = read(fd[0], &received, sizeof(received));

  close(fd[0]);

  int status;

  if (waitpid(pid, &status, 0) == -1) {
    perror("waitpid");
    return EXIT_FAILURE;
  }

  if (n != (ssize_t)sizeof(received) || !WIFEXITED(status) ||
      WEXITSTATUS(status) != EXIT_SUCCESS) {
    fprintf(stderr, "Communication failed\n");
    return EXIT_FAILURE;
  }

  printf("Child sent: %" PRId64 "\n", received);

  return EXIT_SUCCESS;
}
