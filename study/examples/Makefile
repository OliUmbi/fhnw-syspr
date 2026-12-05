CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra
LDLIBS  =

BINS = \
  08_pipe 08_sync 08_shell \
  09_stream_server_skeleton 09_stream_client_skeleton \
  09_stream_server_un 09_stream_client_un \
  09_stream_server_in 09_http_client_in 09_unix_dgram_echo \
  10_mq_open 10_mq_send 10_mq_recv \
  10_sem 10_semproc 10_car 10_parking \
  10_shmw 10_shmr \
  11_time 11_tm 11_mk 11_strf 11_times 11_alarm

# POSIX message queues / shared memory on older glibc
10_mq_open 10_mq_send 10_mq_recv 10_shmw 10_shmr: LDLIBS += -lrt
# threads and semaphores
10_sem 10_semproc 10_car 10_parking: LDLIBS += -pthread

all: $(BINS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f $(BINS) *.o

.PHONY: all clean
