
# Linux Scheduler - Actual Operation Verification
# 리눅스 스케줄러 실제 동작 확인

## 1. Experiment Objective / 실험 목적

**한국어**

Linux CFS 스케줄러의 실제 동작을 확인하기 위해
멀티스레드 테스트 프로그램을 작성하고 Ftrace를
이용하여 스케줄링 이벤트를 수집하였다.

수집된 데이터를 커널 소스 코드와 비교하여
태스크 선택, 문맥 교환, 태스크 깨우기 및
가상 실행 시간 관리 과정을 분석하였다.

**English**

A multithreaded test program was developed to
observe the actual behavior of the Linux CFS
scheduler using Ftrace.

The collected events were compared with the kernel
source code to analyze task selection, context
switching, task wakeup and virtual runtime management.

## 2. Experimental Environment / 실험 환경

| Item | Configuration |
|---|---|
| Operating System | Ubuntu 20.04 |
| Linux Kernel | 5.4.214 |
| Virtual Machine | VirtualBox |
| Compiler | GCC 9.4.0 |
| Logical CPUs | 2 |
| Scheduler | CFS |
| Tracing Tool | Ftrace |
| Programming Language | C |

### Kernel Configuration / 커널 설정

```text
CONFIG_SCHEDSTATS=y
CONFIG_EVENT_TRACING=y
CONFIG_FTRACE=y
# CONFIG_FUNCTION_TRACER is not set
```

## 3. Test Program / 테스트 프로그램

The program creates three worker threads.
Each thread performs five iterations of CPU
operations followed by a 100 ms sleep.

세 개의 작업 스레드를 생성하고 각 스레드는
CPU 연산과 100ms 수면을 다섯 번 반복한다.

```c
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

void *worker(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < 5; i++) {
        printf("Thread %d: iteration %d\n",
               id, i + 1);

        for (volatile int j = 0;
             j < 10000000; j++);

        usleep(100000);
    }

    return NULL;
}

int main(void)
{
    pthread_t threads[3];
    int ids[3] = {1, 2, 3};

    printf("Scheduler Test Start\n");

    for (int i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL,
                       worker, &ids[i]);
    }

    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Scheduler Test Complete\n");

    return 0;
}
```

### Compilation and Execution / 컴파일 및 실행

```bash
gcc scheduler_test.c -o scheduler_test -pthread
./scheduler_test
```

### Program Flow / 프로그램 흐름

```mermaid
flowchart TD
    A[Start] --> B[Create three threads]
    B --> C[CPU operations]
    C --> D[Sleep for 100 ms]
    D --> E{Five iterations completed?}
    E -->|No| C
    E -->|Yes| F[Thread termination]
    F --> G[pthread_join]
    G --> H[Program completion]
```

## 4. Ftrace Procedure / Ftrace 실험 과정

### Enable scheduling events

```bash
sudo -i
cd /sys/kernel/debug/tracing

echo 0 > tracing_on
echo > trace

echo 1 > events/sched/sched_switch/enable
echo 1 > events/sched/sched_wakeup/enable
echo 1 > events/sched/sched_wakeup_new/enable
echo 1 > events/sched/sched_stat_runtime/enable
```

### Run the experiment

```bash
echo 1 > tracing_on

runuser -u li -- /home/li/scheduler_analysis/scheduler_test

echo 0 > tracing_on

cat trace > /home/li/scheduler_analysis/scheduler_trace.txt
```

### Restore tracing settings

```bash
echo 0 > events/sched/sched_switch/enable
echo 0 > events/sched/sched_wakeup/enable
echo 0 > events/sched/sched_wakeup_new/enable
echo 0 > events/sched/sched_stat_runtime/enable

echo 1 > tracing_on
exit
```

## 5. Data Extraction / 실험 데이터 추출

```bash
grep 'sched_switch:' scheduler_trace.txt | grep -E '(prev_comm|next_comm)=scheduler_test ' > switch_result.txt

grep 'sched_wakeup:' scheduler_trace.txt | grep 'comm=scheduler_test ' > wakeup_result.txt

grep 'sched_wakeup_new:' scheduler_trace.txt | grep 'comm=scheduler_test ' > wakeup_new_result.txt

grep 'sched_stat_runtime:' scheduler_trace.txt | grep 'comm=scheduler_test ' > runtime_result.txt

wc -l switch_result.txt wakeup_result.txt wakeup_new_result.txt runtime_result.txt
```

## 6. Experimental Results / 실험 결과

| Event | Count |
|---|---:|
| sched_switch | 195 |
| sched_wakeup | 16 |
| sched_wakeup_new | 3 |
| sched_stat_runtime | 614 |
| Total | 828 |

- Original trace: 14,205 lines
- Original trace size: approximately 2.0 MB
- Extracted scheduling events: 828

These counts represent recorded events related
to the test program, not individual function
invocation counts.

위 수치는 테스트 프로그램과 관련된 이벤트의
기록 횟수이며 개별 함수의 호출 횟수가 아니다.

## 7. Context Switch Analysis / 문맥 교환 분석

Actual trace:

