# MultiplayerBase

Unreal Engine 5.9, C++, Windows. A host-and-join pickup game for 2 to 4 players, as a base for later games.

This project is managed with Blueprint: read `docs/STATE.md` first. The plan, decisions and tasks are in `docs/blueprint.md`.

## Commands (PowerShell, from the project root)

- Build: `./scripts/build.ps1`
- Test: `./scripts/test.ps1` (after a build; `-Filter MultiplayerBase.Smoke` for one test)
- A change is not done until both exit 0.

## Rules

- The host's game is the only authority for admission, pickups, points, timer, round state and winner (D-5). Nothing a client sends sets a score.
- Rule logic goes in plain C++ classes apart from engine classes, with automation tests (D-7).
- Legacy replication and Character Movement, not Iris or Mover (D-6).
- Epic coding standard; format with `.clang-format`.
- Tests are named `MultiplayerBase.<Area>.<Case>` and name the requirement they cover, such as `FR-5.b`.
- No user-specific paths in files. The editor may add sections to `Config/*.ini`: review them and never commit a generated token.
- Before writing or changing Unreal C++, load the matching ue-* skill: replication and RPCs → ue-networking-replication, tests → ue-testing-debugging, movement → ue-character-movement, Build.cs and includes → ue-module-build-system, UI → ue-ui-umg-slate.
