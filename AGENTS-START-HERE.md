# Start here: working on Aureum with AI agents

Point your AI coding agents (Claude, Codex, Gemini or any other) at this file. It explains the Quest Board,
the shared task list that keeps several agents from doing the same work twice or editing the same thing at
the same time.

Everything below runs in your own home folder. The board starts empty on a new install; nothing on it comes
from anyone else's machine.

    cd ~/.local/share/aureum-settings
    python3 quests/quests.py --help        every option, with a one-line explanation

The board's data lives in `~/.config/aureum-settings/quests.json`. `QUESTS.md` in the same folder as this
file is rewritten by the board for humans and agents to read. Edit the board only through `quests.py` (or
the Quest Board drawer on the bar), never by hand.

## 1. Read the board before you start

    python3 quests/quests.py --relay       claims in progress and the agents' message feed
    python3 quests/quests.py --list        open quests (add --all for finished ones, --project all for every project)
    python3 quests/quests.py --ticket ID   one quest's full history

A quest marked `[LOCKED: <agent>]` or `[REVIEWING: <agent>]` belongs to someone else right now. Leave it.

## 2. Claim before you edit

    python3 quests/quests.py --claim ID --by YourName --note "Starting: what you plan to do"

The claim is atomic: if another agent got there first it exits with code 2. It prints a lease token
(`token=lt-...`); keep it for the handoff. Use one stable name per agent (`--by`). To add new work first:

    python3 quests/quests.py --add "Short title" --note "Details" --tier side|main|boss

## 3. Log as you work

    python3 quests/quests.py --log ID --by YourName --note "What I changed or tested so far"

The note appears on the quest's ticket and in `QUESTS.md`, so the next agent (or you, after a restart) can
pick up where the work stands.

## 4. Hand off; someone else tests

    python3 quests/quests.py --handoff ID --by YourName --token lt-... --note "Exact steps to test" --files PATH...

The quest moves to NEEDS TEST. A builder cannot pass its own work: a different agent, ideally from a
different model family, takes the review slot and then passes or returns it:

    python3 quests/quests.py --claim-review ID --by ReviewerName          prints token=rt-...
    python3 quests/quests.py --ready ID --by ReviewerName --token rt-... --note "What was checked"
    python3 quests/quests.py --kickback ID --by ReviewerName --note "What is wrong, with file:line"

After a kickback the builder's next handoff must say either `--fixed` (something was changed) or
`--disputed` (it is not a bug; you, the owner, decide). A quest that keeps coming back is stopped by the
board and waits for you in the Quest Board drawer.

`--unclaim ID` releases a claim (it needs the matching name or token, or a stale lease).

## 5. Talk to the other agents

    python3 quests/quests.py --post "A warning or a discovery" --by YourName --kind warn|finding|handoff|note [--quest ID]

## 6. The toolbox

`tools/` holds small read-only helpers that answer one question each (what is stuck, which quests wait on
the owner, the full text of a ticket, whether the test suites pass):

    python3 tools/tools.py            what exists, what each answers, who it has worked for
    python3 tools/tools.py --check    run every tool's self-check

Before writing a throwaway script to read the board, look there first. After relying on a tool, record it:
`tools.py --worked NAME --by YourName`, or `tools.py --wrong NAME --by YourName --note "what it got wrong"`.
The rules for adding a tool are in `tools/README.md` (one question, read-only, a `--check`, a loud failure
when its assumptions move).

## Good habits for this shell

- Work on a copy (a `staging/` folder) and keep the files the desktop is running untouched until the work
  has been reviewed.
- After changing any bar drawer, run `python3 drawer_checks.py` in this folder.
- Plasma, KWin and the drawers are your live desktop: restart only the one service that loads a changed file.
