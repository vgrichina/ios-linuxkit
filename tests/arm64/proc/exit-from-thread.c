// A thread other than the main thread ends the process with exit(3) while a
// forked child still runs. Run as init, the emulator must exit with status 3.
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

static void *worker(void *arg) {
    (void) arg;
    usleep(100000);
    exit(3);
}

int main(void) {
    pid_t pid = fork();
    if (pid < 0)
        return 10;
    if (pid == 0) {
        sleep(60);
        _exit(0);
    }
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL) != 0)
        return 11;
    for (;;)
        pause();
}
