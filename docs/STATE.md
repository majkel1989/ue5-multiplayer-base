# Project state

- **Project:** UE5 multiplayer base — a 2 to 4 player host-and-join pickup game in Unreal Engine 5.9 and C++, as a base for later games
- **Track:** Lite · Blueprint method 1
- **Updated:** 2026-12-18

## Now

- **Lifecycle phase:** 6 Build and verify (phases 1 to 4 approved 2026-12-18; phase 5 is covered by the first task)
- **Stage:** build
- **Phase:** n/a (Lite)
- **Current task:** T-3 — Prototype: a pickup gives a point on the host (todo); T-1 and T-2 done, 2 of 12
- **Last release:** none yet
- **Next action:** Build T-3 in a fresh session: /blueprint build

## Blueprint

| Stage | Status | Document | Approved |
|---|---|---|---|
| start | approved | docs/profile.md | 2026-12-18 |
| plan | approved | docs/blueprint.md | 2026-12-18 |
| setup | not started (optional on Lite; T-1 wrote a short CLAUDE.md) | CLAUDE.md · .claude/ | — |
| techdoc | not started (optional until the first build is stable) | docs/technical.md | — |
| guide | not started (optional until the product can be used end to end) | docs/user-guide.md | — |

Other documents: the owner's idea brief `docs/idea-brief.md` (input for every planning step; approved Blueprint documents win over it) · decisions, assumptions and questions in `docs/blueprint.md`

## Waiting on the owner

- Q-1 camera view — at the prototype playtest, blocks nothing before T-4
- Q-3 internet play — blocks nothing now

## Recent

- 2026-12-18 — T-2 done: two players move on the grey map (owner-reported); A-4 and A-8 confirmed
- 2026-12-18 — T-2 code done (build and 5 tests pass, headless host and client join); waiting on the map and the owner's two-player check; A-2 confirmed
- 2026-12-18 — Private GitHub repository created and `main` pushed; Q-2 answered
- 2026-12-18 — T-1 done: the empty project builds and its one test passes from the command line; A-1 confirmed
- 2026-12-18 — Profile and Lite plan approved by the owner; track Lite confirmed
- 2026-12-18 — Profile and Lite plan drafted from the idea brief; engine 5.9.0 found installed
