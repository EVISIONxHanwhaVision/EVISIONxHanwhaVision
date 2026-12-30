"""4주차 채팅 서버 검사. 사용법: python3 chat_test.py 과제폴더"""
import os, signal, subprocess, sys, threading, time

PORT = "9000"
procs = []


class Proc:
    """프로그램을 실행하고 출력을 계속 모아 둔다."""
    def __init__(self, name, *cmd):
        self.name, self.out = name, ""
        # stdbuf -oL: 파이프로 연결해도 printf 출력이 줄 단위로 바로 나오게 함
        self.p = subprocess.Popen(["stdbuf", "-oL", *cmd], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  start_new_session=True)
        procs.append(self)
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        while data := os.read(self.p.stdout.fileno(), 4096):
            self.out += data.decode("utf-8", "replace")

    def say(self, text):
        self.p.stdin.write((text + "\n").encode())
        self.p.stdin.flush()


def check(title, condition, timeout=5):
    """condition이 timeout초 안에 참이 되면 통과."""
    end = time.time() + timeout
    while not (ok := condition()) and time.time() < end:
        time.sleep(0.1)
    line = f"{'✅' if ok else '❌'} {title}"
    print(line, flush=True)
    if path := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(path, "a", encoding="utf-8") as f:
            f.write(f"- {line}\n")
    if not ok:
        raise AssertionError(title)


def listening():
    return PORT in subprocess.run(["ss", "-ltnH", f"sport = :{PORT}"],
                                  capture_output=True, text=True).stdout


def children(server):
    """server의 자식 프로세스 STAT 목록. 예) ['S', 'S', 'Z']"""
    out = subprocess.run(["ps", "--ppid", str(server.p.pid), "-o", "stat="],
                         capture_output=True, text=True).stdout
    return out.split()


def main(folder, host):
    server = Proc("server", f"{folder}/server", PORT)
    check("서버가 9000번 포트에서 대기", listening)

    def join(nick):
        c = Proc(nick, f"{folder}/client", host, PORT, nick)
        check(f"{nick} 접속 (Connected as {nick})", lambda: f"Connected as {nick}" in c.out)
        check(f"{nick} 입장 알림 (* {nick} joined)", lambda: f"* {nick} joined" in server.out)
        return c

    alice, bob, carol = join("alice"), join("bob"), join("carol")

    def talk(sender, receivers, text):
        sender.say(text)
        for r in receivers:
            check(f"{sender.name} → {r.name} 메시지 전달", lambda: text in r.out)

    talk(alice, [bob, carol], "hello-from-alice")
    talk(bob, [alice, carol], "hello-from-bob")
    talk(carol, [alice, bob], "hello-from-carol")

    check("접속자마다 자식 프로세스 생성 (3개 이상)", lambda: len(children(server)) >= 3)
    before = len(children(server))

    marks = {c: len(c.out) for c in (alice, bob)}
    carol.p.stdin.close()  # Ctrl+D
    for c, mark in marks.items():
        check(f"carol 퇴장 알림이 {c.name}에게 도착", lambda: "carol" in c.out[mark:])
    check("퇴장한 자식 프로세스 정리 (좀비 없음)",
          lambda: len(children(server)) == before - 1
          and not any(s.startswith("Z") for s in children(server)))

    # SIGCHLD 때문에 select()/accept()가 EINTR로 끊겨 서버가 죽는 실수를 잡는다
    talk(alice, [bob], "still-alive")
    join("dave")


if __name__ == "__main__":
    folder = os.path.abspath(sys.argv[1])
    # 127.0.0.1이 아닌 실제 IP로 접속해, 외부 접속이 되는 서버인지 확인
    host = subprocess.run(["hostname", "-I"], capture_output=True, text=True).stdout.split()[0]
    try:
        main(folder, host)
        print("🎉 필수 기능 통과")
    except (AssertionError, OSError) as e:
        print(f"::error::채팅 검사 실패: {e}")
        for p in procs:
            print(f"----- {p.name} 출력 -----\n{p.out}")
        sys.exit(1)
    finally:
        for p in procs:
            try:
                os.killpg(p.p.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
