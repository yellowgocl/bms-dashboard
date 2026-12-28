# Plan: update worktree branch motley-pitcher from origin/dev (refs/heads/dev)

**Goal**: Bring worktree branch `motley-pitcher` up to date with `refs/heads/dev` fetched from remote `origin`, while preserving all staged/unstaged/untracked local changes in a worktree-unique recovery copy. No branch switches, no stale tracking-ref merges, no force-push, no shared-stash use.

## Verified preconditions (read-only)
- Current branch: `motley-pitcher` (`*` in `git branch --list`), HEAD attached — not detached
- No merge or rebase in progress (no `MERGE_HEAD`, `rebase-apply`, `rebase-merge` state)
- `git status --short`: only untracked `AGENTS.md`, `docs/agents/`, `.kilo/` — no staged changes, no conflicts
- Remote `origin` recorded: `git@github.com:yellowgocl/bms-dashboard.git` (fetch + push)
- Local `refs/heads/dev` exists (3d411d52...) — informational only; **never merged directly**

## Steps (implementation agent executes; no mutating commands in plan mode)

### 1. Snapshot pre-merge base state
- Record `MOTLEY_HEAD=$(git rev-parse HEAD)` and `LOCAL_DEV=$(git rev-parse --verify refs/heads/dev)` for the log.
- Create recovery directory unique to this worktree and this update:
  `.kilo/recovery/motley-pitcher-<epoch-ms>/` (e.g. `1798381737000/`), inside this worktree only — never another worktree's `.kilo`.

### 2. Preserve all local changes in the recovery copy
- Enumerate every changed path with `git status --porcelain -z` (handles spaces/special chars).
- For each path:
  - copy the file (preserving repo-relative directory structure) into the recovery dir;
  - record its staging state from the porcelain output (`M ` staged, ` M` unstaged, `??` untracked).
- Save exact diffs: `git diff --cached > recovery/staged.diff`, `git diff > recovery/unstaged.diff`, `git status --porcelain > recovery/status-before.txt`.
- **Verify preservation**: diff the worktree copies against the recovery copies (byte-identical). If verification fails → stop and ask before clearing anything.

### 3. Temporarily clear the worktree to HEAD state
- For tracked modified files: `git restore --source=HEAD --staged --worktree <paths>` (revert to HEAD; changes live in recovery).
- For untracked files: move them out of the worktree after copying (kept in recovery).
- Verify: `git status --porcelain` is empty. If not empty → stop and ask.

### 4. Fetch the exact remote base
- `git fetch origin refs/heads/dev` — updates `FETCH_HEAD` only. No `git pull`, no merge of a tracking ref.
- If fetch fails → stop.
- Immediately resolve `BASE=$(git rev-parse FETCH_HEAD^{commit})`. Abort if empty or unresolvable.
  - Rationale: `FETCH_HEAD` lives in the shared git dir across worktrees; resolving to a SHA immediately avoids racing with other worktrees' fetches. Never merge `refs/remotes/origin/dev` (stale tracking ref).

### 5. Merge the freshly fetched commit (stay on motley-pitcher)
- `git -c merge.autoStash=false merge --no-commit $BASE`
- `--no-commit` keeps the merge tree staged without committing; local edits remain out of the merge commit.
- If conflicts: resolve preserving both branches' intent. If intended resolution is unclear → stop and ask. Then `git add` resolved files.
- Do **not** switch branches at any point.

### 6. Commit the merge
- `git commit -m "Merge origin/dev (refs/heads/dev) into motley-pitcher"` — the merge commit contains only the merged tree; local edits are not present in the worktree yet, so they cannot enter the merge commit.

### 7. Restore local changes and staging state
- Copy tracked modified files back from recovery; re-apply previously staged files with `git add <path>`; leave unstaged ones as unstaged modifications.
- Copy untracked files back.
- **Verify restoration**: worktree must be byte-identical to the pre-merge recovery copy (diff against recovery dir). If mismatch → stop and ask before clearing anything.
- Local work remains uncommitted ("leave unfinished work uncommitted").

### 8. Keep recovery copy until restoration verified
- Do not delete `.kilo/recovery/motley-pitcher-<epoch-ms>/` until step 7 verification passes.

### 9. Run checks
- Check for test/lint/type tooling (repo is pre-code stage: only `docs/00-BRIED.md`; likely no `platformio.ini`/test suite yet).
- If tooling exists, run relevant tests/lint/type checks. If none configured, document "no checks configured; skipped" — do not fail the plan on missing tooling.

### 10. Push (only if merge clean and checks pass)
- `git push origin motley-pitcher` — non-force-push. If a pull request exists for this branch, it updates automatically.
- Do **not** force-push. Do **not** merge or apply this worktree into `dev`.

## Out of scope
- No merging into `dev`, no branch switches, no touching `cake-dietician`/`sleepy-satellite`/`grandiose-rook` worktrees or their data, no shared stash, no `--autostash`, no use of today's project default base or the worktree's own upstream.

## Failure modes → stop
- Fetch fails, `FETCH_HEAD^{commit}` unresolvable, conflict resolution unclear, restoration fails verification, checks fail (report, do not push).