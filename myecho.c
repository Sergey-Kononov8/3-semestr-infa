#include <stdio.h>
#include <string.h>

int main (int ac, char * av[]) {
	for (int i = 0; i < ac; i++){
		if (strcmp(av[i], "-n") == 0)
			
		printf ("%s", av[i]);
	printf("\n");
	}
}
