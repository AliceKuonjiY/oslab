#!/usr/bin/python3

import sys
import re
import time
from collections import OrderedDict

def draw_ascii_dashboard(data):
    # 在终端绘制ASCII仪表盘
    print("\033c")  # 清屏
    print("=" * 70)

    max_name_len = max(len(name) for name in data.keys()) if data else 0
    max_bar_length = 50

    for name, value in data.items():
        # 绘制条形图
        bar_length = int(value * max_bar_length / 100)
        bar = '█' * bar_length + ' ' * (max_bar_length - bar_length)

        # 格式化输出
        name_pad = name.ljust(max_name_len)
        print(f"{name_pad} [{bar}] {value:.1f}%")
    print("=" * 70)

def parse_line(line):
    # 解析输入行并返回有序字典
    pattern = r'(\w+) \((\d+\.?\d*)%\)'
    matches = re.findall(pattern, line)
    return OrderedDict((name, float(value)) for name, value in matches)

if __name__ == "__main__":
    # 输入数据
    while True:
        all_lines = ""
        for i in range(5):
            line = sys.stdin.readline()
            all_lines += " " + line
        if all_lines:
            new_data = parse_line(all_lines)
            if new_data:
                draw_ascii_dashboard(new_data)
        else:
            time.sleep(0.1)
        _ = sys.stdin.readline()
