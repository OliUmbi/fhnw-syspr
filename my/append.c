#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[]) {
	if (argc != 3) {
		printf("[USAGE]: copy <file> <text>\n");
		return 1;
	}

	int fd = open(argv[1], O_WRONLY);
	if (fd == -1) {
		printf("[ERROR]: cannot open file, error code: %d\n", errno);
		return 1;
	}

	char *text = argv[2];
	int len = strlen(text);

	lseek(fd, 0, SEEK_END);
	write(fd, text, len);

	close(fd);

	return 0;
}
