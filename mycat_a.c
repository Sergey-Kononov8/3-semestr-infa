#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#define BUF_SIZE 1024

int copy(int fd) {
	char buf[BUF_SIZE];
	ssize_t n;

	while ((n = read (fd, buf, BUF_SIZE)) > 0) {
		if (write(1, buf, n) < 0) {
			perror("write");
			return -1;
		}
	}

	if (n < 0) {
		perror ("read");
		return -1;
	}
	return 0;
}
	
int main (int argc, char *argv[]) {
	int fd = 0;
	
	if (argc == 1)
		return copy(0) < 0 ? 1 : 0;

int main (int argc, char *argv[]) {
	char buf[BUF_SIZE];
	ssize_t n;
	int fd = 0;

	if (argc == 1) {
		while ((n = read (0, buf, BUF_SIZE)) > 0) 
			if (write (1, buf, n) < 0) {
				perror ("write");
				return 1;
			}
		if (n < 0) {
			perror ("read");
			return 1;
		}
		return 0;
	}

	for (int i = 1; i < argc; i++) {
		fd = open(argv[i], O_RDONLY);
		if (fd < 0) {
			perror (argv[i]);
			return 1;
		}
		while ((n = read (fd, buf, BUF_SIZE)) > 0)
			if (write (1, buf, n) < 0) {
				perror ("write");
				close(fd);
				return 1;
			}
		if (n < 0) {
			perror(argv[i]);
			close(fd);
			return 1;
		}
		
	close (fd);
	}
	return 0;
}
	
