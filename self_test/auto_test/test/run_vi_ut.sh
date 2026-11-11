#!/bin/sh

BASEDIR=$(dirname "$0")
. "$BASEDIR/../common/pre_check.sh"
. "$BASEDIR/../common/define.sh"

#redefine variables from env
SLEEP_SECONDS=1

UT_BIN_NAME=vi_ut
OUT_FILE="tmp_output"
INPUT_FILE="tmp_input"
result=$TEST_PASS
check_ret=0

# 资源目录
RES_DIR=$BASEDIR/../res
INI_DST_PATH=/mnt/data/sensor_cfg.ini

# Mars3 uses the cv184x VI driver and Phobos3 uses the cv190x VI driver.
detect_chip() {
    chip_desc="${CHIP_FAMILY:-${CHIP_TYPE:-}}"

    for dt_file in /proc/device-tree/compatible /proc/device-tree/model \
                   /sys/firmware/devicetree/base/compatible \
                   /sys/firmware/devicetree/base/model; do
        if [ -r "$dt_file" ]; then
            chip_desc="$chip_desc $(tr '\000' ' ' < "$dt_file" 2>/dev/null)"
        fi
    done

    case "$chip_desc" in
        *phobos3w*|*PHOBOS3W*|*phobos3_w*|*phobos3\ w*)
            CHIP_FAMILY=phobos3
            CHIP_VARIANT=phobos3w
            return 0
            ;;
        *mars3*|*MARS3*|*cv184*)
            CHIP_FAMILY=mars3
            CHIP_VARIANT=mars3
            return 0
            ;;
        *phobos3*|*PHOBOS3*|*cv190*)
            CHIP_FAMILY=phobos3
            CHIP_VARIANT=phobos3
            return 0
            ;;
    esac

    if [ -d /sys/module/cv184x_vi ]; then
        CHIP_FAMILY=mars3
        CHIP_VARIANT=mars3
    elif [ -d /sys/module/cv190x_vi ]; then
        CHIP_FAMILY=phobos3
        CHIP_VARIANT=phobos3
    fi
}

detect_chip
if [ -z "$CHIP_FAMILY" ]; then
    echo "[ERROR] Unsupported or unknown chip family"
    result=$TEST_FAIL
    exit 1
fi

# 寄存器dump文件路径
VI_REGISTER_DUMP=$UT_BIN_DIR/vi_dump_register.json
VI_REGISTER_GOLDEN=$RES_DIR/${CHIP_FAMILY}_vi_register_golden.json
if [ ! -f "$VI_REGISTER_GOLDEN" ]; then
    echo "[ERROR] VI register golden file not found: $VI_REGISTER_GOLDEN"
    result=$TEST_FAIL
    exit 1
fi

echo "[INFO] Chip family: $CHIP_FAMILY"
echo "[INFO] Chip variant: $CHIP_VARIANT"
echo "[INFO] VI register golden: $VI_REGISTER_GOLDEN"
if [ "$CHIP_VARIANT" = "phobos3w" ]; then
    echo "[INFO] Phobos3W bring-up scope: dev0/dev1 1080p RGB configurations"
fi

# 需要比对的寄存器字段
REGISTER_FIELDS="dci_map ca_cp_y ca_cp_u ca_cp_v ycurve rgb_gamma_r rgb_gamma_g rgb_gamma_b"

# 获取文件夹对应的测试用例（sh 兼容方式，替代关联数组）
# Phobos3 bring-up currently covers only dev0/dev1 1080p RGB configurations.
# WDR, dev2, three-sensor, YUV, mixed-sensor, and switch cases stay disabled.
get_test_cases() {
    if [ "$CHIP_FAMILY" = "phobos3" ]; then
        case "$1" in
            linear)
                echo "1 6 10 11 12 13 14"
                ;;
            rgb_bypass)
                echo "6 10"
                ;;
            *)
                echo ""
                ;;
        esac
        return 0
    fi

    case "$1" in
        linear)
            echo "1 5 6 7 8 9 10 11 12 13 14"
            ;;
        wdr)
            echo "1 6 7 9 10 11 12 13 14"
            ;;
        multi_rgb)
            echo "6 9 10 11 12 13 22"
            ;;
        yuv)
            echo "6 10 14"
            ;;
        rgb_yuv)
            echo "6 9 10"
            ;;
        mipi_switch)
            echo "6 10 11 13 14"
            ;;
        rgb_bypass)
            echo "6 10"
            ;;
        *)
            echo ""
            ;;
    esac
}

