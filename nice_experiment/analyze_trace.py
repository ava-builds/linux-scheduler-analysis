#!/usr/bin/env python3
"""analyze_trace.py - ftrace의 sched_stat_runtime 이벤트에서 nice_test 스레드별
실행 시간(runtime)과 vruntime 증가량을 계산해 CFS 공식과 비교한다.

  vruntime 증가 = runtime x 1024 / weight   (nice 0: 1024, nice 5: 335)
"""
import re
import sys

pat = re.compile(r"sched_stat_runtime: comm=nice_test pid=(\d+) runtime=(\d+) \[ns\] vruntime=(\d+) \[ns\]")
events = {}
for line in open(sys.argv[1], errors="replace"):
    m = pat.search(line)
    if m:
        pid, rt, vr = map(int, m.groups())
        events.setdefault(pid, []).append((rt, vr))

if len(events) < 2:
    sys.exit("nice_test 스레드 2개의 sched_stat_runtime 이벤트를 찾지 못했습니다.")

# 실행 시간이 큰 스레드 = nice 0
rows = []
for pid, ev in events.items():
    runtime = sum(rt for rt, _ in ev[1:])          # 첫 이벤트 이후의 실행 시간
    dv = ev[-1][1] - ev[0][1]                       # 같은 구간의 vruntime 증가량
    rows.append((sum(rt for rt, _ in ev), pid, len(ev), runtime, dv))
rows.sort(reverse=True)
total = sum(r[0] for r in rows[:2])
weights = {0: 1024, 5: 335}

print(f"{'nice':<6}{'pid':<8}{'events':<8}{'CPU share':<12}{'theory':<10}{'dv/runtime':<12}{'theory':<8}")
for (total_rt, pid, n, runtime, dv), nice in zip(rows[:2], (0, 5)):
    share = 100 * total_rt / total
    theory_share = 100 * weights[nice] / (1024 + 335)
    print(f"{nice:<6}{pid:<8}{n:<8}{f'{share:.1f}%':<12}{f'{theory_share:.1f}%':<10}{dv / runtime:<12.3f}{1024 / weights[nice]:<8.3f}")
