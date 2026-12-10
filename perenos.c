#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

int main () {
	int fd[2];
	pid_t pid;
	char buffer[64];

	if (pipe(fd) == -1) { //проверка
		perror("pipe");
		return 1;
	}

	int pid = fork();

	if (pid < 0) {
		perror ("fork");
		return 1;
	}

	if (pid == 0) { //дочерний процесс
		close(fd[0]);
		const char msg = "Hello world!";
		write (fd[1], msg, strlen(msg) + 1);
		close(fd[1]);
		_exit(0);
	} else { //родительский процесс
		close(fd[1]);
		int bytes_read = read (fd[0], buufer, sizeof(buffer) - 1);
		if (bytes_read > 0) {
			buffer[bytes_read] = '\0'
		}
		printf ("Родитель получил : %s\n", buffer);
		close(fd[0]);
		wait(NULL);
	}
	return 0;
}

