#!/bin/sh
curdir=${PWD}
cd ${curdir}/install
echo ${PWD}

LOG_FILE="./tooldaemon.log"
CFG_JSON="./cfg.json"

sed -i 's/"buf-blk-cnt": 4/"buf-blk-cnt": 6/g' $CFG_JSON

./CviIspTool.sh </dev/null &>"$LOG_FILE" &

SLEEP_SECS=600
echo "sleeping $SLEEP_SECS ..."
sleep $SLEEP_SECS

PID=$(ps -ef | grep -w 'isp_tool_daemon' |  grep -v grep | awk '{print $1}')


echo "isp_tool_daemon is $PID"

kill -9 "$PID"

wait "$PID"
status=$?
echo "Process exited with status $status"
