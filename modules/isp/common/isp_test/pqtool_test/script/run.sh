#! /bin/bash

pqtool_exe_path="/mnt/c/data/CviPQtool_20250611/CviPQtool.exe"
pqtool_log_path="/mnt/c/data/CviPQtool_20250611/log.txt"

pytest_py_path="$PWD/autoTest.py"

board_ip=192.168.1.9

vlc_exe_path="/mnt/c/software/VLC/vlc.exe"

# ping
ping -c 1 $board_ip > /dev/null
echo "good"

if [ ! $? -eq 0 ]; then
	echo "ping error, can not ping ok the ip: $board_ip"
	exit 1
fi

if [ ! -f $pqtool_exe_path ]; then
	echo "pqtool exe: $pqtool_exe_path not exist!"
	exit 1
fi

if [ ! -f $pytest_py_path ]; then
	echo "py test exe file: $pytest_py_path no exists!"
	exit 1
fi

if [ ! -f $vlc_exe_path ]; then
	echo "vlc exe: $vlc_exe_path no exists!"
	exit 1
fi

# cd to the pqtool dir

cd $(dirname $pqtool_exe_path)

echo "run the py test!"

pytest_py_path_w=$(wslpath -w $pytest_py_path)
pqtool_exe_path_w=$(wslpath -w $pqtool_exe_path)
pqtool_log_path_w=$(wslpath -w $pqtool_log_path)
vlc_exe_path_w=$(wslpath -w $vlc_exe_path)


python.exe -u $pytest_py_path_w $pqtool_exe_path_w  $pqtool_log_path_w $board_ip $vlc_exe_path_w

echo "end the py test!"

