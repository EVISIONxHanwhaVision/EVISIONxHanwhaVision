"""웹 빌드 결과를 gh-pages 브랜치의 본인 경로(예: week2-qt/hyeseon/)에만 올린다.

- 다른 사람 경로는 건드리지 않는다.
- 여러 명이 동시에 푸시해도 충돌하면 최신 gh-pages를 다시 받아서 재시도한다.
- 올릴 때마다 첫 페이지(index.html)에 전체 제출 목록을 다시 만든다.

사용법: python3 deploy_pages.py <빌드결과폴더> <대상경로>
환경 변수: GH_TOKEN, GITHUB_REPOSITORY, GITHUB_SHA, GITHUB_ACTOR (Actions가 자동으로 넣어 줌)
"""

import datetime
import html
import json
import os
import random
import shutil
import subprocess
import sys
import time
from pathlib import Path

KST = datetime.timezone(datetime.timedelta(hours=9))
BRANCH = "gh-pages"
MAX_TRIES = 6


def git(*args, cwd=None, check=True):
    return subprocess.run(["git", *args], cwd=cwd, check=check, text=True, capture_output=True)


def repo_url() -> str:
    override = os.environ.get("PAGES_REPO_URL")  # 로컬 테스트용
    if override:
        return override
    token = os.environ["GH_TOKEN"]
    return f"https://x-access-token:{token}@github.com/{os.environ['GITHUB_REPOSITORY']}.git"


def checkout_pages(url: str, work: Path) -> None:
    if work.exists():
        shutil.rmtree(work)
    exists = git("ls-remote", "--exit-code", "--heads", url, BRANCH, check=False).returncode == 0
    if exists:
        git("clone", "--depth", "1", "--branch", BRANCH, url, str(work))
    else:
        work.mkdir(parents=True)
        git("init", "-b", BRANCH, cwd=work)
        git("remote", "add", "origin", url, cwd=work)
        (work / ".nojekyll").touch()  # 밑줄(_)로 시작하는 파일도 그대로 배포되게
    git("config", "user.name", "github-actions[bot]", cwd=work)
    git("config", "user.email", "41898283+github-actions[bot]@users.noreply.github.com", cwd=work)


def copy_build(dist: Path, work: Path, target: str) -> None:
    dest = work / target
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(dist, dest)
    meta = {
        "updated": datetime.datetime.now(KST).strftime("%Y-%m-%d %H:%M:%S KST"),
        "commit": os.environ.get("GITHUB_SHA", "")[:7],
        "actor": os.environ.get("GITHUB_ACTOR", ""),
    }
    (dest / "deploy.json").write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")


def build_index(work: Path) -> None:
    page = work / "index.html"
    if page.is_file() and "Evision-HV 과제 제출 목록" not in page.read_text(encoding="utf-8"):
        return
    weeks: dict[str, list[tuple[str, dict]]] = {}
    for meta_file in sorted(work.glob("week*/*/deploy.json")):
        week, name = meta_file.parent.parent.name, meta_file.parent.name
        try:
            meta = json.loads(meta_file.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            meta = {}
        weeks.setdefault(week, []).append((name, meta))

    def week_key(w: str):
        num = "".join(ch for ch in w.split("-")[0] if ch.isdigit())
        return (int(num) if num else 0, w)

    sections = []
    for week in sorted(weeks, key=week_key):
        rows = "\n".join(
            f'<tr><td><a href="{html.escape(week)}/{html.escape(name)}/">{html.escape(name)}</a></td>'
            f'<td>{html.escape(meta.get("updated", "-"))}</td>'
            f'<td><code>{html.escape(meta.get("commit", ""))}</code></td></tr>'
            for name, meta in weeks[week]
        )
        sections.append(
            f"<h2>{html.escape(week)} <small>({len(weeks[week])}명)</small></h2>\n"
            f"<table><thead><tr><th>이름</th><th>마지막 배포 (서버 시각)</th><th>커밋</th></tr></thead>\n"
            f"<tbody>\n{rows}\n</tbody></table>"
        )

    body = "\n".join(sections) or "<p>아직 제출된 과제가 없습니다.</p>"
    page = f"""<!DOCTYPE html>
<html lang="ko">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Evision-HV 과제 제출 목록</title>
<style>
  body {{ font-family: -apple-system, "Malgun Gothic", "Apple SD Gothic Neo", sans-serif; max-width: 760px; margin: 40px auto; padding: 0 16px; color: #222; }}
  h1 {{ font-size: 1.5rem; }}
  h2 {{ font-size: 1.15rem; margin-top: 2rem; }}
  small {{ color: #888; font-weight: normal; }}
  table {{ width: 100%; border-collapse: collapse; }}
  th, td {{ text-align: left; padding: 8px 10px; border-bottom: 1px solid #eee; }}
  th {{ font-size: 0.85rem; color: #666; }}
  a {{ color: #0b63ce; text-decoration: none; font-weight: 600; }}
  a:hover {{ text-decoration: underline; }}
  code {{ color: #888; }}
</style>
</head>
<body>
<h1>Evision-HV 과제 제출 목록</h1>
<p>이름을 누르면 브라우저에서 바로 실행됩니다. 배포 시각은 GitHub 서버 기준입니다.</p>
{body}
</body>
</html>
"""
    (work / "index.html").write_text(page, encoding="utf-8")


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    dist, target = Path(sys.argv[1]).resolve(), sys.argv[2].strip("/")
    if not dist.is_dir() or not target or ".." in target.split("/"):
        print(f"잘못된 인자: dist={dist}, target={target}")
        return 2

    url = repo_url()
    work = Path("pages-work").resolve()
    for attempt in range(1, MAX_TRIES + 1):
        checkout_pages(url, work)
        copy_build(dist, work, target)
        build_index(work)
        git("add", "-A", cwd=work)
        msg = f"deploy {target} ({os.environ.get('GITHUB_SHA', 'local')[:7]})"
        if git("commit", "-m", msg, cwd=work, check=False).returncode != 0:
            print("바뀐 내용이 없어 배포를 건너뜁니다.")
            return 0
        push = git("push", "origin", BRANCH, cwd=work, check=False)
        if push.returncode == 0:
            print(f"배포 완료: {target}/ (시도 {attempt}회)")
            return 0
        wait = random.uniform(3, 10)
        print(f"다른 사람과 동시에 배포되어 재시도합니다 ({attempt}/{MAX_TRIES}, {wait:.1f}초 후)")
        time.sleep(wait)

    print("배포에 실패했습니다. Actions에서 Re-run 해 주세요.")
    return 1


if __name__ == "__main__":
    sys.exit(main())