# Keep the Phobos3 bring-up list explicit. The repeated linear-dev0 entry covers
# the RGB bypass folder, which has the same INI basename but a different path.
is_supported_ini() {
    ini_file=$1

    # Mars3 keeps the legacy full test matrix.
    if [ "$CHIP_FAMILY" != "phobos3" ]; then
        return 0
    fi

    case "$ini_file" in
        */linear/sensor_cfg.ini.327_linear_dev0|\
        */linear/sensor_cfg.ini.327_linear_dev1|\
        */rgb_bypass/sensor_cfg.ini.327_linear_dev0)
            return 0
            ;;
        *)
            return 1
            ;;
    esac
}

# 测试文件夹顺序
if [ "$CHIP_FAMILY" = "phobos3" ]; then
    TEST_FOLDERS="linear rgb_bypass"
else
    TEST_FOLDERS="linear wdr multi_rgb yuv rgb_yuv mipi_switch rgb_bypass"
fi

verify() {
    grep_result=$(grep "] pass" $OUT_FILE)

    if [ -z "$grep_result" ]; then
        check_ret=-1
    fi
}

# 比对 JSON 文件中的寄存器字段（使用 grep + diff 优化）
compare_register_fields() {
    dump_file=$1
    golden_file=$2
    
    echo "[INFO] Comparing register dump with golden file..."
    
    # 检查文件是否存在
    if [ ! -f "$dump_file" ]; then
        echo "[ERROR] Dump file not found: $dump_file"
        return 1
    fi
    
    if [ ! -f "$golden_file" ]; then
        echo "[ERROR] Golden file not found: $golden_file"
        return 1
    fi
    
    # 创建临时目录
    tmp_dir="/tmp/vi_register_compare_$$"
    mkdir -p "$tmp_dir"
    
    # 使用 grep 提取所有需要的字段到临时文件
    mismatch_count=0
    for field in $REGISTER_FIELDS; do
        echo "[INFO] Checking field: $field"
        
        # 提取字段内容到临时文件
        extract_field_simple "$dump_file" "$field" > "$tmp_dir/dump_${field}.txt"
        extract_field_simple "$golden_file" "$field" > "$tmp_dir/golden_${field}.txt"
        
        # 检查字段是否存在
        dump_size=$(wc -c < "$tmp_dir/dump_${field}.txt")
        golden_size=$(wc -c < "$tmp_dir/golden_${field}.txt")
        
        if [ "$dump_size" -eq 0 ] && [ "$golden_size" -eq 0 ]; then
            echo "[WARN] Field '$field' not found in both files, skipping..."
            continue
        elif [ "$dump_size" -eq 0 ]; then
            echo "[ERROR] Field '$field' missing in dump file"
            mismatch_count=$((mismatch_count + 1))
            continue
        elif [ "$golden_size" -eq 0 ]; then
            echo "[ERROR] Field '$field' missing in golden file"
            mismatch_count=$((mismatch_count + 1))
            continue
        fi
        
        # 使用 diff 比对（忽略空格差异）
        if ! diff -w "$tmp_dir/dump_${field}.txt" "$tmp_dir/golden_${field}.txt" > "$tmp_dir/diff_${field}.txt" 2>&1; then
            echo "[FAIL] Field '$field' mismatch!"
            echo "  Diff output:"
            head -n 10 "$tmp_dir/diff_${field}.txt" | sed 's/^/    /'
            if [ $(wc -l < "$tmp_dir/diff_${field}.txt") -gt 10 ]; then
                echo "    ... ($(wc -l < "$tmp_dir/diff_${field}.txt") lines total)"
            fi
            mismatch_count=$((mismatch_count + 1))
        else
            echo "[PASS] Field '$field' matched"
        fi
    done
    
    # 清理临时文件
    rm -rf "$tmp_dir"
    
    if [ $mismatch_count -gt 0 ]; then
        echo "[ERROR] Register comparison failed: $mismatch_count field(s) mismatch"
        return 1
    fi

    echo "[SUCCESS] All register fields matched with golden file"
    return 0
}

