#!/bin/bash
# run_experiment.sh - nice_test를 실행하면서 ftrace로 스케줄링 이벤트를 기록한다.
# 사용법: sudo ./run_experiment.sh <일반 사용자 이름>   (예: sudo ./run_experiment.sh li)
set -e
USER_NAME=${1:?"사용자 이름을 입력하세요. 예: sudo ./run_experiment.sh li"}
DIR=$(cd "$(dirname "$0")" && pwd)
T=/sys/kernel/debug/tracing

cd "$T"
echo 0 > tracing_on
echo > trace
echo 1 > events/sched/sched_switch/enable
echo 1 > events/sched/sched_stat_runtime/enable

echo 1 > tracing_on
runuser -u "$USER_NAME" -- "$DIR/nice_test" 10 | tee "$DIR/nice_test_output.txt"
echo 0 > tracing_on

cat trace > "$DIR/nice_trace.txt"

# 설정 원래대로
echo 0 > events/sched/sched_switch/enable
echo 0 > events/sched/sched_stat_runtime/enable
echo 1 > tracing_on

chown "$USER_NAME" "$DIR/nice_trace.txt" "$DIR/nice_test_output.txt"
echo
echo "trace 저장: $DIR/nice_trace.txt ($(wc -l < "$DIR/nice_trace.txt") lines)"
python3 "$DIR/analyze_trace.py" "$DIR/nice_trace.txt" | tee "$DIR/nice_analysis.txt"
