
# Linux Scheduler - Detailed Function Analysis
# 리눅스 스케줄러 세부 함수 분석

## 1. Analysis Environment / 분석 환경

- Linux Kernel: 5.4.214
- Scheduler: CFS (Completely Fair Scheduler)
- Source Directory: kernel/sched/
- Source Files: core.c, fair.c

## 2. core.c

### 2.1 schedule()

**한국어**

스케줄링을 시작하는 함수이다. 선점 기능을 일시적으로
비활성화하고 __schedule(false)를 호출한다.
재스케줄링이 필요한 경우 해당 과정을 반복한다.

**English**

The schedule() function initiates scheduling.
It temporarily disables preemption and calls
__schedule(false). The process is repeated
when rescheduling is required.

```mermaid
flowchart TD
    A[schedule] --> B[preempt_disable]
    B --> C[__schedule false]
    C --> D[Enable preemption without rescheduling]
    D --> E{need_resched?}
    E -->|Yes| B
    E -->|No| F[Return]
```

### 2.2 __schedule()

**한국어**

현재 태스크의 상태를 확인하고 다음 실행 태스크를
선택하는 핵심 스케줄링 함수이다.
현재 태스크와 다음 태스크가 다르면 문맥 교환을 수행한다.

**English**

This is the core scheduling function.
It checks the current task state and selects
the next task. If the current and next tasks
are different, a context switch is performed.

```mermaid
flowchart TD
    A[__schedule] --> B[Lock runqueue]
    B --> C[Update runqueue clock]
    C --> D[Check previous task state]
    D --> E[pick_next_task]
    E --> F{prev != next?}
    F -->|Yes| G[trace_sched_switch]
    G --> H[context_switch]
    F -->|No| I[Unlock runqueue]
```

### 2.3 pick_next_task()

**한국어**

스케줄링 클래스에 따라 다음 실행 태스크를 선택한다.
CFS 빠른 경로를 사용할 수 있으며, 실행 가능한
태스크가 없으면 idle 태스크를 선택한다.

**English**

Selects the next runnable task according to
the scheduling classes. It can use the CFS
fast path and selects the idle task when
no other runnable task is available.

```mermaid
flowchart TD
    A[pick_next_task] --> B{CFS fast path?}
    B -->|Yes| C[pick_next_task_fair]
    C --> D{Task available?}
    D -->|Yes| E[Return task]
    D -->|No| F[Select idle task]
    B -->|No| G[Search scheduling classes]
    G --> E
```

### 2.4 context_switch()

**한국어**

이전 태스크에서 다음 태스크로 실행 문맥을 전환한다.
메모리 관리 문맥을 처리하고 switch_to를 통해
CPU 실행 문맥을 교환한다.

**English**

Switches the execution context from the previous
task to the next task. It handles the memory
management context and switches the CPU context
through switch_to.

```mermaid
flowchart TD
    A[context_switch] --> B[prepare_task_switch]
    B --> C[Handle memory context]
    C --> D[switch_to]
    D --> E[finish_task_switch]
```

## 3. fair.c

### 3.1 pick_next_task_fair()

**한국어**

CFS 스케줄링 클래스에서 다음 실행 태스크를 선택한다.
가상 실행 시간과 스케줄링 엔티티의 상태를 고려한다.

**English**

Selects the next task within the CFS scheduling
class by considering virtual runtime and
the state of scheduling entities.

```mermaid
flowchart TD
    A[pick_next_task_fair] --> B{Runnable CFS task?}
    B -->|Yes| C[pick_next_entity]
    C --> D[Handle scheduling hierarchy]
    D --> E[Return selected task]
    B -->|No| F[Idle or load balancing path]
```

### 3.2 update_curr()

**한국어**

현재 실행 중인 태스크의 실제 실행 시간을 계산하고
가상 실행 시간인 vruntime을 갱신한다.
또한 min_vruntime 및 실행 시간 통계를 갱신한다.

**English**

Calculates the actual execution time of the
current task and updates its virtual runtime.
It also updates min_vruntime and runtime statistics.

Virtual runtime formula:

delta_vruntime = delta_exec * 1024 / weight

```mermaid
flowchart TD
    A[update_curr] --> B[Calculate delta_exec]
    B --> C[Update sum_exec_runtime]
    C --> D[Calculate virtual runtime]
    D --> E[Update min_vruntime]
    E --> F[Record runtime statistics]
```

### 3.3 enqueue_task_fair()

**한국어**

새롭게 생성되거나 깨어난 태스크 등의 스케줄링
엔티티를 CFS 실행 큐에 등록한다.
실행 가능한 태스크 수와 관련 통계를 갱신한다.

**English**

Adds scheduling entities, including newly created
or awakened tasks, to the CFS runqueue.
It updates runnable task counts and related statistics.

```mermaid
flowchart TD
    A[enqueue_task_fair] --> B[Get scheduling entity]
    B --> C[enqueue_entity]
    C --> D[Update runnable task counts]
    D --> E[Update scheduling statistics]
```

### 3.4 dequeue_task_fair()

**한국어**

수면 상태로 전환되거나 실행 큐에서 제거되어야 하는
태스크의 스케줄링 엔티티를 CFS 실행 큐에서 제거한다.
실행 가능한 태스크 수와 관련 통계를 갱신한다.

**English**

Removes the scheduling entity of a sleeping task
or another task that must leave the CFS runqueue.
It updates runnable task counts and related statistics.

```mermaid
flowchart TD
    A[dequeue_task_fair] --> B[Get scheduling entity]
    B --> C[dequeue_entity]
    C --> D[Decrease runnable task counts]
    D --> E[Update scheduling statistics]
```

## 4. Overall Scheduling Flow / 전체 스케줄링 흐름

```mermaid
flowchart TD
    A[schedule] --> B[__schedule]
    B --> C[pick_next_task]
    C --> D[pick_next_task_fair]
    D --> E[Selected task]
    E --> F{Task changed?}
    F -->|Yes| G[context_switch]
    F -->|No| H[Continue execution]
    I[Task activation] --> J[enqueue_task_fair]
    K[Task deactivation] --> L[dequeue_task_fair]
    M[Runtime accounting] --> N[update_curr]
```

## 5. Conclusion / 결론

**한국어**

Linux CFS는 태스크 선택, 문맥 교환, 가상 실행 시간
관리 및 실행 큐 관리를 통해 공정한 CPU 자원 분배를
목표로 한다.

**English**

Linux CFS aims to distribute CPU resources fairly
through task selection, context switching,
virtual runtime accounting and runqueue management.

## 6. Source Code Reference / 소스 코드 참고

- Linux Kernel 5.4.214
- kernel/sched/core.c
- kernel/sched/fair.c

https://github.com/ZhengsongLi0115/linux-5.4.214/tree/master/kernel/sched

Note: All flowcharts are simplified source-level
illustrations, not directly captured function call traces.
