import os, re, signal, subprocess, sys, threading, time
from pathlib import Path

PORT = "9000"
FORBIDDEN = {
    "스레드": r"\b(pthread_create|thrd_create|CLONE_THREAD|CLONE_VM)\b|#\s*pragma\s+omp\b",
    "공유 메모리": r"\b(shmget|shmat|shm_open|memfd_create|MAP_SHARED|MAP_SHARED_VALIDATE)\b",
}
IGNORE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.S)
procs = []


class Proc:
    def __init__(self, name, *cmd):
        self.name, self.out = name, ""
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
    out = subprocess.run(["ps", "--ppid", str(server.p.pid), "-o", "stat="],
                         capture_output=True, text=True).stdout
    return out.split()


def find_forbidden(folder):
    for path in sorted(Path(folder).rglob("*")):
        if path.suffix not in (".c", ".h") or not path.is_file():
            continue
        code = path.read_text(encoding="utf-8", errors="replace")
        code = IGNORE.sub(lambda m: " " + "\n" * m[0].count("\n"), code)
        for no, line in enumerate(code.split("\n"), 1):
            for kind, pattern in FORBIDDEN.items():
                if m := re.search(pattern, line):
                    yield path.as_posix(), no, kind, m[0]


def check_forbidden(folder):
    found = list(find_forbidden(folder))
    for path, no, kind, name in found:
        print(f"::error file={path},line={no}::{kind} 사용 금지: {name} (fork()와 파이프로 구현해 주세요)")
    check("스레드/공유 메모리 미사용", lambda: not found, timeout=0)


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
    carol.p.stdin.close()
    for c, mark in marks.items():
        check(f"carol 퇴장 알림이 {c.name}에게 도착", lambda: "carol" in c.out[mark:])
    check("퇴장한 자식 프로세스 정리 (좀비 없음)",
          lambda: len(children(server)) == before - 1
          and not any(s.startswith("Z") for s in children(server)))

    talk(alice, [bob], "still-alive")
    join("dave")


if __name__ == "__main__":
    folder = os.path.abspath(sys.argv[1])
    host = subprocess.run(["hostname", "-I"], capture_output=True, text=True).stdout.split()[0]
    try:
        check_forbidden(sys.argv[1])
        main(folder, host)
        print("🎉 필수 기능 통과")
    except (AssertionError, OSError) as e:
        print(f"::error::검사 실패: {e}")
        for p in procs:
            print(f"----- {p.name} 출력 -----\n{p.out}")
        sys.exit(1)
    finally:
        for p in procs:
            try:
                os.killpg(p.p.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
