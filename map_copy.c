#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <string.h>

int main (int argc, char *argv[]) {
	int src = open (argv[1], O_RDONLY);

	struct stat st;

	fstat(src, &st);

	off_t size = st.st_size;

	int dst = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0666);
	
	if (size == 0) {
		close(src);
		close(dst);
		return 0;
	}

	if (ftruncate (dst, size) < 0) {
		close(src);
		close(dst);
		return 1;
	}
	
	char *s = mmap (NULL, size, PROT_READ, MAP_PRIVATE, src, 0);
	char *d = mmap (NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, dst, 0);
	
	memcpy (d, s, size);

	munmap (s, size);
	munmap (d, size);
	close (src);
	close (dst);

	return 0;
}

