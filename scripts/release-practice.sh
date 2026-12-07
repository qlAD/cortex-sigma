#!/usr/bin/env bash
set -euo pipefail

if (( $# > 1 )); then
    printf '%s\n' 'Usage: bash scripts/release-practice.sh [output-parent]' >&2
    exit 2
fi
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
parent=${1:-"$root/build"}
mkdir -p -- "$parent"
practice=$(mktemp -d "$parent/release-practice-XXXXXX")
printf 'Practice repository: %s\n' "$practice"

# This Git has no inherited worktree, config, credentials, templates or hooks.
practice_git() {
    env -i "PATH=$PATH" LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null \
        git -C "$practice" -c core.hooksPath=/dev/null \
        -c user.name='Course Practice' -c user.email=practice@example.invalid \
        -c commit.gpgSign=false -c tag.gpgSign=false -c tag.forceSignAnnotated=false "$@"
}

practice_git init -q -b main --template=
practice_git commit -qm 'Start on main' --allow-empty
practice_git switch -q -c develop
printf 'tested feature\n' >"$practice/feature.txt"
practice_git add feature.txt
practice_git commit -qm 'Feature candidate'
practice_git branch release/practice

printf 'next cycle\n' >"$practice/next.txt"
practice_git add next.txt
practice_git commit -qm 'Development after release cut'
next=$(practice_git rev-parse HEAD)

practice_git switch -q release/practice
printf 'release correction\n' >"$practice/release.txt"
practice_git add release.txt
practice_git commit -qm 'Release correction'
release_fix=$(practice_git rev-parse HEAD)
practice_git switch -q main
practice_git merge -q --no-ff -m 'Merge practice release' release/practice
practice_git tag -a practice-v1.0.0 -m 'First practice release'
practice_git switch -q develop
practice_git merge -q --no-ff -m 'Return release fix to develop' release/practice

practice_git switch -q -c hotfix/practice 'practice-v1.0.0^{commit}'
printf 'urgent correction\n' >"$practice/hotfix.txt"
practice_git add hotfix.txt
practice_git commit -qm 'Practice hotfix'
hotfix=$(practice_git rev-parse HEAD)
practice_git switch -q main
practice_git merge -q --no-ff -m 'Merge practice hotfix' hotfix/practice
practice_git tag -a practice-v1.0.1 -m 'Practice hotfix release'
practice_git switch -q develop
practice_git merge -q --no-ff -m 'Return hotfix to develop' hotfix/practice

# Identify the tagged merge commits by their parent relations, not by their text.
first=$(practice_git rev-parse 'refs/tags/practice-v1.0.0^{commit}')
second=$(practice_git rev-parse 'refs/tags/practice-v1.0.1^{commit}')
[[ $(practice_git rev-parse "$first^2") == "$release_fix" ]]
[[ $(practice_git rev-parse "$second^2") == "$hotfix" ]]
[[ $(practice_git rev-parse "$second^1") == "$first" ]]
[[ $(practice_git rev-parse main) == "$second" ]]
practice_git merge-base --is-ancestor "$release_fix" develop
practice_git merge-base --is-ancestor "$hotfix" develop
if practice_git merge-base --is-ancestor "$next" "$first"; then
    printf '%s\n' 'Unreleased work reached the first release.' >&2
    exit 1
fi
[[ -z $(practice_git remote) ]]
practice_git branch -d release/practice hotfix/practice
printf '%s\n' '[learn] release and hotfix rehearsal passed'
