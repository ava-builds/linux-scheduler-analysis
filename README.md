# linux-scheduler-analysis

**리눅스 스케줄러 소스 코드 분석 — CFS (Linux 5.4.214)**
중앙대학교 소프트웨어학부 · Linux System and its Applications · 2026 가을학기 텀 프로젝트 (Choice 1: Analyzing kernel source code)

> Source-level analysis of the Linux 5.4.214 CFS scheduler (`kernel/sched/core.c`, `kernel/sched/fair.c`), verified with ftrace experiments on a real 5.4.214 kernel.

---

## 팀 구성 및 역할

| 이름 | 학번 | 역할 |
|---|---|---|
| **에이데다소이** (Aye Thadar Soe) | 20243540 | **팀장** · 1번 파트(배경 및 구조) · 4번 파트(발표 자료 통합) · **전체 코드 리뷰** · 추가 실험 기획 · 발표(코드 분석, 실험, 결론) |
| 구금림 | 20240047 | 2번 파트 — 핵심 코드 분석 (1): 스케줄링 진입 경로, `__schedule()`, `pick_next_task()`, `context_switch()` |
| 이정송 | 20245504 | 3번 파트 — 핵심 코드 분석 (2): CFS 세부 함수, ftrace 실험 실행 (2건) |
| 에인드레인진아웅 | 20245711 | 발표(도입, 배경 및 구조) |

---

## 저장소 구성

| 경로 | 내용 | 작성 |
|---|---|---|
| `part2/` | 스케줄링 진입 경로, 핵심 흐름, 다음 태스크 선택, 문맥 교환 분석 (문서 + 흐름도) | 구금림 |
| `function_analysis.md` | core.c · fair.c 주요 함수 8개 분석 | 이정송 |
| `experiment_analysis.md` | 실험 1: 멀티스레드 ftrace 실험 (문맥 교환, 깨우기, vruntime) | 이정송 |
| `scheduler_trace.txt` | 실험 1 원본 trace | 이정송 |
| `nice_experiment/` | 실험 2: nice 0 vs nice 5 CFS 가중치 검증 (코드, 원본 trace, 결과) | 기획·코드: 에이데다소이 / 실행: 이정송 |
| `scheduler_demo.c` | `schedule()` → `pick_next_task()` → `context_switch()` 호출 구조를 단순화한 예제 (우선순위 기반이며 CFS의 선택 방식은 아님) | 이정송 |

---

## 핵심 결과

### 실험 2: CFS 가중치 검증 (nice 0 vs nice 5, CPU 0 고정, 10초)

| 항목 | nice 0 (weight 1024) | nice 5 (weight 335) |
|---|---|---|
| CPU 점유율 — 이론 (1024 : 335) | 75.3% | 24.7% |
| **CPU 점유율 — 실측** | **75.4%** | **24.6%** |
| vruntime 증가 / 실행 시간 — 이론 | 1.000 | 3.057 |
| **vruntime 증가 / 실행 시간 — 실측** | **1.000** | **3.057** |

`update_curr()`의 `calc_delta_fair()` 공식(`delta × 1024 / weight`)이 실제 커널 동작과 일치함을 확인했다 (sched_stat_runtime 이벤트 10,039건).

### 실험 1: 멀티스레드 ftrace 실험

sched_switch 195건, sched_wakeup 16건, sched_wakeup_new 3건, sched_stat_runtime 614건 (총 828건). 문맥 교환, 수면·깨우기(100 ms 수면 → 104.5 ms 후 깨어남), nice 0에서 vruntime 증가량 = 실행 시간을 확인했다.

---

## 코드 리뷰 내역 (리뷰어: 에이데다소이)

모든 분석 내용을 Linux 5.4.214 원본 소스(`kernel/sched/core.c`, `fair.c`, `sched.h`)와 직접 대조했다.

| 대상 | 확인 내용 | 결과 |
|---|---|---|
| 이정송 — 함수 분석 문서 | 8개 함수(`schedule`, `__schedule`, `pick_next_task`, `context_switch`, `pick_next_task_fair`, `update_curr`, `enqueue_task_fair`, `dequeue_task_fair`)의 코드를 원본과 한 줄씩 대조 | 일치 (`pick_next_task_fair` 반환형 앞 `static` 누락만 확인) |
| 이정송 — 실험 1 | 보고서 수치를 원본 trace(`scheduler_trace.txt`)에서 재계산: 이벤트 수, PID 2397 vruntime 6구간, 수면 시간 | 모두 일치 |
| 이정송 — `scheduler_demo.c` | 동작 방식 검토 | 우선순위 기반 예제로 CFS 선택 방식(vruntime 최소)과 다름 → 발표에서는 CFS로 소개하지 않음 |
| 구금림 — 2번 파트 문서 | 인용된 소스 라인 번호 25개를 원본과 대조 | 24개 일치, 1개 수정: `check_preempt_curr()` **core.c:2313 → 2314** |
| 구금림 — `context_switch` 흐름도 | 분기 조건을 원본 코드(`core.c:3452`, `if (!next->mm)`)와 대조 | **오류 수정**: "커널 스레드"와 "사용자 태스크" 라벨이 반대로 되어 있었음 → 커널 스레드 = 이전 주소 공간 빌리기(lazy TLB), 사용자 태스크 = `switch_mm_irqs_off()`로 수정 (`.drawio`, `.jpg` 모두) |
| 실험 2 | 원본 trace(`nice_experiment/nice_trace.txt`)로 분석 재실행, 이벤트 1건 직접 계산 (1,023,826 ns × 1024 / 335 = 3,129,545 ns) | 일치 |

---

## 실험 재현 방법 (실험 2)

Ubuntu 20.04 · Linux 5.4.214 VM에서:

```bash
git clone https://github.com/ava-builds/linux-scheduler-analysis
cd linux-scheduler-analysis/nice_experiment
gcc nice_test.c -o nice_test -pthread
chmod +x run_experiment.sh
sudo ./run_experiment.sh <사용자 이름>
```

결과는 `nice_analysis.txt`에 저장된다.

## 참고 자료

- Robert Love, *Linux Kernel Development*, 3rd ed.
- Linux 5.4.214 커널 소스: `kernel/sched/core.c`, `kernel/sched/fair.c`
- Linux 커널 문서: `Documentation/scheduler/sched-design-CFS.rst`
