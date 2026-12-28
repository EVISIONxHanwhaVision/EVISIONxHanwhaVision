# Evision-HV

> EVI$ION x 한화비전 스터디 및 프로젝트
> C · C++ · Qt · Linux · Raspberry Pi

9주 동안 엣지 디바이스 개발 기초를 함께 공부하고, 이어서 4주 동안 팀 프로젝트를 진행합니다.이 레포는 스터디 전용입니다. 주차별 자료와 과제 제출에만 사용하고, 팀 프로젝트는 EVISIONxHanwhaVision 조직에 별도 레포를 만들어 진행합니다.

---

## 📅 일정

| 주차 | 주제 |
|:---:|:---|
| 0주차 | Git & GitHub (선택) |
| 1주차 | C/C++ |
| – | 기말고사 기간 (2주) |
| 2주차 | Qt |
| 3주차 | 리눅스 |
| 4주차 | 리눅스 |
| 5주차 | 라즈베리파이 |
| 6주차 | 라즈베리파이 |
| 7주차 | 라즈베리파이 |
| 8주차 | 라즈베리파이 |
| 9주차 | 프로젝트 |
| 10주차 | 프로젝트 |
| 11주차 | 프로젝트 |
| 12주차 | 프로젝트 |

---

## 📌 규칙

- 늦은 제출은 **하루까지 1번** 봐드립니다.
- 미제출은 **경고 1회**입니다.
- **경고 2회**가 되면 PM 회의를 거쳐 **퇴출 또는 추가 과제**를 결정합니다.

---

## 📁 레포 구조

```
EVISIONxHanwhaVision/
├── README.md
├── week2/                 # 2주차 Qt
│   ├── README.md          #   과제 안내
│   └── 영문이름/          #   개인 제출 폴더
├── week3/                 # 3주차 리눅스
│   ├── README.md          #   과제 안내
│   ├── GUIDE-*.md, up.sh, example/   # 실습 자료
│   └── 영문이름/          #   개인 제출 폴더
├── weekN/                 # 이후 주차도 같은 구조
├── assignments/           # Qt 공통 파일 (⚠️ 과제를 제출하는 곳이 아닙니다)
│   ├── _common/           #   웹 빌드용 한글 폰트
│   └── _template/         #   Qt 과제 시작용 템플릿
└── .github/               # 자동 검사 (수정 금지)
```

---

## 📝 과제 제출 방법

**브랜치 이름과 폴더 경로를 똑같이 `week주차/영문이름`으로** 맞추면 됩니다.

| | 형식 | 예시 |
|---|---|---|
| 브랜치 | `week주차/영문이름` | `week3/hyeseon` |
| 제출 폴더 | `week주차/영문이름/` | `week3/hyeseon/` |

> 2주차만 예외로 브랜치 이름이 `week2-qt/영문이름`입니다. 폴더는 `week2/영문이름/`으로 같은 규칙입니다.
> Actions 자동 검사(빌드, 웹 배포)도 2주차 Qt 과제에만 있습니다. 자세한 내용은 [2주차 안내](week2/README.md)를 참고하세요.
> 영문이름은 매주 같은 것을 써 주세요. 제출 현황 페이지가 이 이름으로 제출자를 찾습니다.

**1. 최신 main에서 내 브랜치 만들기**

```bash
git switch main
git pull
git switch -c week3/영문이름
```

**2. 내 폴더에 과제를 넣고 푸시하기**

```bash
git add week3/영문이름
git commit -m "week3 과제 - 영문이름"
git push -u origin week3/영문이름
```

**3. main으로 Pull Request 올리기**: **직접 머지하지 마세요.** 마감 후 PM이 일괄 머지합니다.

- 내 폴더 밖의 파일은 수정하지 않습니다.
- 주차별 과제 내용: [2주차](week2/README.md) · [3주차](week3/README.md)
- 전체 제출 현황: https://evisionxhanwhavision.github.io/EVISIONxHanwhaVision/

<details>
<summary>GitHub 웹에서 파일을 올리는 경우</summary>

1. 레포 첫 화면의 브랜치 메뉴(`main`)를 눌러 `week3/영문이름`을 입력하고 **Create branch**를 누릅니다.
2. 그 브랜치에서 **Add file → Upload files**를 누르고, 내 컴퓨터에서 `week3/영문이름` 폴더 구조로 만든 **`week3` 폴더째** 끌어다 놓습니다.
3. **Commit directly to the `week3/영문이름` branch**를 선택하고 커밋합니다.

main에서 바로 올리면 `아이디-patch-1` 같은 브랜치가 만들어져 제출 현황에 잡히지 않습니다.

</details>

---

---

## 🚀 0주차: Git & GitHub (선택 과제)

인원이 많은 프로젝트에서 협업하려면 git은 필수입니다.
0주차에는 git과 GitHub가 무엇인지, 실제로 어떻게 쓰는지, 코드를 작성할 때 어떻게 활용하는지 직접 해 보면서 익힙니다.

> 📌 **0주차는 선택 과제입니다.** 하지 않아도 경고는 없지만, 프로젝트 기간에는 협업을 GitHub로 진행하므로 **가능하면 모두 한 번씩 따라와 보는 것을 권장합니다.**
>
> 특히 이런 분은 꼭 해 보세요.
> - GitHub를 사용해 본 적이 없다
> - 사용해 봤지만 제대로 이해하고 쓰고 있는지 잘 모르겠다
> - push, pull 같은 기본 작업을 AI 없이는 하기 어렵다


### 진도

| 순서 | 내용 |
|:---:|:---|
| 1 | **동영상 수강**: 깃허브 모르면 바이브코딩 못합니다 \| 비개발자를 위한 깃허브 설명(https://youtu.be/-vBtNVK49ls) |
| 2 | **동영상 수강**: (유노코딩) 깃과 깃허브가 처음인 당신에게 (8개)(https://www.youtube.com/watch?v=PwIei1tdHSU&list=PLFeNz2ojQZjv9dU2Z0YOfCGLI4CK3GSPd) |
| 3 | **Git 실습**: [Learn Git Branching](https://learngitbranching.js.org/?locale=ko)<br>· main: git 기본 1, 2, 3, 4<br>· main: 다음 단계로 1<br>· 원격 (전부) |
| 4 | **GitHub 실습**<br>· 내 레포지토리 만들기<br>· 이 레포 클론하기 (https://github.com/chohyunKANG/Evision-HV)<br>· 클론한 레포지토리에서 브랜치 만들기<br>· 커밋하기<br>· 다른 브랜치와 병합하기<br>· 내 브랜치에 푸시하고 main으로 Pull Request 열어 보기 |
| 5 | **최종 실습**: VSCode(또는 본인이 쓰는 에디터)와 git을 연결해 로컬에서 commit / push / merge 해 보기 |

---

## 🔗 참고

- [Learn Git Branching (한국어)](https://learngitbranching.js.org/?locale=ko)
- [Pro Git 책 (한국어)](https://git-scm.com/book/ko/v2)
