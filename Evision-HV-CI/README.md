# Evision-HV

> EVI$ION x 한화비전 스터디 및 프로젝트
> C · C++ · Qt · Linux · Raspberry Pi

9주 동안 엣지 디바이스 개발 기초를 함께 공부하고, 이어서 4주 동안 팀 프로젝트를 진행합니다.
이 레포는 **스터디 기간에는 깃허브 실습용**으로, **프로젝트 기간에는 실제 협업용**으로 사용합니다.

---

## 📅 일정

| 주차 | 주제 |
|:---:|:---|
| 0주차 | Git & GitHub (선택) |
| 1주차 | C/C++ |
| 2주차 | Qt |
| – | 기말고사 기간 (2주) |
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
- 그 이후 늦은 제출이나 미제출은 **경고 1회**입니다.
- **경고 2회**가 되면 PM 회의를 거쳐 **퇴출 또는 추가 과제**를 결정합니다.

---

## 📁 레포 구조

```
Evision-HV/
├── README.md
├── assignments/       # 주차별 과제 제출 (브랜치에 푸시하면 자동 검사)
│   ├── _common/       #   공통 파일 (웹 빌드용 한글 폰트)
│   ├── _template/     #   과제 시작용 템플릿
│   └── week2-qt/      #   2주차 Qt 과제 → 제출 방법은 폴더 안 README 참고
├── practice/          # 0주차 Git 실습용 폴더
└── project/           # 9주차~ 팀 프로젝트 (추후 생성)
```

---

## 📝 과제 제출 방법

1. `주차폴더/본인이름` 브랜치를 만듭니다. (예: `week2-qt/hyeseon`)
2. `assignments/주차폴더/본인이름/` 폴더에 과제를 넣고 **본인 브랜치에 푸시**합니다. main에는 머지하지 않습니다.
3. Actions 검사가 모두 ✅ 이면 제출 완료입니다. 웹에서 바로 실행되는 링크가 생깁니다.

- 자세한 방법: [assignments/week2-qt/README.md](assignments/week2-qt/README.md)
- 전체 제출 목록: https://chohyunkang.github.io/Evision-HV/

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