# 简化的字段提取函数（使用 grep + sed）
extract_field_simple() {
    file=$1
    field=$2
    
    # 提取字段后的 [] 或 {} 内容
    # 1. 找到字段所在行
    # 2. 提取冒号后到闭合括号的内容
    # 3. 去除所有空格换行
    
    grep "\"$field\"" "$file" | head -n 1 | sed "s/.*\"$field\"[[:space:]]*:[[:space:]]*//" > /tmp/field_start_$$
    
    # 判断是数组 [] 还是对象 {}
    first_char=$(cat /tmp/field_start_$$ | sed 's/[[:space:]]//g' | cut -c1)
    
    if [ "$first_char" = "[" ]; then
        # 数组：提取从 [ 到匹配的 ]
        sed -n "/\"$field\"/,/]/p" "$file" | \
        sed -n '/\[/,/]/p' | \
        tr -d ' \t\n\r'
    elif [ "$first_char" = "{" ]; then
        # 对象：提取从 { 到匹配的 }
        sed -n "/\"$field\"/,/}/p" "$file" | \
        sed -n '/{/,/}/p' | \
        tr -d ' \t\n\r'
    else
        # 简单值（不在括号内）
        grep "\"$field\"" "$file" | sed "s/.*\"$field\"[[:space:]]*:[[:space:]]*//" | sed 's/[,}].*$//' | tr -d ' \t\n\r'
    fi
    
    rm -f /tmp/field_start_$$
}

clean_tmp_files() {
    rm -rf $OUT_FILE $INPUT_FILE
}

# ION 内存泄露检测
# 返回值示例：
# Summary:
# [0] carveout heap size:78643200 bytes, used:8343552 bytes
# usage rate:11%, memory usage peak 61083648 bytes
#
# Details:
#          heap_id   alloc_buf_size         phy_addr         kmap_cnt      buffer name
#                0          8294400         8b50c000                1      gfbg_layer0
#                0            49152         8b500000                1         enc_iapu
#
# minimum ion allocate unit = 4096
# free memory regions:
#          heap_id            start              end           length
#                0         8bcf5000         90000000         70299648

# 全局变量：记录初始内存使用量
INITIAL_ION_USED=""

check_ion_heap() {
    local check_leak=${1:-0}  # 参数：0=只检查，1=记录初始值，2=检测泄露

    echo "[INFO] Checking ION carveout heap status..."

    local ion_summary=$(cat /sys/kernel/debug/ion/cvi_carveout_heap_dump/summary 2>/dev/null)

    if [ -z "$ion_summary" ]; then
        echo "[WARN] Unable to read ION heap summary"
        return 0
    fi

    # 提取当前已使用内存（bytes）
    local current_used=$(echo "$ion_summary" | grep "used:" | sed 's/.*used:\([0-9]*\).*/\1/')
    
    if [ -z "$current_used" ]; then
        echo "[WARN] Unable to parse ION memory usage"
        return 0
    fi

    # 根据检查模式执行不同操作
    case $check_leak in
        1)
            # 记录初始内存使用量
            INITIAL_ION_USED=$current_used
            echo "[INFO] Recorded initial ION memory usage: $INITIAL_ION_USED bytes"
            ;;
        2)
            # 检测内存泄露
            if [ -n "$INITIAL_ION_USED" ]; then
                local mem_diff=$((current_used - INITIAL_ION_USED))
                # 如果内存增长超过阈值（例如 1MB = 1048576 bytes），报告潜在泄露
                local leak_threshold=1048576
                if [ $mem_diff -gt $leak_threshold ]; then
                    echo "[ERROR] Potential memory leak detected! Memory increased by $mem_diff bytes"
                    return 1
                elif [ $mem_diff -gt 0 ]; then
                    echo "[WARN] Memory usage increased by $mem_diff bytes"
                else
                    echo "[PASS] No memory leak detected"
                fi
            else
                echo "[WARN] No initial memory baseline recorded"
            fi
            ;;
        *)
            # 只显示当前状态
            echo "[INFO] Current ION memory usage: $current_used bytes"
            ;;
    esac
    return 0
}

