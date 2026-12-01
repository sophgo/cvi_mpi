#!/usr/bin/env python3
"""
clog TCP 日志接收器
用于在 PC 上接收从嵌入式设备发送过来的实时日志

使用方法:
    python clog_tcp_client.py <设备IP> [端口] [选项]

示例:
    # 接收日志并显示在终端，自动保存到按日期分类的文件夹
    python clog_tcp_client.py 192.168.1.100

    # 使用过滤器
    python clog_tcp_client.py 192.168.1.100 --grep '"ERROR" || "WARN"'
    python clog_tcp_client.py 192.168.1.100 --grep '"ISP" && !"DEBUG"'

    # 回放日志文件
    python clog_tcp_client.py --replay 20260115/20260115_1_001.txt --grep '"ERROR"'
"""

import socket
import sys
import argparse
import time
from datetime import datetime
import signal
import os
import re

# ANSI 颜色代码
class Colors:
    RESET = '\033[0m'
    BOLD = '\033[1m'

    # 日志级别颜色 - 只为警告和错误着色
    ASSERT = '\033[1;35m'   # 紫色加粗 (ASSERT)
    ERROR = '\033[1;31m'    # 红色加粗 (ERROR)
    WARN = '\033[1;33m'     # 黄色加粗 (WARN)

# 日志文件管理器
class LogFileManager:
    def __init__(self, base_dir="."):
        self.base_dir = base_dir
        self.date_folder = None
        self.current_file = None
        self.file_handle = None
        self.current_size = 0
        self.max_size = 10 * 1024 * 1024  # 10MB
        self.connection_count = 0
        self.file_sequence = 1

    def _scan_existing_logs(self):
        """扫描已有的日志文件，获取最大的连接次数"""
        if not self.date_folder or not os.path.exists(self.date_folder):
            return 0

        date_str = datetime.now().strftime("%Y%m%d")
        max_connection = 0

        # 匹配文件名格式: YYYYMMDD_连接次数_序号.txt
        pattern = re.compile(rf'{date_str}_(\d+)_(\d+)\.txt')

        try:
            for filename in os.listdir(self.date_folder):
                match = pattern.match(filename)
                if match:
                    conn_num = int(match.group(1))
                    if conn_num > max_connection:
                        max_connection = conn_num
        except Exception as e:
            print(f"扫描日志文件失败: {e}", file=sys.stderr)

        return max_connection

    def new_connection(self):
        """新连接时增加连接计数并创建新文件"""
        # 首先创建日期文件夹
        if not self.date_folder:
            self._create_date_folder()

        # 扫描已有文件，获取最大连接次数
        max_conn = self._scan_existing_logs()

        # 新连接使用下一个连接次数
        self.connection_count = max_conn + 1
        self.file_sequence = 1

        if max_conn > 0:
            print(f"检测到已有日志文件，开始第 {self.connection_count} 次连接", file=sys.stderr)

        self._create_new_file()

    def _create_date_folder(self):
        """创建日期文件夹"""
        date_str = datetime.now().strftime("%Y%m%d")
        self.date_folder = os.path.join(self.base_dir, date_str)
        if not os.path.exists(self.date_folder):
            os.makedirs(self.date_folder)
            print(f"创建日志目录: {self.date_folder}", file=sys.stderr)
        return self.date_folder

    def _create_new_file(self):
        """创建新的日志文件"""
        if self.file_handle:
            self.file_handle.close()

        if not self.date_folder:
            self._create_date_folder()

        date_str = datetime.now().strftime("%Y%m%d")
        filename = f"{date_str}_{self.connection_count}_{self.file_sequence:03d}.txt"
        filepath = os.path.join(self.date_folder, filename)

        self.current_file = filepath
        self.file_handle = open(filepath, 'w', encoding='utf-8')
        self.current_size = 0
        print(f"创建日志文件: {filepath}", file=sys.stderr)

    def write(self, line):
        """写入日志行"""
        if not self.file_handle:
            self._create_new_file()

        line_data = line + '\n'
        line_bytes = line_data.encode('utf-8')

        # 检查是否需要切分文件
        if self.current_size + len(line_bytes) > self.max_size:
            self.file_sequence += 1
            self._create_new_file()

        self.file_handle.write(line_data)
        self.file_handle.flush()
        self.current_size += len(line_bytes)

    def close(self):
        """关闭文件"""
        if self.file_handle:
            self.file_handle.close()
            self.file_handle = None

