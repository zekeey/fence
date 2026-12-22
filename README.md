# Misura (rebuild)

A from-scratch rebuild of Misura, a physics-decided sword duel for macOS,
following [docs/REBUILD_PROMPT.md](docs/REBUILD_PROMPT.md). Work in progress:
see [docs/REBUILD_STATUS.md](docs/REBUILD_STATUS.md) for what works, what was
measured and what does not work yet. There is no playable game on this branch.

- `core/` — the simulation: deterministic maths, the human body plan, swords, the
  XPBD rigid-body solver with muscles, the body's motor control.
- `tests/` — checks for each layer; `tools/test.sh` builds and runs them.
- `docs/checks/` — the latest test output; `docs/visual/` — rendered checks.
