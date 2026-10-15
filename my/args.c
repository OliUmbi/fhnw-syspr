#include <stdio.h>

int main(int argc, char *argv[]) {

	printf("number of arguments: %d\n", argc);


	for (int i = 1; i < argc; i++) {

		char* arg = argv[i];

		for (char* j = arg; *j != '\0'; j++) {
			if (*j < 'a' || *j > 'z') {
				printf("invalid argument: %c\n", *j);
			}
		}

		printf("argument %d: %s\n", i, arg);
	}

	return 0;
}