# 过滤器表达式解析器
class FilterExpression:
    def __init__(self, expression):
        self.expression = expression if expression else ""

    def _tokenize(self, expr):
        """将表达式分解为tokens"""
        tokens = []
        i = 0
        while i < len(expr):
            # 跳过空格
            if expr[i].isspace():
                i += 1
                continue

            # 双引号字符串
            if expr[i] == '"':
                j = i + 1
                while j < len(expr) and expr[j] != '"':
                    if expr[j] == '\\' and j + 1 < len(expr):
                        j += 2
                    else:
                        j += 1
                if j < len(expr):
                    tokens.append(('STRING', expr[i+1:j]))
                    i = j + 1
                else:
                    raise ValueError(f"未闭合的引号: {expr[i:]}")
                continue

            # 运算符
            if expr[i:i+2] == '&&':
                tokens.append(('AND', '&&'))
                i += 2
                continue
            if expr[i:i+2] == '||':
                tokens.append(('OR', '||'))
                i += 2
                continue
            if expr[i] == '!':
                tokens.append(('NOT', '!'))
                i += 1
                continue
            if expr[i] == '(':
                tokens.append(('LPAREN', '('))
                i += 1
                continue
            if expr[i] == ')':
                tokens.append(('RPAREN', ')'))
                i += 1
                continue

            # 其他字符
            i += 1

        return tokens

    def _parse_primary(self, tokens, pos):
        """解析基本表达式"""
        if pos >= len(tokens):
            return None, pos

        token_type, token_value = tokens[pos]

        if token_type == 'NOT':
            expr, pos = self._parse_primary(tokens, pos + 1)
            return ('NOT', expr), pos
        elif token_type == 'LPAREN':
            expr, pos = self._parse_or(tokens, pos + 1)
            if pos < len(tokens) and tokens[pos][0] == 'RPAREN':
                return expr, pos + 1
            raise ValueError("缺少右括号")
        elif token_type == 'STRING':
            return ('STRING', token_value), pos + 1
        else:
            raise ValueError(f"意外的token: {token_value}")

    def _parse_and(self, tokens, pos):
        """解析AND表达式"""
        left, pos = self._parse_primary(tokens, pos)

        while pos < len(tokens) and tokens[pos][0] == 'AND':
            pos += 1
            right, pos = self._parse_primary(tokens, pos)
            left = ('AND', left, right)

        return left, pos

    def _parse_or(self, tokens, pos):
        """解析OR表达式"""
        left, pos = self._parse_and(tokens, pos)

        while pos < len(tokens) and tokens[pos][0] == 'OR':
            pos += 1
            right, pos = self._parse_and(tokens, pos)
            left = ('OR', left, right)

        return left, pos

    def parse(self):
        """解析表达式"""
        if not self.expression:
            return None

        tokens = self._tokenize(self.expression)
        if not tokens:
            return None

        expr, pos = self._parse_or(tokens, 0)
        if pos != len(tokens):
            raise ValueError(f"表达式解析不完整: {self.expression}")

        return expr

    def _evaluate(self, expr, line):
        """递归评估表达式"""
        if expr is None:
            return True

        if expr[0] == 'STRING':
            return expr[1] in line
        elif expr[0] == 'NOT':
            return not self._evaluate(expr[1], line)
        elif expr[0] == 'AND':
            return self._evaluate(expr[1], line) and self._evaluate(expr[2], line)
        elif expr[0] == 'OR':
            return self._evaluate(expr[1], line) or self._evaluate(expr[2], line)

        return False

    def match(self, line):
        """判断日志行是否匹配过滤条件"""
        try:
            expr = self.parse()
            return self._evaluate(expr, line)
        except:
            return True  # 解析失败时不过滤


