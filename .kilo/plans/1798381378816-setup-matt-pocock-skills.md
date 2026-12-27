# Plan: setup-matt-pocock-skills — scaffold engineering skill configuration

**Goal**: Configure this repo (`yellowgocl/bms-dashboard`) for Matt Pocock's engineering skills: issue tracker, triage label vocabulary, domain docs layout. Run once before first use of the other engineering skills.

## Context / findings

- Repo remote: `origin -> git@github.com:yellowgocl/bms-dashboard.git` (GitHub, already wired)
- Working tree: Kilo Agent Manager worktree `motley-pitcher`, branch `motley-pitcher`. Changes land on this branch and flow through the Agent Manager merge flow.
- Content: only `docs/00-BRIED.md` exists (ESP32-S3 + LVGL e-motorcycle BMS dashboard brief; pre-code stage). One product = **single bounded context**.
- Nothing else exists: no `AGENTS.md`, no `CLAUDE.md`, no `GLOSSARY.md` / `GLOSSARY-MAP.md`, no legacy `CONTEXT.md` / `CONTEXT-MAP.md`, no `docs/adr/`, no `docs/agents/`, no `.scratch/`
- `triage` skill IS installed → Section B (triage-labels.md) runs; labels must be recorded in `docs/agents/triage-labels.md`
- `gh` CLI is NOT installed → irrelevant: tracker chosen is local markdown, so no `gh` install/auth/`gh label create` steps needed

## Decisions (all confirmed)

1. **Issue tracker**: Local markdown — issues/specs live as files under `.scratch/<feature>/` (from `issue-tracker-local.md` seed template). Zero external tooling. GitHub Issues remains available later by re-running the skill once `gh` is installed.
2. **Triage labels**: Keep defaults verbatim — `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`. Recorded in `docs/agents/triage-labels.md`. Since the tracker is local markdown, no remote label creation (`gh label create`/`glab label create`) is applicable — skipped.
3. **Domain docs**: Single-context — root `GLOSSARY.md` + `docs/adr/` at repo root. Recorded in `docs/agents/domain.md`. **Do not create** `GLOSSARY.md` or `docs/adr/`; the `domain.md` template says proceed silently when absent (the `/domain-modeling` skill creates them lazily).
4. **Skills block file**: Create `AGENTS.md` at repo root (user chose; neither `AGENTS.md` nor `CLAUDE.md` existed). Add only the `## Agent skills` block — no surrounding section edits needed.

## Files to create

| Path | Source / content |
|---|---|
| `AGENTS.md` | New file: `## Agent skills` block only |
| `docs/agents/issue-tracker.md` | From `issue-tracker-local.md` seed template |
| `docs/agents/triage-labels.md` | From `triage-labels.md` seed template |
| `docs/agents/domain.md` | From `domain.md` seed template |

## Exact content to write

**AGENTS.md**

```markdown
## Agent skills

### Issue tracker

Issues are tracked locally as markdown files under `.scratch/<feature>/`. See `docs/agents/issue-tracker.md`.

### Triage labels

Five canonical triage labels recorded in `docs/agents/triage-labels.md`: `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix` (defaults kept). See `docs/agents/triage-labels.md`.

### Domain docs

Single-context layout: root `GLOSSARY.md` + `docs/adr/`. See `docs/agents/domain.md`.
```

**docs/agents/issue-tracker.md**

```markdown
# Issue tracker: Local Markdown

Issues and specs for this repo live as markdown files in `.scratch/`.

## Conventions

- One feature per directory: `.scratch/<feature-slug>/`
- The spec is `.scratch/<feature-slug>/spec.md`
- Implementation issues are one file per ticket at `.scratch/<feature-slug>/issues/<NN>-<slug>.md`, numbered from `01`, never a single combined tickets file
- Triage state is recorded as a `Status:` line near the top of each issue file (see `triage-labels.md` for the role strings)
- Comments and conversation history append to the bottom of the file under a `## Comments` heading

## When a skill says "publish to the issue tracker"

Create a new file under `.scratch/<feature-slug>/` (creating the directory if needed).

## When a skill says "fetch the relevant ticket"

Read the file at the referenced path. The user will normally pass the path or the issue number directly.

## Wayfinding operations

Used by `/wayfinder`. The **map** is a file with one **child** file per ticket.

