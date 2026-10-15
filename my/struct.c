#include <stdio.h>

struct item {
	int data;
};

void yeet() {
	printf("asdfasdf");
}

int main() {
	struct item i = { 5 };

	struct item *p = &i;

	printf("%d\n", (*p).data);
	printf("%d\n", p->data);

	struct item **k = &p;
	printf("%d\n", (**k).data);
	printf("%d\n", (*k)->data);

	yeet();

	return 0;
}

