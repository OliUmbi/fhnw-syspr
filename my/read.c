#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	if (argc != 2) {
		printf("[USAGE]: read <file>\n");
		return 1;
	}

	int fd = open(argv[1], O_RDONLY);
	if (fd == -1) {
		printf("[ERROR]: cannot open file, error code: %d\n", errno);
		return 1;
	}

	int len = 4096;
	char buf[len];
	int r = 0;

	do {
		r = read(fd, buf, len);

		int w = write(STDOUT_FILENO, buf, r);
		if (w == -1) {
			printf("[ERROR]: cannot write to stdout, error code: %d\n", errno);
		}
	} while(r != 0);

	int c = close(fd);
	if (c == -1) {
		printf("[ERROR]: failed to close file, error code: %d\n", errno);
	}

	return 0;
}
