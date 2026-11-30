/*
 * nice_test.c - CFS 가중치(weight) 검증 실험
 * 같은 CPU에 고정한 두 스레드(nice 0, nice 5)가 CPU를 어떻게 나누는지 측정한다.
 * 이론값: nice 0 = 1024 / (1024 + 335) = 75.3 %, nice 5 = 24.7 %
 *
 * 빌드: gcc nice_test.c -o nice_test -pthread
 * 실행: ./nice_test [실행 시간(초), 기본 10]
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <sys/resource.h>
#include <sys/syscall.h>

static int duration = 10;
static pthread_barrier_t start_barrier;

struct worker {
    int nice_value;
    pid_t tid;
    double cpu_sec;
};

static double now_sec(clockid_t clk)
{
    struct timespec ts;
    clock_gettime(clk, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void *worker_main(void *arg)
{
    struct worker *w = arg;
    cpu_set_t set;

    w->tid = (pid_t)syscall(SYS_gettid);

    /* 두 스레드를 같은 CPU(0번)에 고정: 같은 런큐에서 경쟁하게 함 */
    CPU_ZERO(&set);
    CPU_SET(0, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0)
        perror("sched_setaffinity");

    /* 스레드별 nice 값 설정 (리눅스에서는 tid 단위로 적용됨) */
    if (setpriority(PRIO_PROCESS, w->tid, w->nice_value) != 0)
        perror("setpriority");

    pthread_barrier_wait(&start_barrier);

    double end = now_sec(CLOCK_MONOTONIC) + duration;
    volatile unsigned long x = 0;
    while (now_sec(CLOCK_MONOTONIC) < end)
        for (int i = 0; i < 100000; i++)
            x++;

    w->cpu_sec = now_sec(CLOCK_THREAD_CPUTIME_ID);
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc > 1)
        duration = atoi(argv[1]);

    struct worker w[2] = { { .nice_value = 0 }, { .nice_value = 5 } };
    pthread_t th[2];

    pthread_barrier_init(&start_barrier, NULL, 2);
    printf("CFS weight test: %d s, both threads pinned to CPU 0\n", duration);

    for (int i = 0; i < 2; i++)
        pthread_create(&th[i], NULL, worker_main, &w[i]);
    for (int i = 0; i < 2; i++)
        pthread_join(th[i], NULL);

    double total = w[0].cpu_sec + w[1].cpu_sec;
    printf("\n%-8s %-8s %-12s %-10s %-10s\n", "nice", "tid", "CPU time(s)", "measured", "theory");
    printf("%-8d %-8d %-12.3f %-9.1f%% %-9.1f%%\n", w[0].nice_value, w[0].tid,
           w[0].cpu_sec, 100.0 * w[0].cpu_sec / total, 100.0 * 1024 / (1024 + 335));
    printf("%-8d %-8d %-12.3f %-9.1f%% %-9.1f%%\n", w[1].nice_value, w[1].tid,
           w[1].cpu_sec, 100.0 * w[1].cpu_sec / total, 100.0 * 335 / (1024 + 335));
    printf("\nCPU time ratio (nice0 / nice5): %.2f  (theory: 1024 / 335 = 3.06)\n",
           w[0].cpu_sec / w[1].cpu_sec);
    return 0;
}
