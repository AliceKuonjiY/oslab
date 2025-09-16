import requests
import threading
from time import sleep
import random


def send_request(i):
    sleep(random.uniform(1, 3))  # 随机延时，模拟不同请求间隔
    try:
        print(f"Thread {i}: Sending request...")
        resp = requests.get("http://localhost:8080/cgi-bin/echo", timeout=30)
        print(f"Thread {i}: {resp.status_code}")
    except Exception as e:
        print(f"Thread {i}: Error - {e}")


def main():
    threads = []
    num_threads = 10  # 并发线程数，可根据需要调整
    num_rounds = 5    # 循环次数，可根据需要调整

    for _ in range(num_rounds):
        for i in range(num_threads):
            t = threading.Thread(target=send_request, args=(i,))
            t.start()
            threads.append(t)

        for t in threads:
            t.join()
        threads.clear()


if __name__ == "__main__":
    main()
