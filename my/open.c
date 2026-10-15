#include <stdio.h>
#include <fcntl.h>
#include <errno.h>

int main() {
	int fd = open("./yeets.txt", O_RDONLY);

	if (fd == -1) {
		printf("error on open: %d\n", errno);
		return 1;
	}

	printf("%d\n", fd);

	return 0;
}