- **Map**: `.scratch/<effort>/map.md` (the Notes / Decisions-so-far / Fog body).
- **Child ticket**: `.scratch/<effort>/issues/NN-<slug>.md`, numbered from `01`, with the question in the body. A `Type:` line records the ticket type (`research`/`prototype`/`grilling`/`task`); a `Status:` line records `claimed`/`resolved`.
- **Blocking**: a `Blocked by: NN, NN` line near the top. A ticket is unblocked when every file it lists is `resolved`.
- **Frontier**: scan `.scratch/<effort>/issues/` for files that are open, unblocked, and unclaimed; first by number wins.
- **Claim**: set `Status: claimed` and save before any work.
- **Resolve**: append the answer under an `## Answer` heading, set `Status: resolved`, then add a context pointer (gist + link) under the `## Decisions so far` heading in `map.md`.
```

**docs/agents/triage-labels.md**

```markdown
# Triage Labels

The skills speak in terms of five canonical triage roles. This file maps those roles to the actual label strings used in this repo's issue tracker.

| Label in mattpocock/skills | Label in our tracker | Meaning                                  |
| -------------------------- | -------------------- | ---------------------------------------- |
| `needs-triage`             | `needs-triage`       | Maintainer needs to evaluate this issue  |
| `needs-info`               | `needs-info`         | Waiting on reporter for more information |
| `ready-for-agent`          | `ready-for-agent`    | Fully specified, ready for an AFK agent  |
| `ready-for-human`          | `ready-for-human`    | Requires human implementation            |
| `wontfix`                  | `wontfix`            | Will not be actioned                     |

When a skill mentions a role (e.g. "apply the AFK-ready triage label"), use the corresponding label string from this table.

Edit the "Label in our tracker" column to match whatever vocabulary you actually use.
```

**docs/agents/domain.md**

```markdown
# Domain Docs

How the engineering skills should consume this repo's domain documentation when exploring the codebase.

## Before exploring, read these

- **`GLOSSARY.md`** at the repo root, or
- **`GLOSSARY-MAP.md`** at the repo root if it exists: it points at one `GLOSSARY.md` per context. Read each one relevant to the topic.
- **`docs/adr/`**: read ADRs that touch the area you're about to work in. In multi-context repos, also check `src/<context>/docs/adr/` for context-scoped decisions.

If any of these files don't exist, **proceed silently**. Don't flag their absence; don't suggest creating them upfront. The `/domain-modeling` skill (reached via `/grill-with-docs` and `/improve-codebase-architecture`) creates them lazily when terms or decisions actually get resolved.

## File structure

Single-context repo (most repos):

```
/
├── GLOSSARY.md
├── docs/adr/
│   ├── 0001-event-sourced-orders.md
│   └── 0002-postgres-for-write-model.md
└── src/
```

Multi-context repo (presence of `GLOSSARY-MAP.md` at the root):

```
/
├── GLOSSARY-MAP.md
├── docs/adr/                          ← system-wide decisions
└── src/
    ├── ordering/
    │   ├── GLOSSARY.md
    │   └── docs/adr/                  ← context-specific decisions
    └── billing/
        ├── GLOSSARY.md
        └── docs/adr/
```

## Use the glossary's vocabulary

When your output names a domain concept (in an issue title, a refactor proposal, a hypothesis, a test name), use the term as defined in `GLOSSARY.md`. Don't drift to synonyms the glossary explicitly avoids.

If the concept you need isn't in the glossary yet, that's a signal: either you're inventing language the project doesn't use (reconsider) or there's a real gap (note it for `/domain-modeling`).

## Flag ADR conflicts

If your output contradicts an existing ADR, surface it explicitly rather than silently overriding:

> _Contradicts ADR-0007 (event-sourced orders), but worth reopening because…_
```

## Steps (implementation agent)

1. `mkdir docs/agents` at the repo root (worktree `motley-pitcher`)
2. Write `docs/agents/issue-tracker.md` (content above)
3. Write `docs/agents/triage-labels.md` (content above)
4. Write `docs/agents/domain.md` (content above)
5. Create `AGENTS.md` at repo root with the `## Agent skills` block (content above)
6. Verify: all four files exist; `AGENTS.md` contains exactly one `## Agent skills` block with the three sub-sections; no unintended changes to `docs/00-BRIED.md` or anything else

## Out of scope / notes

- No `gh` install/auth — local tracker chosen. Re-run this skill later if you switch to GitHub Issues.
- No remote triage labels to create (local tracker has no label server). Labels are a mapping recorded in `docs/agents/triage-labels.md` for the `triage` skill to use.
- No `GLOSSARY.md` or `docs/adr/` created here (deliberate: lazy creation by `/domain-modeling`).
- Editing `docs/agents/*.md` directly later is supported; re-running this skill is only needed to switch issue trackers or restart from scratch.
