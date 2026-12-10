#!/usr/bin/env bash
set -euo pipefail

SOURCE_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
TARGET_DIR="${1:-}"

if [[ -z "$TARGET_DIR" ]]; then
    echo 'Usage: bash scripts/publish_to_existing_repo.sh "/path/to/your/original/SARS-OOP-Project"' >&2
    exit 1
fi

if ! command -v rsync >/dev/null 2>&1; then
    echo 'Error: rsync is required to copy the files safely.' >&2
    exit 1
fi

if [[ ! -d "$TARGET_DIR/.git" ]]; then
    echo 'Error: target must be your ORIGINAL cloned Git repository with a .git folder.' >&2
    exit 1
fi

TARGET_DIR="$(cd -- "$TARGET_DIR" && pwd)"
if [[ "$SOURCE_DIR" == "$TARGET_DIR" ]]; then
    echo 'Error: source and Git checkout cannot be the same folder.' >&2
    exit 1
fi

REMOTE="$(git -C "$TARGET_DIR" remote get-url origin)"
case "$REMOTE" in
    https://github.com/waleed-code360/SARS-OOP-Project|https://github.com/waleed-code360/SARS-OOP-Project.git|git@github.com:waleed-code360/SARS-OOP-Project.git)
        ;;
    *)
        echo "Error: unexpected GitHub remote: $REMOTE" >&2
        exit 1
        ;;
esac

BRANCH="$(git -C "$TARGET_DIR" branch --show-current)"
if [[ "$BRANCH" != "main" ]]; then
    echo "Error: checkout is on $BRANCH, not main." >&2
    exit 1
fi

if ! git -C "$TARGET_DIR" diff --quiet || ! git -C "$TARGET_DIR" diff --cached --quiet; then
    echo 'Error: your existing Git checkout has uncommitted tracked changes. Review them first.' >&2
    exit 1
fi

if git -C "$TARGET_DIR" ls-files --error-unmatch data/lecture_bookings.txt >/dev/null 2>&1; then
    echo 'Error: bookings are already tracked by Git. Stop and review them before publishing.' >&2
    exit 1
fi

while IFS= read -r -d '' untracked; do
    case "$untracked" in
        .vscode/*|build/*|data/*) continue ;;
    esac
    if [[ -e "$SOURCE_DIR/$untracked" ]]; then
        echo "Error: the checkout contains an untracked file that the update would overwrite: $untracked" >&2
        exit 1
    fi
done < <(git -C "$TARGET_DIR" ls-files --others --exclude-standard -z)

echo 'Checking GitHub for other group member changes...'
git -C "$TARGET_DIR" fetch origin main
AHEAD="$(git -C "$TARGET_DIR" rev-list --count origin/main..HEAD)"
BEHIND="$(git -C "$TARGET_DIR" rev-list --count HEAD..origin/main)"
if [[ "$AHEAD" != "0" || "$BEHIND" != "0" ]]; then
    echo "Error: checkout is ahead by $AHEAD or behind by $BEHIND commits." >&2
    echo 'Reconcile existing work with your teammates before publishing.' >&2
    exit 1
fi

if [[ -f "$TARGET_DIR/data/lecture_bookings.txt" ]]; then
    BACKUP="${TARGET_DIR}-bookings-backup-$(date +%Y%m%d-%H%M%S).txt"
    cp -- "$TARGET_DIR/data/lecture_bookings.txt" "$BACKUP"
    echo "Saved your existing bookings backup to: $BACKUP"
fi

echo 'Copying SARS source only; excluding personal docs, Docker and booking data...'
rsync -a \
    --exclude='/.git/' \
    --exclude='/build/' \
    --exclude='/.vscode/' \
    --exclude='/data/' \
    --exclude='/Dockerfile' \
    --exclude='/DEPLOYMENT_NOTES.md' \
    --exclude='/TEST_RESULTS.md' \
    --exclude='/VIVA_GUIDE.md' \
    --exclude='/.dockerignore' \
    --exclude='/DEMO_CHECKLIST.md' \
    --exclude='/UPDATE_INSTRUCTIONS.md' \
    "$SOURCE_DIR/" "$TARGET_DIR/"

cd "$TARGET_DIR"
echo 'Running all C++ tests in the GitHub checkout...'
bash scripts/run_tests.sh

echo
echo 'Review staged files:'
git add -- .gitignore CMakeLists.txt README.md backend frontend scripts

for omitted in Dockerfile DEPLOYMENT_NOTES.md TEST_RESULTS.md VIVA_GUIDE.md; do
    if git diff --cached --name-only | grep -Fxq "$omitted"; then
        echo "Error: excluded file was staged: $omitted" >&2
        exit 1
    fi
done

git diff --cached --check
git diff --cached --stat
printf '\nDo you want to commit and push these verified changes to GitHub main? Type yes: '
read -r ANSWER
if [[ "$ANSWER" != "yes" ]]; then
    echo 'Stopped before commit/push. Changes remain in your working copy and index for review.'
    exit 0
fi

git commit -m "Finalize SARS OOP project and role-based login"
git push origin main
echo 'GitHub push finished. Verify your repository page.'