run_single_ini_test() {
    mode=$1
    ini_path=$2
    tests=$3

    echo "[INFO] Testing mode: $mode"
    echo "[INFO] INI file: $(basename $ini_path)"

    # 检查 INI 文件是否存在
    if [ ! -f "$ini_path" ]; then
        echo "[ERROR] INI file not found: $ini_path"
        result=$TEST_FAIL
        return 1
    fi

    cp "$ini_path" "$INI_DST_PATH"
    if [ $? -ne 0 ]; then
        echo "[ERROR] Failed to copy INI file to $INI_DST_PATH"
        result=$TEST_FAIL
        return 1
    fi

    for i in $tests; do
        echo "========== Running test case $i =========="

        check_ion_heap 1

        # 对于 rgb_bypass 模式，添加额外参数
        if [ "$mode" = "rgb_bypass" ]; then
            $UT_BIN_DIR/$UT_BIN_NAME $i 3 < $INPUT_FILE | tee $OUT_FILE
        else
            $UT_BIN_DIR/$UT_BIN_NAME $i < $INPUT_FILE | tee $OUT_FILE
        fi
        
        verify
        if [ $check_ret != 0 ]; then
            echo "[FAIL] Test case $i failed for $(basename $ini_path)"
            result=$TEST_FAIL
            return 1
        fi
        echo "[PASS] Test case $i passed"
        
        # 对于 case 13，额外进行寄存器比对
        if [ "$i" = "13" ]; then
            echo ""
            echo "========== Verifying register dump for case 13 =========="

            # 等待dump文件生成
            sleep 1

            if compare_register_fields "$VI_REGISTER_DUMP" "$VI_REGISTER_GOLDEN"; then
                echo "[PASS] Register verification passed for case 13"
            else
                echo "[FAIL] Register verification failed for case 13"
                result=$TEST_FAIL
                return 1
            fi
            echo ""
        fi

        echo "========== Final memory leak check =========="
        if ! check_ion_heap 2; then
            echo "[FAIL] Memory leak detected for $(basename $ini_path)"
            result=$TEST_FAIL
            return 1
        fi

        sleep $SLEEP_SECONDS
    done

    echo "[SUCCESS] All tests passed for $(basename $ini_path)"
    return 0
}

run_folder_tests() {
    folder_name=$1
    test_cases=$2
    folder_path="$RES_DIR/$folder_name"

    echo ""
    echo "========================================="
    echo "Testing folder: $folder_name"
    echo "Test cases: $test_cases"
    echo "========================================="

    # 检查文件夹是否存在
    if [ ! -d "$folder_path" ]; then
        echo "[WARN] Folder not found: $folder_path, skipping..."
        return 0
    fi

    # 查找所有 INI 文件（匹配 *.ini 或 *.ini.* 格式）
    ini_files=$(find "$folder_path" -maxdepth 1 \( -name "*.ini" -o -name "*.ini.*" \) -type f | sort)
    
    if [ -z "$ini_files" ]; then
        echo "[WARN] No INI files found in $folder_name, skipping..."
        return 0
    fi

    supported_ini_files=""
    for ini_file in $ini_files; do
        if ! is_supported_ini "$ini_file"; then
            echo "[WARN] Skip unsupported INI: $(basename $ini_file)"
            continue
        fi
        supported_ini_files="$supported_ini_files
$ini_file"
    done
    ini_files=$(echo "$supported_ini_files" | sed '/^$/d')

    if [ -z "$ini_files" ]; then
        echo "[WARN] No supported INI files found in $folder_name, skipping..."
        return 0
    fi

    ini_count=$(echo "$ini_files" | wc -l)
    echo "[INFO] Found $ini_count INI file(s) in $folder_name"

    # 遍历所有 INI 文件
    count=0
    for ini_file in $ini_files; do
        count=$((count + 1))
        echo ""
        echo "--- Testing ($count/$ini_count): $(basename $ini_file) ---"
        
        run_single_ini_test "$folder_name" "$ini_file" "$test_cases" || return 1
        
        echo "[PASS] ($count/$ini_count) $(basename $ini_file) completed successfully"
    done

    echo ""
    echo "[SUCCESS] All $ini_count INI file(s) in folder '$folder_name' passed"
    return 0
}

run_all_tests() {
    for folder in $TEST_FOLDERS; do
        test_cases=$(get_test_cases "$folder")
        
        if [ -z "$test_cases" ]; then
            echo "[WARN] No test cases defined for folder: $folder, skipping..."
            continue
        fi
        
        run_folder_tests "$folder" "$test_cases" || return 1
    done
    
    return 0
}

# 主程序
env_check
sample_check $UT_BIN_NAME
touch $INPUT_FILE

echo "========================================="
echo "VI Unit Test - Automated Test Suite"
echo "Test iterations: $TEST_TIMES"
echo "========================================="

for t in $(seq 1 $TEST_TIMES); do
    if [ $TEST_TIMES -gt 1 ]; then
        echo ""
        echo "========================================="
        echo "Test iteration $t of $TEST_TIMES"
        echo "========================================="
    fi
    
    run_all_tests || break
    
    if [ $TEST_TIMES -gt 1 ]; then
        echo "[INFO] Iteration $t completed successfully"
    fi
done

clean_tmp_files

echo ""
echo "========================================="
echo "middleware $UT_BIN_NAME $result"
echo "========================================="
