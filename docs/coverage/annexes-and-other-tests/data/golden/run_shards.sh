#!/bin/bash
# Run every shard that has no result yet: HLC through golden_run.py, compare.py, then drop the raw output.
cd "$(dirname "$0")"; . ./run_env.sh; N=16
for i in $(seq 0 $((N-1))); do
  [ -f results/shard$i.json ] && continue
  rm -rf <davtests>/regression/*
  $REG --num_shards $N --shard $i --jobs $(cat jobs.txt) > logs/shard$i.out 2>&1
  $PY compare.py $i $N >> logs/progress.out 2>&1 && cp <davtests>/regression/regression.csv results/shard$i.csv
done
rm -rf <davtests>/regression/*
echo done >> logs/progress.out
