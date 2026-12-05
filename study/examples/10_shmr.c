/* In-class example: read an int from POSIX shared memory /shm. */
#include <stdio.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>

int main(void) {
    int fd = shm_open("/shm", O_RDWR, 0);
    size_t size = sizeof(int);
    int *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    printf("%d\n", *p);
    return 0;
}