class LogReceiver:
    def __init__(self, host, port=5568, grep_filter=None, auto_reconnect=True,
                 encoding='utf-8'):
        self.host = host
        self.port = port
        self.grep_filter = FilterExpression(grep_filter) if grep_filter else None
        self.auto_reconnect = auto_reconnect
        self.encoding = encoding
        self.running = False
        self.sock = None
        self.log_manager = LogFileManager()
        self.bytes_received = 0
        self.lines_received = 0

    def connect(self):
        """连接到日志服务器"""
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.settimeout(5.0)  # 5秒连接超时

            print(f"正在连接到 {self.host}:{self.port}...", file=sys.stderr)
            self.sock.connect((self.host, self.port))
            print(f"✓ 已连接到 {self.host}:{self.port}", file=sys.stderr)

            # 设置接收超时，方便检测断开
            self.sock.settimeout(1.0)
            return True

        except socket.timeout:
            print(f"✗ 连接超时: {self.host}:{self.port}", file=sys.stderr)
            return False
        except ConnectionRefusedError:
            print(f"✗ 连接被拒绝: {self.host}:{self.port}", file=sys.stderr)
            print("  提示: 请确保设备端已启动日志系统并配置为 TCP 模式", file=sys.stderr)
            return False
        except socket.gaierror:
            print(f"✗ 无法解析主机名: {self.host}", file=sys.stderr)
            return False
        except Exception as e:
            print(f"✗ 连接失败: {e}", file=sys.stderr)
            return False

    def disconnect(self):
        """断开连接"""
        if self.sock:
            try:
                self.sock.close()
            except:
                pass
            self.sock = None


    def colorize_log(self, line):
        """为日志行添加颜色 - 只为警告和错误着色"""
        # 识别日志级别：格式为 "时间 线程ID 级别 TAG ..."
        # 级别是单个字母: A E W I D V
        parts = line.split()
        if len(parts) >= 3:
            level = parts[2]  # 第三个字段是级别
            if level == 'A':  # ASSERT
                return Colors.ASSERT + line + Colors.RESET
            elif level == 'E':  # ERROR
                return Colors.ERROR + line + Colors.RESET
            elif level == 'W':  # WARN
                return Colors.WARN + line + Colors.RESET

        return line


    def process_data(self, data):
        """处理接收到的数据"""
        lines = data.split('\n')

        for line in lines:
            if not line:
                continue

            line = line.rstrip()
            self.lines_received += 1

            # 完整日志始终写入文件
            self.log_manager.write(line)

            # 根据过滤条件决定是否输出到终端
            if self.grep_filter and not self.grep_filter.match(line):
                continue

            # 着色并输出到终端
            colored_line = self.colorize_log(line)

            try:
                print(colored_line, flush=True)
            except UnicodeEncodeError:
                print(line.encode('ascii', 'replace').decode('ascii'), flush=True)

    def receive_loop(self):
        """接收循环"""
        buffer = b''

        while self.running:
            try:
                chunk = self.sock.recv(4096)

                if not chunk:
                    # 连接关闭
                    print("\n连接已关闭", file=sys.stderr)
                    return False

                self.bytes_received += len(chunk)
                buffer += chunk

                # 处理完整的行
                try:
                    text = buffer.decode(self.encoding, errors='replace')
                    if '\n' in text:
                        lines = text.split('\n')
                        # 最后一个可能是不完整的行
                        for line in lines[:-1]:
                            if line:
                                self.process_data(line)
                        # 保留不完整的行
                        buffer = lines[-1].encode(self.encoding)
                    else:
                        # 如果buffer太大但没有换行符，直接处理
                        if len(buffer) > 8192:
                            self.process_data(text)
                            buffer = b''
                except Exception as e:
                    # 解码失败，保留buffer继续接收
                    if len(buffer) > 8192:
                        # buffer太大，清空它
                        buffer = b''

            except socket.timeout:
                # 超时是正常的，继续循环
                continue
            except KeyboardInterrupt:
                raise
            except Exception as e:
                print(f"\n接收错误: {e}", file=sys.stderr)
                return False

        return True


    def start(self):
        """启动接收器"""
        self.running = True

        print("=" * 60, file=sys.stderr)
        print("clog 日志接收器已启动", file=sys.stderr)
        print(f"目标: {self.host}:{self.port}", file=sys.stderr)
        if self.grep_filter and self.grep_filter.expression:
            print(f"过滤器: {self.grep_filter.expression}", file=sys.stderr)
        print("按 Ctrl+C 退出", file=sys.stderr)
        print("=" * 60, file=sys.stderr)

        try:
            while self.running:
                if not self.connect():
                    if not self.auto_reconnect:
                        break
                    print("5秒后重试...", file=sys.stderr)
                    time.sleep(5)
                    continue

                # 新连接：创建新的日志文件
                self.log_manager.new_connection()

                # 开始接收
                if not self.receive_loop():
                    # 连接断开
                    self.disconnect()
                    if self.auto_reconnect and self.running:
                        print("3秒后自动重连...", file=sys.stderr)
                        time.sleep(3)
                    else:
                        break
                else:
                    # 正常退出
                    break

        except KeyboardInterrupt:
            print("\n\n收到中断信号，正在退出...", file=sys.stderr)
        finally:
            self.stop()


    def stop(self):
        """停止接收器"""
        self.running = False
        self.disconnect()
        self.log_manager.close()

        print("\n" + "=" * 60, file=sys.stderr)
        print(f"统计信息:", file=sys.stderr)
        print(f"  接收字节数: {self.bytes_received:,}", file=sys.stderr)
        print(f"  接收行数: {self.lines_received:,}", file=sys.stderr)
        if self.log_manager.current_file:
            print(f"  最后日志文件: {self.log_manager.current_file}", file=sys.stderr)
        print("=" * 60, file=sys.stderr)

