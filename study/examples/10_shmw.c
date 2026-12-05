/* In-class example: write an int to POSIX shared memory /shm. */
#define _XOPEN_SOURCE 500
#include <stddef.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>

int main(void) {
    int fd = shm_open("/shm", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);
    size_t size = sizeof(int);
    ftruncate(fd, size);
    int *p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    *p = 3;
    return 0;
}
