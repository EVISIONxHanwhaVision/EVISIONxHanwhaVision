# LXD 가이드

우분투 24.04 가상머신(VM)에서 진행합니다. 시작하기 전에 VM 스냅샷을 찍어두세요. 명령어는 **한 줄씩** 입력합니다.

🟦는 `central`, 🟩는 `client` 창에서 치라는 뜻이고, 📸는 캡처하면 좋은 장면입니다.

## 1단계. 코드 받기

VM에서 터미널을 엽니다(`Ctrl+Alt+T`). 코드를 받는 프로그램인 git을 설치합니다.

```bash
sudo apt install -y git
```

`sudo`는 관리자 권한으로 실행한다는 뜻입니다. 비밀번호를 물으면 VM 비밀번호를 치세요. 화면에 글자가 안 보여도 입력되고 있습니다.

```bash
git clone https://github.com/EVISIONxHanwhaVision/EVISIONxHanwhaVision.git
```

받은 폴더로 이동합니다. `cd`는 폴더를 옮기는 명령입니다.

```bash
cd EVISIONxHanwhaVision/week3
```

```bash
ls
```

✅ `README.md`, `up.sh`, `example`이 보이면 성공입니다.

## 2단계. 서버 두 대 만들기

```bash
sudo bash up.sh
```

우분투 서버 두 대를 만들고 필요한 프로그램을 설치합니다. 몇 분 걸리고 글자가 많이 지나갑니다.

✅ 마지막에 `ALL DONE`이 나오면 성공입니다.

서버가 켜져 있는지 확인합니다.

```bash
sudo lxc list
```

✅ `central`과 `client`가 `RUNNING`입니다. 📸

이제 `client`가 비밀번호 없이 `central`에 접속하도록 SSH 키를 등록합니다. 키는 열쇠, `central`에 등록하는 공개키는 자물쇠라고 생각하면 됩니다.

```bash
sudo bash example/keys.sh
```

✅ `OK: client can log in to central with its SSH key`가 나옵니다.

## 3단계. 서버에 들어가서 설정하기

터미널을 **두 개 더** 열어 나란히 놓습니다.

🟦 **터미널 1:** `central`에 들어갑니다.

```bash
sudo lxc exec central -- sudo -iu ubuntu
```

✅ 줄 맨 앞이 `ubuntu@central`로 바뀝니다.

```bash
cd week3/example
```

```bash
sudo bash central-setup.sh
```

✅ `central is ready`가 나옵니다. **이게 나온 다음에** `client`로 넘어가세요.

🟩 **터미널 2:** `client`에 들어갑니다.

```bash
sudo lxc exec client -- sudo -iu ubuntu
```

```bash
cd week3/example
```

```bash
sudo bash client-setup.sh
```

✅ `client is ready`가 나옵니다. `central`의 폴더도 이때 마운트됩니다.

🟦🟩 **양쪽 모두에서** C 코드를 실행 파일로 만듭니다.

```bash
make
```

✅ `gcc ...`로 시작하는 줄이 세 개 나옵니다.

## 4단계. 마운트 확인하기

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

## 5단계. 백업하기

🟩 **client**에서 백업 스크립트를 실행합니다.

```bash
sudo bash backup.sh
```

✅ `Backup done: 날짜_시간.tar.gz (local + central)`이 나옵니다.

🟦 **central**에 백업이 도착했는지 봅니다.

```bash
ls -l /srv/hub/backup
```

✅ 같은 이름의 `.tar.gz` 파일이 보이면 성공입니다. 📸

이제 🟩 **client**에서 7번 연속으로 실행해 보세요.

```bash
for i in {1..7}; do sudo bash backup.sh; sleep 1; done
```

🟦 **central**에서 다시 `ls -l /srv/hub/backup`을 치면 **5개만** 남아 있습니다. 오래된 백업은 스크립트가 자동으로 지웁니다.

## 6단계. 1:1 채팅하기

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

**채팅을 끄지 말고**, VM의 새 터미널에서 실행 중인 프로세스를 봅니다.

```bash
sudo lxc exec central -- ps -C talk -o pid,ppid,stat,cmd
```

✅ `./talk`이 두 줄 나오고, 아랫줄의 PPID가 윗줄의 PID와 같습니다. 📸

- **PID**는 실행 중인 프로그램의 번호, **PPID**는 그 프로그램을 만든 부모의 번호입니다.
- `talk`은 `fork()`로 자신을 둘로 나눠, 부모는 내가 친 글자를 보내고 자식은 상대의 메시지를 받습니다.

다 봤으면 🟩 **client**에서 `Ctrl+D`를 눌러 채팅을 끕니다.

## 7단계. 헬스체크하기

**헬스체크**는 서버가 정상인지 주기적으로 점검하는 일입니다.

🟩 **client**에서 한 번 점검합니다.

```bash
sudo bash health.sh check
```

✅ `disk`, `memory`, `mount`, `backup`이 모두 `[OK  ]`로 나옵니다. 📸

이제 결과를 5초마다 `central`로 보냅니다. 🟦 **central**에서 받는 프로그램을 켭니다.

```bash
./server
```

🟩 **client**에서 점검 결과를 보냅니다. `|`는 왼쪽 명령의 결과를 오른쪽 명령에 넘긴다는 뜻입니다.

```bash
sudo bash health.sh watch 5 | ./client central
```

✅ `central`에 5초마다 `[recv] ... OK`가 나타납니다.

일부러 고장 내보겠습니다. VM의 새 터미널에서 마운트를 끊습니다.

```bash
sudo lxc exec client -- umount /mnt/hub
```

✅ 몇 초 뒤 `OK`가 `WARN: mount`로 바뀝니다. 📸

다시 연결하면 `OK`로 돌아옵니다.

```bash
sudo lxc exec client -- mount /mnt/hub
```

끝났으면 양쪽에서 `Ctrl+C`를 눌러 끕니다. 수고하셨습니다! 🎉

## 막혔을 때

| 증상 | 해결 |
|---|---|
| 붙여넣으면 `^[[200~`이 섞임 | 지우고 한 줄씩 다시 붙여넣기 |
| `No such file or directory` | 줄 맨 앞을 보고 어느 서버인지, `week3/example` 폴더인지 확인 |
| `Container 'central' already exists` | 이미 만들어져 있음. 2단계의 `sudo lxc list`부터 이어서 하기 |
| VM을 껐다 켰음 | `sudo lxc start central client` 후 다시 들어가기 |
| `mount`가 `WARN`으로 나옴 | `client`에서 `sudo mount /mnt/hub` |

처음부터 다시 하려면 서버를 지우고 2단계부터 합니다. 서버 안에서 만든 파일도 사라집니다.

```bash
sudo lxc delete -f central client
```
