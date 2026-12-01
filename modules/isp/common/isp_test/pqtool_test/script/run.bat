@echo off
setlocal

:: set "pqtool_exe_path=D:\jenkins\workspace\a2_auto_test_daily\athena2_a2_release_882\isp\isp\ISPTOOL\CviPQTool.exe"
:: set "pqtool_log_path=D:\jenkins\workspace\a2_auto_test_daily\athena2_a2_release_882\isp\isp\ISPTOOL\log.txt"
set "pqtool_exe_path=D:\Users\guangji.huang\Desktop\CviPQtool_20250717\CviPQTool.exe"
set "pqtool_log_path=D:\Users\guangji.huang\Desktop\CviPQtool_20250717\log.txt"
set "pytest_py_path=%cd%\autoTest.py"
set "board_ip=192.168.1.9"
set "vlc_exe_path=C:\software\VLC\vlc.exe"

:: Ping the board IP
ping -n 1 %board_ip% >nul
if errorlevel 1 (
    echo ping error, cannot ping the IP: %board_ip%
    exit /b 1
) else (
    echo good
)

:: Check if pqtool executable exists
if not exist "%pqtool_exe_path%" (
    echo pqtool exe: %pqtool_exe_path% does not exist!
    exit /b 1
)

:: Check if pytest script exists
if not exist "%pytest_py_path%" (
    echo py test exe file: %pytest_py_path% does not exist!
    exit /b 1
)

:: Check if VLC executable exists
if not exist "%vlc_exe_path%" (
    echo vlc exe: %vlc_exe_path% does not exist!
    exit /b 1
)

:: Change directory to the pqtool directory
:: cd /d "D:\Users\guangji.huang\Desktop\CviPQtool_20240619\"
for %%I in ("%pqtool_exe_path%") do cd /d "%%~dpI"

echo Running the py test!

:: Execute the Python script
python "%pytest_py_path%" "%pqtool_exe_path%" "%pqtool_log_path%" "%board_ip%" "%vlc_exe_path%"

echo End the py test!
endlocal
