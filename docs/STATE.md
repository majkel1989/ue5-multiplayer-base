# Project state

- **Project:** UE5 multiplayer base — a 2 to 4 player host-and-join pickup game in Unreal Engine 5.9 and C++, as a base for later games
- **Track:** Lite · Blueprint method 1
- **Updated:** 2026-12-19

## Now

- **Lifecycle phase:** 6 Build and verify (phases 1 to 4 approved 2026-12-18; phase 5 is covered by the first task)
- **Stage:** build
- **Phase:** n/a (Lite)
- **Current task:** T-12 (in progress, waiting on the owner's playtest); T-1 to T-11 and T-13 to T-17 done, 16 of 17 (T-13 to T-15 added at the T-4 playtest, T-16 for play over Tailscale, T-17 for joining by computer name)
- **Last release:** none yet
- **Next action:** Owner: share the PC in Tailscale and try one join with a friend (`docs/owner-guide.md`, "Play over the internet"), then play the final playtest and report with `/blueprint build`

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

- T-12: the final playtest with the packaged game, on separate PCs. The owner reports the packaged build looks fine on the host PC (2026-12-18); joining from another PC is still untested
- T-12: share the PC in Tailscale and join with one friend first (D-11, A-9); Tailscale runs on the host PC and a local join through it works
- The plan's controls include a way back to the start screen while playing, but no task builds it; say whether to add one

## Recent

- 2026-12-19 — T-17 done: a computer name can be typed instead of the address (build and 47 tests pass; joined by name with separate processes on one PC)
- 2026-12-18 — T-16 done: the host line shows the Tailscale address too (build and 47 tests pass; checked in a new package on one PC)
- 2026-12-18 — Q-3 answered: friends outside the local network join through Tailscale (D-11); steps in the owner guide, not tried yet
- 2026-12-18 — T-12 prepared: `./scripts/package.ps1` makes a game folder for others, tried here with a host, three joiners and a refused fifth; README finished (build and 47 tests pass); waiting on the owner's playtest
- 2026-12-18 — T-15 done: two platforms on the map, their pickups reached only with the jump boost (owner-reported)
- 2026-12-18 — T-15 code done: plain pickups take the high spots, boosts stay on the floor (build and 47 tests pass); waiting on the owner's platforms and check
- 2026-12-18 — T-14 done: both boosts, their end and smooth movement checked with two players (owner-reported)
- 2026-12-18 — T-14 code done: speed and jump boost pickups granted and ended by the host, without pulling the player back (build and 44 tests pass); waiting on the owner's check
- 2026-12-18 — T-13 done: camera zoom, walls and the first-person toggle checked with two players (owner-reported)
- 2026-12-18 — T-13 code done: mouse-wheel camera distance and V for first-person (build and 35 tests pass); waiting on the owner's check
- 2026-12-18 — T-11 done: a changed round length applied after a restart, without a rebuild (owner-reported)
- 2026-12-18 — T-11 code done: the host reads five match settings from `Config/DefaultGame.ini` (build and 33 tests pass); waiting on the owner's check
- 2026-12-18 — T-10 done: a full game, leaving and the host quitting checked on screen (owner-reported)
- 2026-12-18 — T-10 code done: a leaver stays listed as left, spectators refused, a lost host returns players to the start screen (build and 29 tests pass); waiting on the owner's check
- 2026-12-18 — T-9 done: hosting and joining from the start screen checked (owner-reported)
- 2026-12-18 — T-9 code done: start screen with Host and Join, a message for each join failure, the host shows its address (build and 25 tests pass); waiting on the owner's check
- 2026-12-18 — T-8 done: scores, time and the winner or tie checked on two screens (owner-reported)
- 2026-12-18 — T-8 code done: the host names the winner or the tie and both screens show it (build and 22 tests pass); waiting on the owner's check
- 2026-12-18 — T-7 done: two players running into one pickup give one point (owner-reported)
- 2026-12-18 — T-7 code done: five pickups on free spots, one point when two players touch at once (build and 18 tests pass); waiting on the owner's check
- 2026-12-18 — T-6 done: a full round checked with two players (owner-reported)
- 2026-12-18 — T-6 code done: waiting, playing and results rounds, points only while playing (build and 15 tests pass); waiting on the owner's round check
- 2026-12-18 — T-5 done: a host-and-client network test runs unattended from the test script and fails when the award is moved to the client (build and 10 tests pass); A-3 confirmed
- 2026-12-18 — T-4 done: prototype playtest answers recorded (owner-reported); Q-1 answered (third-person, wheel zoom, first-person key), A-5 confirmed; FR-10 gains running speed 7 m/s; FR-11 camera and FR-12 boost and high pickups added as T-13 to T-15, before the final playtest; gamepad later

- 2026-12-18 — T-3 done: a pickup gives a point on the host and both screens agree (owner-reported)
- 2026-12-18 — T-3 code done (build and 9 tests pass); waiting on the owner's two-player check
- 2026-12-18 — T-2 done: two players move on the grey map (owner-reported); A-4 and A-8 confirmed
- 2026-12-18 — T-2 code done (build and 5 tests pass, headless host and client join); waiting on the map and the owner's two-player check; A-2 confirmed
- 2026-12-18 — Private GitHub repository created and `main` pushed; Q-2 answered
- 2026-12-18 — T-1 done: the empty project builds and its one test passes from the command line; A-1 confirmed
- 2026-12-18 — Profile and Lite plan approved by the owner; track Lite confirmed
- 2026-12-18 — Profile and Lite plan drafted from the idea brief; engine 5.9.0 found installed
