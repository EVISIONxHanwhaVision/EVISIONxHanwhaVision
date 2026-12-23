# StudyPlanner

Qt Widgets 기반의 대학생 과제 및 일정 관리 프로그램입니다.

과제의 진행 상태와 마감일, 개인 일정을 하나의 달력에서
관리할 수 있도록 제작했습니다.

## 1. 개발 목적

대학생은 여러 과목의 과제와 시험, 스터디 등의 일정을
동시에 관리해야 합니다.

StudyPlanner는 과제의 시작일부터 마감일까지 진행 상황을
확인하고, 마감이 임박한 과제를 놓치지 않도록 돕기 위해
개발한 프로그램입니다.

## 2. 개발 환경

| 항목 | 내용 |
|---|---|
| Language | C++17 |
| Framework | Qt 6.12.1 Widgets |
| IDE | Qt Creator |
| Build System | CMake, Ninja |
| Compiler | MinGW 64-bit |
| Data Storage | QSettings |

## 3. 주요 기능

### 3.1 데이터 관리

- 입력 : 과제 및 일정 등록
- 수정 : 등록된 과제 및 일정 정보 수정
- 삭제 : 삭제 확인 후 데이터 제거
- 검색 : 제목을 기준으로 전체 과제 및 일정 검색

### 3.2 월간 달력

- 월별 달력 조회 및 날짜 선택
- 날짜별 과제 및 일정 개수 표시
- 과제와 일정의 색상 구분
  - 🔵 과제
  - 🟢 일정
- 오늘 날짜로 이동

### 3.3 과제 관리

- 과제 제목, 과목명, 시작일, 마감일 및 메모 등록
- 진행 중 및 완료 상태 관리
- 시작일부터 마감일까지 진행 중인 과제 표시
- 진행 중인 과제 모아보기
- 과목별 필터
- 세부 체크리스트 추가, 수정, 삭제 및 체크

### 3.4 마감 관리

- 마감 72시간 전부터 마감 임박 과제 표시
- D-Day 및 남은 시간 표시
- 기한이 지난 미완료 과제 별도 표시
- 마감일 기준 오름차순 정렬

### 3.5 일정 관리

- 일정 제목 및 시작·종료 일시 등록
- 여러 날짜에 걸친 일정 표시

### 3.6 데이터 저장

- QSettings를 활용한 데이터 자동 저장 및 복원
- 과제 진행 상태 및 체크리스트 저장
- WebAssembly 환경에서 브라우저 Local Storage 사용

## 4. 프로젝트 구조

    eunseo/
    ├── CMakeLists.txt
    ├── README.md
    ├── main.cpp
    └── src/
        └── ui/
            ├── mainwindow.h
            ├── mainwindow.cpp
            ├── mainwindow.ui
            ├── entryeditor.ui
            ├── plannercalendar.h
            └── planner.qss

## 5. 주요 파일 설명

| 파일 | 역할 |
|---|---|
| main.cpp | 프로그램 실행 및 초기 설정 |
| mainwindow.h | 클래스 및 데이터 구조 선언 |
| mainwindow.cpp | 데이터 관리 및 이벤트 처리 |
| mainwindow.ui | 메인 화면 구성 |
| entryeditor.ui | 과제 및 일정 입력·수정 화면 |
| plannercalendar.h | 사용자 정의 달력 및 날짜별 데이터 표시 |
| planner.qss | 프로그램 UI 스타일 설정 |
| CMakeLists.txt | 프로젝트 빌드 설정 |

## 6. 실행 방법

1. 저장소 전체를 Clone합니다.
2. Qt Creator를 실행합니다.
3. week2/eunseo/CMakeLists.txt를 엽니다.
4. Qt 6.12 기반 Desktop Kit을 선택합니다.
5. 프로젝트를 빌드합니다.
6. Ctrl + R을 눌러 실행합니다.

공통 한글 폰트 및 헤더 파일을 사용하므로
저장소의 기존 디렉터리 구조를 유지해야 합니다.

## 7. 개발자

- 김은서
- EVI$ION x 한화비전 스터디
- 2주차 Qt 개인 과제