# 日志回放功能
class LogReplay:
    def __init__(self, log_file, grep_filter=None, encoding='utf-8'):
        self.log_file = log_file
        self.grep_filter = FilterExpression(grep_filter) if grep_filter else None
        self.encoding = encoding
        self.lines_processed = 0
        self.lines_displayed = 0

    def colorize_log(self, line):
        """为日志行添加颜色 - 只为警告和错误着色"""
        parts = line.split()
        if len(parts) >= 3:
            level = parts[2]
            if level == 'A':
                return Colors.ASSERT + line + Colors.RESET
            elif level == 'E':
                return Colors.ERROR + line + Colors.RESET
            elif level == 'W':
                return Colors.WARN + line + Colors.RESET
        return line

    def replay(self):
        """回放日志文件"""
        print("=" * 60, file=sys.stderr)
        print(f"回放日志文件: {self.log_file}", file=sys.stderr)
        if self.grep_filter and self.grep_filter.expression:
            print(f"过滤器: {self.grep_filter.expression}", file=sys.stderr)
        print("=" * 60, file=sys.stderr)

        try:
            with open(self.log_file, 'r', encoding=self.encoding) as f:
                for line in f:
                    line = line.rstrip()
                    if not line:
                        continue

                    self.lines_processed += 1

                    # 根据过滤条件决定是否输出
                    if self.grep_filter and not self.grep_filter.match(line):
                        continue

                    self.lines_displayed += 1
                    colored_line = self.colorize_log(line)

                    try:
                        print(colored_line, flush=True)
                    except UnicodeEncodeError:
                        print(line.encode('ascii', 'replace').decode('ascii'), flush=True)

            print("\n" + "=" * 60, file=sys.stderr)
            print(f"回放完成", file=sys.stderr)
            print(f"  处理行数: {self.lines_processed:,}", file=sys.stderr)
            print(f"  显示行数: {self.lines_displayed:,}", file=sys.stderr)
            print("=" * 60, file=sys.stderr)

        except FileNotFoundError:
            print(f"错误: 文件不存在 - {self.log_file}", file=sys.stderr)
            return False
        except Exception as e:
            print(f"错误: {e}", file=sys.stderr)
            return False

        return True


def main():
    parser = argparse.ArgumentParser(
        description='clog TCP 日志接收器',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog='''
示例:
  # 接收日志（自动保存到日期文件夹）
  %(prog)s 192.168.1.100
  %(prog)s 192.168.1.100 5568

  # 使用过滤器
  %(prog)s 192.168.1.100 --grep '"ERROR" || "WARN"'
  %(prog)s 192.168.1.100 --grep '"ISP" && !"debug"'
  %(prog)s 192.168.1.100 --grep '("error" || "warn") && !"verbose"'

  # 回放日志文件
  %(prog)s --replay 20260115/20260115_1_001.txt
  %(prog)s --replay 20260115/20260115_1_001.txt --grep '"ERROR"'

过滤器语法:
  - 使用双引号包裹关键字: "keyword"
  - 与: &&
  - 或: ||
  - 非: !
  - 括号: ( )
  - 示例: '("error" || "warning") && !"debug"'
        '''
    )

    parser.add_argument('host', nargs='?', help='设备 IP 地址')
    parser.add_argument('port', type=int, nargs='?', default=5568,
                       help='TCP 端口 (默认: 5568)')
    parser.add_argument('--grep', metavar='EXPR',
                       help='过滤表达式，支持 && || ! 和括号')
    parser.add_argument('--replay', metavar='FILE',
                       help='回放日志文件')
    parser.add_argument('--no-reconnect', action='store_true',
                       help='不自动重连')
    parser.add_argument('--encoding', default='utf-8',
                       help='字符编码 (默认: utf-8)')

    args = parser.parse_args()

    # 回放模式
    if args.replay:
        replayer = LogReplay(
            log_file=args.replay,
            grep_filter=args.grep,
            encoding=args.encoding
        )
        replayer.replay()
        return

    # 接收模式
    if not args.host:
        parser.error("需要指定设备 IP 地址或使用 --replay 回放日志")

    receiver = LogReceiver(
        host=args.host,
        port=args.port,
        grep_filter=args.grep,
        auto_reconnect=not args.no_reconnect,
        encoding=args.encoding
    )

    receiver.start()

if __name__ == '__main__':
    main()
