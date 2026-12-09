// Regression: mmap and munmap get the address space's lock while four
// threads loop without system calls.
//
// Each looping thread drops its read hold at the timer and takes it again
// at once. With three or more of them the read holds overlap, and a writer
// retrying trywrlock never found the lock free.
//
// Usage: mmap-busy-threads
// Prints "PASS" or "FAIL ...". Exit status 0 on pass.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#define THREADS 4
#define MAPS 64

static atomic_int running;
static atomic_int stop;

static long now_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

// No system calls: loops until told to stop, or for at most 10 s.
static void *spin(void *unused) {
    (void) unused;
    long until = now_ms() + 10000;
    atomic_fetch_add(&running, 1);
    unsigned long count = 0;
    while (!atomic_load_explicit(&stop, memory_order_relaxed)) {
        count++;
        if ((count & 0xfffff) == 0 && now_ms() > until)
            break;
    }
    return (void *) count;
}

int main(void) {
    long page = sysconf(_SC_PAGESIZE);
    pthread_t threads[THREADS];
    long start = now_ms();
    for (int i = 0; i < THREADS; i++)
        pthread_create(&threads[i], NULL, spin, NULL);
    while (atomic_load(&running) < THREADS)
        usleep(1000);
    for (int i = 0; i < MAPS; i++) {
        char *p = mmap(NULL, page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) {
            printf("FAIL mmap\n");
            return 1;
        }
        p[0] = 1;
        munmap(p, page);
    }
    long took = now_ms() - start;
    atomic_store(&stop, 1);
    for (int i = 0; i < THREADS; i++)
        pthread_join(threads[i], NULL);

    if (took > 3000) {
        printf("FAIL %d threads and %d mmap/munmap pairs took %ld ms\n", THREADS, MAPS, took);
        return 1;
    }
    printf("PASS\n");
    return 0;
}
