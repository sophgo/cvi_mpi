#! /bin/bash

pytest_py_path_w="./autoTest.py"
pqtool_exe_path_w="pqtool.exe"
pqtool_log_path_w="my_log.log"
board_ip="192.168.1.9"
vlc_exe_path_w="vlc.exe"

python3 $pytest_py_path_w $pqtool_exe_path_w  $pqtool_log_path_w $board_ip $vlc_exe_path_w
