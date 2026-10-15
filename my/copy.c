#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	if (argc != 3) {
		printf("[USAGE]: copy <source> <destination>\n");
		return 1;
	}

	int source = open(argv[1], O_RDONLY);
	if (source == -1) {
		printf("[ERROR]: cannot open source, error code: %d\n", errno);
		return 1;
	}

	int destination = open(argv[2], O_WRONLY | O_CREAT, S_IRUSR | S_IWUSR);
        if (destination == -1) {
                printf("[ERROR]: cannot open/create destination, error code: %d\n", errno);
                return 1;
        }

	int len = 32;
	char buf[len];
	int r = 0;

	do {
		r = read(source, buf, len);

		int w = write(destination, buf, r);
		if (w == -1) {
			printf("[ERROR]: cannot write to destination, error code: %d\n", errno);
		}
	} while(r != 0);

	close(source);
	close(destination);

	return 0;
}
