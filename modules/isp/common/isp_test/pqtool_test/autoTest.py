import pytesseract
import pyautogui
import numpy as np
import os
import io
import logging
import sys
import time
from random import *
import tkinter as tk
import subprocess
import json
from tkinter import messagebox
from tkinter import filedialog
from PIL import Image
import yaml
import shutil
import ping3

pyautogui.FAILSAFE = False

sys.stdout = io.TextIOWrapper(sys.stdout.detach(), encoding='utf-8')
sys.stderr = io.TextIOWrapper(sys.stderr.detach(), encoding='utf-8')

os.environ['isp_tool_autotest'] = 'true'

current_file_dir=os.path.dirname(os.path.abspath(__file__))

class TEST_APP:
    pqtool_log_position = 0

    def __init__(self, apps_info_dict, test_cases, skip_value_ls, pqtool_log_path, case_img_path, logger):
        self.apps_info_dict = apps_info_dict
        self.test_cases = test_cases
        self.logger = logger
        self.pqtool_log_path = pqtool_log_path
        self.skip_value_ls = skip_value_ls
        self.test_result = False
        self.case_img_path = case_img_path

    def run_app_test(self):
        # get app information
        for app_name, app_info in self.apps_info_dict.items():
            app_path = app_info["path"]
            self._start_app(app_name)
            time.sleep(2)
            # case
            cases = self.test_cases[app_name]
            for case, steps in cases.items():
                # step
                for op_step, vals in steps.items():
                    print(f"-------------------- {case}, {op_step}, {vals} --------------------")
                    input_str = ""
                    img_name = ""
                    input_str = ""
                    sleep_secs = ""

                    # op_step: sleep
                    if "sleep" in op_step:
                        try:
                            time.sleep(int(vals))
                        except:
                            time.sleep(1)
                        continue
                    # op_step: send_key
                    elif "send_key" in op_step:
                        key_ls = vals.split("+")
                        pyautogui.hotkey(*key_ls)
                        continue

                    vals_ls = vals.split(",")
                    img_name = vals_ls[0].strip()

                    if len(vals_ls) >= 2:
                        input_str = vals_ls[1].strip()
                    img_path_ls = self._get_img_path(app_name, case, img_name)
                    if len(img_path_ls) == 0:
                        pass

                    for img_path in img_path_ls:
                        self.logger.debug(img_path)
                        # input: low confidence is ok
                        if "input" in op_step:
                            point = self._locate_img(img_path, 0.6, 0, 0)
                            print(point)
                        else:
                            point = self._locate_img(img_path, 0.75, 0, 0)
                        if point == None:
                            if img_path == img_path_ls[-1] and "check_error" not in op_step:
                                self.logger.debug(f"locate {app_name}-{case}-{op_step}-{img_name} fail!")
                                hint_str = f"locate {app_name}-{case}-{op_step}-{img_name} fail!"
                                # special case: capture -> ae miss log click ok
                                if "capture_ok" in img_name:
                                    continue
                                self._test_fail_handler(app_name, case, hint_str=hint_str, is_exit=True)
                            else:
                                continue

                        test_ret = self._test_app_item(op_step, point, input_str)
                        if not test_ret:
                            hint_str = f"{app_name}-{case}-{op_step}-{img_name}, check the errror image, so fail, exit!"
                            self._test_fail_handler(app_name, case, hint_str=hint_str, is_exit=True)
                        break
                if app_name == "pqtool":
                    self._verify_pqtool_log(app_name, case)
                self._test_success_handler(app_name, case, is_exit=False)
        # stop the process
        self.logger.info("ISP_PQTOOL test PASS")
        time.sleep(10)
        for app_name, _ in self.apps_info_dict.items():
            self._stop_app(app_name)
        self.test_result = True

    def _verify_pqtool_log(self, app_name, case):
        with open(self.pqtool_log_path) as f:
            f.seek(TEST_APP.pqtool_log_position)
            for line in f:
                if "ERROR" in line:
                    found_skip = False
                    for skip_value in self.skip_value_ls:
                        if skip_value in line:
                            found_skip = True
                            break
                    if not found_skip:
                        self.logger.error("fail!")
                        hint_str = f"verfiy pqtool log fail in the {app_name}-{case}, error line: {line}"
                        self._test_fail_handler(app_name, case, hint_str=hint_str, is_exit=True)
            TEST_APP.pqtool_log_position = f.tell()

    def _get_img_path(self, app_name, case, img):
        #pyautotest_dir = current_file_dir
        case_dir = os.path.join(self.case_img_path, app_name, case)
        img_name_all_ls = os.listdir(case_dir)
        img_name_ls = [img_name for img_name in img_name_all_ls if img in img_name]

        if len(img_name_ls) == 0:
            return []
        else:
            return [os.path.join(case_dir, img_name) for img_name in img_name_ls]

    def _test_app_item(self, op_type, point, input_str):
        test_ret = True
        if "click" in op_type:
            self._op_click(point)
        elif "input" in op_type:
            self._op_input(point, input_str)
            time.sleep(1)
        elif "check_error" in op_type:
            test_ret = self._op_check(point, check_exist=False)
        elif "check_ok" in op_type:
            test_ret = self._op_check(point, check_exist=True)
        else:
            self.logger.debug(f"{op_type} is not supported!")
        return test_ret

    def _get_app_test_case(self, test_case_path):
        test_cases = dict()

        if not os.path.exists(test_case_path):
            self.logger.debug(f"{test_case_path} not exists!")
        else:
            with open(test_case_path, 'r') as file:
                test_cases = yaml.safe_load(file)
        return test_cases
    # locate
    def _locate_img(self, img_path, conf_thres, x_offset = 0, y_offset = 0):
        print(f"current dir: {os.getcwd()}")
        point = None
        try:
            point_ls = list(pyautogui.locateAllOnScreen(img_path, confidence = conf_thres, grayscale=True))

            while len(point_ls) > 0:
                conf_thres += 0.02
                point = point_ls[-1]
                point_ls = list(pyautogui.locateAllOnScreen(img_path, confidence = conf_thres, grayscale=True))

        except Exception as e:
            if point is None:
                self.logger.debug(f"{img_path} locate failed: {e}!")
                print(f"debug: {img_path} locate failed: {e}!")

        if point is not None:
            point = [point.left + x_offset, point.top + y_offset, point.width, point.height]
            if "top_left" in img_path:
                point.append("tl")
            elif "top_right" in img_path:
                point.append("tr")
            elif "bottom_left" in img_path:
                point.append("bl")
            elif "bottom_right" in img_path:
                point.append("br")
            else:
                point.append("mid")

        return point

    # operation
    def _op_click(self, point, is_double_click=False):
        pst = point[-1]
        offset_x = offset_y = 2

        if pst == "tl":
            pyautogui.moveTo(point[0] + offset_x, point[1] + offset_y)
        elif pst == "tr":
            pyautogui.moveTo(point[0] + point[2] - offset_x, point[1] + offset_y)
        elif pst == "bl":
            pyautogui.moveTo(point[0] + offset_x, point[1] + point[3] - offset_y)
        elif pst == "br":
            pyautogui.moveTo(point[0] + point[2] - offset_x, point[1] + point[3] - offset_y)
        else:
            # default: mid
            pyautogui.moveTo(point[0] + point[2] / 2, point[1] + point[3] / 2)

        pyautogui.click()

        if is_double_click:
            time.sleep(1)
            pyautogui.click()


    def _op_input(self, point, input_content):
        # deal the input_content
        self._op_click(point)
        pyautogui.hotkey('ctrl', 'a')
        pyautogui.write(input_content)

    def _op_check(self, point, check_exist = True):
        check_is_exist = False
        if point == None:
            check_is_exist = False
        else:
            check_is_exist = True
            # then click it
            self._op_click(point)

        if check_exist:
            return check_is_exist
        else:
            return not check_is_exist

    # handler
    def _test_fail_handler(self, app_name, case, hint_str="", is_exit=True):
        self.logger.error(f"{app_name}-{case}: FAIL!")
        if hint_str != "":
            print(f"Error occure hint: {hint_str}")
        # show all the pqtool log
        pqtool_log = "No pqtool log ..."
        if os.path.exists(self.pqtool_log_path):
            with open(self.pqtool_log_path) as f:
                pqtool_log = f.read()
        #print("------------------------------- pqtool log ----------------------------------")
        #print(pqtool_log)
        #print("-----------------------------------------------------------------------------")
        if is_exit:
            self.logger.error("ISP_PQTOOL test Fail")
            for key, val in self.apps_info_dict.items():
                self._stop_app(key)
            exit(1)

    def _test_success_handler(self, app_name, case, is_exit=True):
        self.logger.info(f"{app_name}-{case}: PASS!")
        if is_exit:
            for key, val in self.apps_info_dict.items():
                self._stop_app(key)
            exit(1)

    def _start_app(self, app_name):
        for key, val in self.apps_info_dict.items():
            if key == app_name:
                exe_path = val["path"]
                if not os.path.exists(exe_path) or not exe_path.endswith(".exe"):
                    break
                if "process" in val and val["process"] != None:
                    break
                # change dir
                current_dir = os.getcwd()
                #os.chdir(os.path.dirname(exe_path))
                app_process = subprocess.Popen(exe_path)
                #os.chdir(current_dir)
                if app_name == "vlc":
                    #time.sleep(100000)
                    pass
                val["process"] = app_process
                break

    def _stop_app(self, app_name):
        for key, val in self.apps_info_dict.items():
            if key == app_name:
                if "process" in val and val["process"] != None:
                    val["process"].kill()
                    val["process"] = None
        # delete the file directroy
        trash_dir_ls = ["dump_", "yuv_", "raw_"]
        app_dir = os.path.dirname(self.apps_info_dict[app_name]["path"])
        current_dir = os.getcwd()
        try:
            os.chdir(app_dir)
            dir_file_ls = os.listdir(app_dir)
            try:
                for dir_file in dir_file_ls:
                    for trash_dir in trash_dir_ls:
                        if trash_dir in dir_file and os.path.isdir(dir_file):
                            shutil.rmtree(os.path.join(app_dir, dir_file))
            except:
                pass
            os.chdir(current_dir)
        except:
            pass

    def exit(self):
        try:
            self._stop_app("vlc")
        except:
            pass
        try:
            slef._stop_app("pqtool")
        except:
            pass