```text
606.089998: sched_switch:
prev_comm=scheduler_test
prev_pid=2397
prev_prio=120
prev_state=S
next_comm=scheduler_test
next_pid=2399
next_prio=120
```

**한국어**

태스크 2397이 수면 상태로 전환되면서
CPU 0에서 태스크 2399로 문맥 교환이 발생하였다.

**English**

Task 2397 entered an interruptible sleep state,
and a context switch to task 2399 occurred on CPU 0.

```mermaid
flowchart LR
    A[Task 2397 Running] --> B[Task 2397 Sleeping]
    B --> C[Context Switch]
    C --> D[Task 2399 Running]
```

### Related Functions / 관련 함수

- schedule()
- __schedule()
- pick_next_task()
- pick_next_task_fair()
- context_switch()
- dequeue_task_fair()

## 8. New Task Wakeup / 새로운 태스크 깨우기

| Thread ID | Initial Target CPU |
|---|---|
| 2398 | CPU 1 |
| 2399 | CPU 0 |
| 2400 | CPU 1 |

Three sched_wakeup_new events were recorded,
corresponding to the three worker threads.

세 개의 작업 스레드에 대응하는
sched_wakeup_new 이벤트가 기록되었다.

Related function: enqueue_task_fair()

## 9. Task Sleep and Wakeup / 태스크 수면 및 깨우기

Task ID: 2399

| Event | Timestamp |
|---|---:|
| Switch out with state S | 606.096981 s |
| Wakeup | 606.201504 s |

Time difference:

606.201504 - 606.096981 = 0.104523 s

Measured interval: 104.523 ms

Configured sleep duration: 100 ms

**한국어**

관찰된 수면 상태 전환과 깨우기 이벤트 사이의
시간은 104.523ms로 측정되었다.
이는 프로그램에서 설정한 100ms 수면 시간과
대체로 일치한다.

**English**

The observed interval between the sleeping
context switch and the wakeup event was
104.523 ms, which is consistent with the
configured sleep duration of 100 ms.

Related functions:

- enqueue_task_fair()
- dequeue_task_fair()

## 10. Virtual Runtime Analysis / 가상 실행 시간 분석

Task ID: 2397

| Runtime (ns) | Virtual Runtime (ns) |
|---:|---:|
| 523587 | 368213816614 |
| 948489 | 368214765103 |
| 402471 | 368215167574 |
| 90297 | 368215257871 |
| 58375 | 368215316246 |
| 118412 | 368215434658 |
| 65785 | 368215500443 |

CFS virtual runtime formula:

delta_vruntime = delta_exec * 1024 / weight

Calculation using actual trace data:

368214765103 - 368213816614 = 948489 ns

Recorded runtime = 948489 ns

**한국어**

가상 실행 시간의 증가량과 실제 실행 시간이
동일하게 나타났다. 이는 일반 우선순위
(nice = 0)의 CFS 실행 시간 계산 방식과 일치한다.

**English**

The increase in virtual runtime was equal to
the recorded execution time. This is consistent
with CFS runtime accounting at nice = 0.

Related function: update_curr()

## 11. Function Verification / 함수 검증

| Function | Experimental Evidence |
|---|---|
| schedule() | Sleep and scheduling behavior |
| __schedule() | sched_switch |
| pick_next_task() | Next task selection |
| context_switch() | Task switching events |
| pick_next_task_fair() | CFS scheduling behavior |
| update_curr() | Runtime and virtual runtime |
| enqueue_task_fair() | Task wakeup events |
| dequeue_task_fair() | Sleeping task transitions |

The events provide behavioral evidence associated
with these functions, rather than direct traces
of every function invocation.

## 12. Experimental Limitations / 실험의 한계

**한국어**

현재 커널은 Ftrace 이벤트 추적 기능을
지원하지만 함수 단위 추적 기능은
활성화되어 있지 않다.

따라서 개별 함수의 호출 경로를 직접 추적하지
않았으며 스케줄링 이벤트와 소스 코드의 비교를
통해 실제 동작을 분석하였다.

**English**

The current kernel supports Ftrace event tracing,
but function-level tracing is not enabled.

Therefore, individual function call paths were
not directly traced. Actual scheduling behavior
was analyzed by comparing scheduling events
with the kernel source code.

## 13. Conclusion / 결론

**한국어**

멀티스레드 테스트 프로그램과 Ftrace를
이용하여 Linux CFS 스케줄러의 실제 동작을
분석하였다.

총 828개의 관련 스케줄링 이벤트를 수집하였으며
문맥 교환, 태스크 깨우기, 수면 상태 전환 및
가상 실행 시간 갱신을 확인하였다.

실험 결과는 분석한 커널 소스 코드의 주요
스케줄링 동작과 일치하였다.

**English**

The actual behavior of the Linux CFS scheduler
was analyzed using a multithreaded test program
and Ftrace.

A total of 828 relevant scheduling events were
collected, demonstrating context switching,
task wakeup, sleeping transitions and virtual
runtime updates.

The observed behavior was consistent with
the major scheduling mechanisms identified
in the kernel source code.
