# 4주차: 멀티프로세스 채팅 서버

`example` 폴더에 참고할 수 있는 뼈대 코드가 있습니다. 처음부터 직접 만들어도 되고, 필요하면 이 코드를 받아 빈칸을 채워서 구현해도 됩니다.

`server.c`의 빈칸 `TODO 1~4`를 채우면 여러 명이 쓰는 채팅 서버가 완성됩니다. `client.c`는 완성된 코드라 고치지 않아도 됩니다.

| 순서   | 할 일                                      | 채우면 되는 것                    |
| ------ | ------------------------------------------ | --------------------------------- |
| TODO 1 | `fork()`로 접속자마다 자식 프로세스 만들기 | 여러 명이 접속하고 입장 알림이 뜸 |
| TODO 2 | 파이프로 다른 사람에게 메시지 보내기       | 채팅이 됨                         |
| TODO 3 | 쓰지 않는 파이프와 소켓 닫기 (두 군데)     | 퇴장 알림이 뜸                    |
| TODO 4 | 끝난 자식 정리하기                         | 좀비 프로세스가 사라짐            |

## 시작하기

리눅스(VM 또는 Docker)에서 진행합니다. 저장소 폴더에서 한 줄씩 입력하고, `이름`은 본인 영문 이름으로 바꾸세요.

필요한 프로그램이 없다면 먼저 설치합니다. (Docker에서는 `sudo`를 빼세요)

```bash
sudo apt update
sudo apt install -y git gcc make python3 procps iproute2
```

본인 브랜치를 만들고 뼈대 코드를 복사합니다.

```bash
git switch -c week4/이름
cp -r week4/example week4/이름
```

## 실행하기

```bash
cd week4/이름
make
./server 9000
```

터미널을 더 열어 같은 폴더에서 접속합니다.

```bash
./client localhost 9000 alice
```

## 검사하기

저장소의 맨 위 폴더에서 실행합니다. CI와 같은 검사입니다. 코드를 고칠 때마다 `make`부터 다시 하세요.

```bash
python3 .github/scripts/chat_test.py week4/이름
```

처음에는 `alice 입장 알림`에서 ❌가 나오는 것이 정상입니다. TODO를 하나 채울 때마다 다음 단계까지 통과합니다.

## 제출하기

실행 파일(`server`, `client`)은 올리지 않습니다.

```bash
git add week4/이름/server.c week4/이름/client.c week4/이름/Makefile
git commit -m "week4 이름"
git push -u origin week4/이름
```

깃허브의 **Actions** 탭에 ✅가 뜨면 완료입니다.
