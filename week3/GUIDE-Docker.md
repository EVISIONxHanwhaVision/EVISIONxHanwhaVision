# Docker 가이드

윈도우나 맥에서 [Docker Desktop](https://www.docker.com/products/docker-desktop/)으로 진행합니다. 명령어는 **한 줄씩** 입력합니다.

🟦는 `central`, 🟩는 `client` 창에서 치라는 뜻이고, 📸는 캡처하면 좋은 장면입니다.

## 1단계. 준비하기

1. **Docker Desktop을 켜고** `Engine running`이 될 때까지 기다립니다.
2. 깃허브 저장소의 초록색 **Code → Download ZIP**을 눌러 받고 압축을 풉니다.
3. 터미널을 엽니다. 윈도우는 **PowerShell**, 맥은 **터미널**입니다.
4. `cd`와 한 칸을 친 뒤, 압축을 푼 **`week3` 폴더를 터미널로 끌어다 놓고** Enter를 누릅니다.

```bash
ls
```

✅ `README.md`, `up.sh`, `example`이 보이면 성공입니다.

도커가 켜졌는지 확인합니다.

```bash
docker ps
```

✅ `CONTAINER ID   IMAGE ...` 제목 줄이 나오면 준비된 것입니다.

## 2단계. 서버 두 대 만들기

두 서버가 통신할 네트워크를 만듭니다.

```bash
docker network create --subnet 10.88.0.0/24 lab
```

중앙 서버를 만듭니다.

```bash
docker run -dit --name central --hostname central --network lab --ip 10.88.0.10 -e TZ=KST-9 ubuntu:24.04
```

클라이언트 서버를 만듭니다. 마운트를 하려면 권한이 더 필요해서 옵션이 깁니다.

```bash
docker run -dit --name client --hostname client --network lab --ip 10.88.0.11 -e TZ=KST-9 --cap-add SYS_ADMIN --device /dev/fuse --security-opt apparmor=unconfined ubuntu:24.04
```

```bash
docker ps
```

✅ `central`과 `client`의 STATUS가 `Up`입니다. 📸

예시 코드를 두 서버에 복사합니다.

```bash
docker cp example/. central:/root/
```

```bash
docker cp example/. client:/root/
```

## 3단계. 서버에 들어가서 프로그램 설치하기

터미널을 **두 개 더** 열어 나란히 놓습니다.

🟦 **터미널 1:** `central`에 들어갑니다.

```bash
docker exec -it central bash
```

✅ 줄 맨 앞이 `root@central`로 바뀝니다.

```bash
cd ~
```

```bash
apt-get update
```

```bash
DEBIAN_FRONTEND=noninteractive apt-get install -y openssh-server gcc make procps
```

🟩 **터미널 2:** `client`에 들어갑니다.

```bash
docker exec -it client bash
```

```bash
cd ~
```

```bash
apt-get update
```

```bash
DEBIAN_FRONTEND=noninteractive apt-get install -y openssh-client sshfs gcc make procps
```

🟦🟩 설치가 끝나면 **양쪽 모두에서** C 코드를 실행 파일로 만듭니다.

```bash
make
```

✅ `gcc ...`로 시작하는 줄이 세 개 나옵니다.

## 4단계. 두 서버 연결하기

`client`가 비밀번호 없이 `central`에 접속하도록 SSH 키를 등록합니다. 키는 열쇠, `central`에 등록하는 공개키는 자물쇠라고 생각하면 됩니다.

🟩 **client**에서 키를 만듭니다.

```bash
ssh-keygen -t ed25519 -N "" -f ~/.ssh/id_ed25519
```

🟦 **central**에서 필요한 폴더를 만들고 SSH 서버를 켭니다.

```bash
mkdir -p /srv/hub/backup /home/ubuntu/.ssh
```

```bash
service ssh start
```

**내 컴퓨터의 터미널**(서버에 들어가지 않은 창)에서 공개키를 `central`로 옮깁니다.

```bash
docker cp client:/root/.ssh/id_ed25519.pub client.pub
```

```bash
docker cp client.pub central:/home/ubuntu/.ssh/authorized_keys
```

🟦 **central**에서 파일의 주인과 권한을 맞춥니다. 이게 틀리면 SSH가 키를 받아주지 않습니다.

```bash
chown -R ubuntu:ubuntu /home/ubuntu /srv/hub/backup
```

```bash
chmod 700 /home/ubuntu/.ssh
```

```bash
chmod 600 /home/ubuntu/.ssh/authorized_keys
```

🟩 **client**에서 접속해 봅니다. 물어보면 `yes`를 입력하세요.

```bash
ssh ubuntu@central hostname
```

✅ 비밀번호를 묻지 않고 `central`이 나오면 성공입니다.

🟩 **client**에서 `central`의 폴더를 마운트합니다.

```bash
mkdir -p /mnt/hub
```

```bash
sshfs ubuntu@central:/srv/hub/backup /mnt/hub
```

🟩 이어서 **client**에 백업할 폴더를 준비합니다. 백업 스크립트가 사용하는 폴더와 그룹입니다.

```bash
groupadd -f audit
```

```bash
mkdir -p /srv/backup /srv/project/releases/v2
```

```bash
ln -sfn releases/v2 /srv/project/current
```

```bash
echo "hello" > /srv/project/releases/v2/app.txt
```

## 5단계. 마운트 확인하기

**마운트**는 다른 서버의 폴더를 내 폴더처럼 쓰는 것입니다. 지금 `client`의 `/mnt/hub`를 열면 실제로는 `central`의 `/srv/hub/backup`이 열립니다.

🟩 **client**에서 연결 상태를 봅니다.

```bash
findmnt -o TARGET,SOURCE,FSTYPE /mnt/hub
```

✅ `ubuntu@central:/srv/hub/backup`과 `fuse.sshfs`가 보이면 연결된 것입니다.

🟦 **central**에서 빈 파일 5개를 만듭니다. `{1..5}`는 1부터 5까지라는 뜻입니다.

```bash
touch /srv/hub/backup/file{1..5}
```

🟩 **client**에서 폴더를 봅니다.

```bash
ls /mnt/hub
```

✅ `client`에서는 만든 적이 없는데 `file1`~`file5`가 보입니다. 📸

🟩 이번에는 **client**에서 파일을 만듭니다.

```bash
touch /mnt/hub/file6
```

🟦 **central**에서 확인합니다.

```bash
ls /srv/hub/backup
```

✅ `file6`까지 보이면 성공입니다. 📸

다음 단계를 위해 🟦 **central**에서 연습 파일을 지웁니다.

```bash
rm -f /srv/hub/backup/file*
```

## 6단계. 백업하기

🟩 **client**에서 백업 스크립트를 실행합니다.

```bash
bash backup.sh
```

✅ `Backup done: 날짜_시간.tar.gz (local + central)`이 나옵니다.

🟦 **central**에 백업이 도착했는지 봅니다.

```bash
ls -l /srv/hub/backup
```

✅ 같은 이름의 `.tar.gz` 파일이 보이면 성공입니다. 📸

이제 🟩 **client**에서 7번 연속으로 실행해 보세요.

```bash
for i in {1..7}; do bash backup.sh; sleep 1; done
```

🟦 **central**에서 다시 `ls -l /srv/hub/backup`을 치면 **5개만** 남아 있습니다. 오래된 백업은 스크립트가 자동으로 지웁니다.

## 7단계. 1:1 채팅하기

🟦 **central**을 먼저 켭니다.

```bash
./talk
```

✅ `Waiting on port 9000...`이 나오고 기다립니다.

🟩 **client**에서 접속합니다.

```bash
./talk central
```

✅ 양쪽에 `Connected`가 나옵니다. 아무 말이나 치고 Enter를 누르면 상대 화면에 나타납니다. 📸

**채팅을 끄지 말고**, 내 컴퓨터의 새 터미널에서 실행 중인 프로세스를 봅니다.

```bash
docker exec central ps -C talk -o pid,ppid,stat,cmd
```

✅ `./talk`이 두 줄 나오고, 아랫줄의 PPID가 윗줄의 PID와 같습니다. 📸

- **PID**는 실행 중인 프로그램의 번호, **PPID**는 그 프로그램을 만든 부모의 번호입니다.
- `talk`은 `fork()`로 자신을 둘로 나눠, 부모는 내가 친 글자를 보내고 자식은 상대의 메시지를 받습니다.

다 봤으면 🟩 **client**에서 `Ctrl+D`를 눌러 채팅을 끕니다.

## 8단계. 헬스체크하기

**헬스체크**는 서버가 정상인지 주기적으로 점검하는 일입니다.

🟩 **client**에서 한 번 점검합니다.

```bash
bash health.sh check
```

✅ `disk`, `memory`, `mount`, `backup`이 모두 `[OK  ]`로 나옵니다. 📸

이제 결과를 5초마다 `central`로 보냅니다. 🟦 **central**에서 받는 프로그램을 켭니다.

```bash
./server
```

🟩 **client**에서 점검 결과를 보냅니다. `|`는 왼쪽 명령의 결과를 오른쪽 명령에 넘긴다는 뜻입니다.

```bash
bash health.sh watch 5 | ./client central
```

✅ `central`에 5초마다 `[recv] ... OK`가 나타납니다.

일부러 고장 내보겠습니다. 내 컴퓨터의 새 터미널에서 마운트를 끊습니다.

```bash
docker exec client umount /mnt/hub
```

✅ 몇 초 뒤 `OK`가 `WARN: mount`로 바뀝니다. 📸

다시 연결하면 `OK`로 돌아옵니다.

```bash
docker exec client sshfs ubuntu@central:/srv/hub/backup /mnt/hub
```

끝났으면 양쪽에서 `Ctrl+C`를 눌러 끕니다. 수고하셨습니다! 🎉

## 막혔을 때

| 증상 | 해결 |
|---|---|
| `error during connect ... The system cannot find the file` | Docker Desktop이 꺼져 있음. 켜고 기다리기 |
| `ubuntu@central's password:`가 나옴 | 키 등록이 안 된 것. `Ctrl+C`로 나와 4단계의 `docker cp`부터 다시 |
| `Could not resolve hostname central` | 내 컴퓨터에서 친 것. `root@client` 창에서 치기 |
| `Connection refused` | `central`에서 `service ssh start` |
| `No such file or directory` | 줄 맨 앞을 보고 어느 서버인지 확인하고 `cd ~` |
| 컨테이너나 컴퓨터를 껐다 켰음 | 아래 순서대로 다시 연결 |

껐다 켜면 SSH 서버와 마운트가 풀립니다. 내 컴퓨터의 터미널에서 다시 연결합니다.

```bash
docker start central client
```

```bash
docker exec central service ssh start
```

```bash
docker exec client sshfs ubuntu@central:/srv/hub/backup /mnt/hub
```

처음부터 다시 하려면 서버를 지우고 2단계의 `central` 만들기부터 합니다. 서버 안에서 만든 파일도 사라집니다.

```bash
docker rm -f central client
```