class LOGGER:
    def __init__(self, logger_name, logger_level):
        self.logger = logging.getLogger(logger_name)
        self.logger.setLevel(logger_level)

    def set_console_handler(self, logger_level, logger_format):
        formatter = logging.Formatter(logger_format)
        console_handler = logging.StreamHandler()
        console_handler.setLevel(logger_level)
        console_handler.setFormatter(formatter)
        self.logger.addHandler(console_handler)

    def set_file_handler(self, log_file, logger_level, logger_format):
        with open(log_file, "w") as f:
            pass
        formatter = logging.Formatter(logger_format)
        file_handler = logging.FileHandler(log_file, encoding = 'utf-8')
        file_handler.setLevel(logger_level)
        file_handler.setFormatter(formatter)
        self.logger.addHandler(file_handler)

def get_local_cfg(vlc_dir_path):
    local_cfg_file_name = "local_cfg.cfg"
    # try to find vlc dir path and C:
    try_dir_path = [vlc_dir_path, "C:", "D:", os.path.join(current_file_dir, "cfg")]

    is_find_local_cfg = False
    for try_dir in try_dir_path:
        local_cfg_file_path = os.path.join(try_dir, local_cfg_file_name)
        if os.path.exists(local_cfg_file_path):
            is_find_local_cfg = True
            break
    print(f"select the local cfg: {local_cfg_file_path}")
    local_cfg_dict = {
            "vlc_path": None,
            "pq_bin_path": None,
            "input_raw_file_path": None,
            "test_case_path": None,
            "img_path": None,
            "local_cfg_path": local_cfg_file_path
        }

    if not is_find_local_cfg:
        return local_cfg_dict

    with open(local_cfg_file_path, "r") as f:
        lines = f.readlines()

    for line in lines:
        line = line.strip()
        if len(line) == 0:
            continue
        if "#" in line or len(line.split(":", maxsplit=1)) != 2:
            continue
        key, val = line.split(":", maxsplit=1)
        key = key.strip()
        val = val.strip()

        if not os.path.exists(val):
            continue

        if key in local_cfg_dict:
            local_cfg_dict[key] = val
    return local_cfg_dict




