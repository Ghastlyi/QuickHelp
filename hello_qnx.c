#include <stdio.h>
#include <unistd.h>
#include <sys/neutrino.h>

int main(void) {
    printf("QuickHelp online! Running on QNX PID: %d\n", getpid());
    return 0;
}