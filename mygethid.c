#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
	
	int n;
	printf("n = ");
	scanf ("%d", &n);

	printf("Родитель: PID = %d, PPID = %d\n", getpid(), getppid());
	fflush(stdout);

	for (int i = 0; i < n; i++) {
		pid_t pid = fork();

		if (pid == 0) {
			printf("Потомок: PID = %d, PPID = %d\n", getpid(), getppid());
			_exit(0);
			
		}
	}
	for (int i = 0; i < n; i++)
		wait(NULL);

	return 0;
}