if __name__ == "__main__":
    print(f"runtime: {time.asctime()}")
    if len(sys.argv) < 5:
        print("Too few arguments!")
        print("Usage: python autoTest_v1.py <pqtool_exe_path> <pqtool_log_pqth> <board_ip> <vlc_exe_path>")
        print("example: python .\autoTest_test.py C:\\data\\CviPQtool_20240511\\CviPQTool.exe C:\\data\\CviPQtool_20240511\\log.txt 192.168.1.101 C:\\software\\VLC\\vlc.exe")
        exit(1)

    pqtool_exe_path = sys.argv[1]
    pqtool_log_path = sys.argv[2]
    board_ip = sys.argv[3].strip()
    vlc_exe_path = sys.argv[4]

    vlc_exe_dir_path = os.path.dirname(vlc_exe_path)

    local_cfg_dict = get_local_cfg(vlc_exe_dir_path)

    if local_cfg_dict["vlc_path"] is not None:
        vlc_exe_path = local_cfg_dict["vlc_path"]

    pq_bin_path = local_cfg_dict["pq_bin_path"]
    input_raw_file_path = local_cfg_dict["input_raw_file_path"]
    test_case_path = local_cfg_dict["test_case_path"]
    local_cfg_path = local_cfg_dict["local_cfg_path"]
    case_img_path = local_cfg_dict["img_path"]

    if case_img_path is None:
        case_img_path = os.path.join(current_file_dir, "image")


    if pq_bin_path is None or input_raw_file_path is None:
        print("Please specify the pq bin path and the raw path in the local_cfg.cfg")
        exit(1)

    vlc_url = f"rtsp://{board_ip}:8554/stream0"

    app_list_info = {
        "pqtool": {"path": "C:\\data\\CviPQtool_20240401\\CviPQTool.exe"},
        "vlc": {"path": "C:\\software\\VLC\\vlc.exe"}
    }

    app_list_info["pqtool"]["path"] = pqtool_exe_path
    app_list_info["vlc"]["path"] = vlc_exe_path

    # init logger
    logger = LOGGER("LOG", logging.INFO)
    logger_formatter = "%(asctime)s - %(name)s - %(levelname)s - %(message)s"
    logger.set_console_handler(logging.DEBUG, logger_formatter)
    logger.set_file_handler("my_log.log", logging.INFO, logger_formatter)

    # test case yaml
    test_case_file_name = "test_case.yaml"
    local_test_case_file_path = os.path.join(vlc_exe_dir_path, test_case_file_name)

    if test_case_path is not None and os.path.exists(test_case_path):
        pass
    elif os.path.exists(local_test_case_file_path):
        test_case_path = local_test_case_file_path
    else:
        test_case_path = os.path.join(current_file_dir, f"test_case/{test_case_file_name}")

    test_case_path = os.path.abspath(test_case_path)
    test_case_deal_path = os.path.splitext(test_case_path)[0] + "_deal.yaml"

    # show the path
    path_str = "-" * 60 + "\n" +\
               f"local_cfg\t: {local_cfg_path}\n"\
               f"vlc\t: {vlc_exe_path}\n"\
               f"pq bin\t: {pq_bin_path}\n"\
               f"raw\t: {input_raw_file_path}\n"\
               f"test case\t: {test_case_path}\n"\
               f"test case deal\t: {test_case_deal_path}\n"\
               f"pqtool\t: {pqtool_exe_path}\n"\
               f"case image\t: {case_img_path}\n"\
               + "-" * 60 + "\n"

    print(path_str)

    # preprocess the test_case_test.yaml
    write_lines = ""
    with open(test_case_path, "r", encoding="utf-8") as f:
        lines = f.readlines()

    op_str_ls = ["sleep", "input", "click", "check_ok", "check_error", "send_key"]
    op_num_ls = [0] * len(op_str_ls)

    for line in lines:
        line = line.rstrip()
        if len(line) == 0:
            continue
        if line.lstrip().startswith("#"):
            continue

        is_op_str = False
        for op_idx, op_str in enumerate(op_str_ls):
            if op_str in line.split(":", maxsplit=1)[0]:
                is_op_str = True
                break

        if not is_op_str:
            new_line = line + "\n"
            op_num_ls = [0] * len(op_str_ls)
        else:
            new_line = line.replace(op_str_ls[op_idx], op_str_ls[op_idx] + f"_{op_num_ls[op_idx]}", 1)
            new_line += "\n"
            op_num_ls[op_idx] += 1

        write_lines += new_line

    with open(test_case_deal_path, "w", encoding="utf-8") as f:
        f.write(write_lines)


    test_cases = dict()
    if not os.path.exists(test_case_deal_path):
        print(f"{test_case_deal_path} not exists!")
    else:
        with open(test_case_deal_path, 'r') as file:
            test_cases = yaml.safe_load(file)

    print("---------------------------------------------------------------")
    print(f"the test cases are the: {test_cases}")
    print("---------------------------------------------------------------")

    # replace the input
    replace_str = ""
    for app_name, app_info in test_cases.items():
        cases = test_cases[app_name]
        for case, steps in cases.items():
            for op_step, vals in steps.items():
                if "input" in op_step:
                    vals_ls = [i.strip() for i in vals.split(",")]
                    if len(vals_ls) >= 2 and vals_ls[1].startswith("{") and vals_ls[1].endswith("}"):
                        var = vals_ls[1][1:-1]
                        exec(f"replace_str = vals.replace(vals_ls[1], {var})")
                        test_cases[app_name][case][op_step] = replace_str

    # get the skip value ls
    skip_value_ls = []
    skip_value_json_path = "cfg/ErrorKey.json"
    skip_value_json_path = os.path.join(current_file_dir, skip_value_json_path)
    skip_value_json_path=os.path.abspath(skip_value_json_path)
    try:
        with open(skip_value_json_path, "r") as f:
            data = json.load(f)
            for value in data.values():
                skip_value_ls.append(value)
    except:
        pass

    # ping the board ip before test
    ping_cnts = 5
    wait_sec = 2
    for i in range(ping_cnts):
        response_time = ping3.ping(board_ip)
        if response_time:
            print(f"ping the board ip: {board_ip} ok! Continue ...")
            break
        else:
            print(f"ping the board ip: {board_ip} fail cnt: {i + 1}, waiting {wait_sec}...")
            time.sleep(wait_sec)
            if i == ping_cnts - 1:
                print(f"Ping to the {board_ip} fail, please check the network connection first! Exit ...")
                #logger.logger.error("ISP_PQTOOL test Fail!")
                #exit(1)

    # create the test case object and then run
    try_test_times = 3
    test_case = TEST_APP(app_list_info, test_cases, skip_value_ls, pqtool_log_path, case_img_path, logger.logger)
    for i in range(try_test_times):
        print(f"------------ try test case runtime: {i + 1} ------------------")
        test_case.run_app_test()
        if test_case.test_result == True:
            test_case.exit()
            break
        else:
            print(f"------------ try test case runtime: {i + 1} fail! Wait 10s ------------------")
            test_case.exit()
            time.sleep(10)
