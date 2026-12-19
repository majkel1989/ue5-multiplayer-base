# UE5 multiplayer base — blueprint

Status: approved 2026-12-18 · Updated: 2026-12-18 · Track: Lite

## In short

A minimal multiplayer game in Unreal Engine 5.9 and C++ that later games can start from. One player hosts, up to three others join by typing the host's address, everyone runs around a small grey map collecting pickups, and the highest score when the timer ends wins. The host's game decides everything that counts; the other players' games only send input and display what the host reports. A playable prototype is built and played first, and the rules are confirmed after that.

## Goals

- **G-1** A full round works for every player at once — how we will know: four players complete a round and all four screens show the same scores and the same winner, checked at the final playtest.
- **G-2** The host decides, provably — how we will know: an automated two-client test in which a client cannot gain a point the host did not award passes on every change to scoring.
- **G-3** The owner can build on it — how we will know: after reading the README the owner can say where the host decides and where clients only display, and can change a match setting without recompiling; checked at handover.

## Requirements

Requirements after the prototype playtest may change: that is what the prototype is for. A change is recorded here with its date.

### FR-1 — Host a session
- Priority: Must · Goal: G-1
- Done when: FR-1.a choosing Host on the start screen loads the map and the host can move while waiting · FR-1.b the screen shows the address and port to give to the others
- Watch out for: a firewall blocking the port; the README says what to allow
- Changed 2026-12-18: FR-1.b covers the address of a VPN such as Tailscale too (D-11, T-16); the engine's own list leaves it out

### FR-2 — Join a session by address
- Priority: Must · Goal: G-1
- Done when: FR-2.a typing the host's address and choosing Join puts the player on the map and on the scoreboard · FR-2.b a wrong address, a host that is not running, a full session and a different game version each give a message that says which, and return to the start screen
- Watch out for: an empty or malformed address; a join attempt that never answers must time out
- Changed 2026-12-19: a computer name, such as `bob-pc`, may be typed instead of the address; a name nobody answers to says so (T-17)

### FR-3 — Four-player limit
- Priority: Must · Goal: G-1
- Done when: FR-3.a a fifth player is refused with a "session full" message · FR-3.b the four players already in are not disturbed
- Watch out for: a place freed by a leaving player can be taken again

### FR-4 — Move and see each other
- Priority: Must · Goal: G-1
- Done when: FR-4.a each player controls a placeholder character with keyboard and mouse (move, look, jump) · FR-4.b every player sees the others move without visible stutter on a local network · FR-4.c a player's own movement responds without visible delay
- Watch out for: two players spawning on the same spot

### FR-5 — Pickups give points, decided by the host
- Priority: Must · Goal: G-2
- Done when: FR-5.a touching a pickup gives one point and the pickup reappears elsewhere · FR-5.b when two players touch the same pickup in the same moment, exactly one scores · FR-5.c a client cannot change its own score: only the host's game awards points · FR-5.d pickups give no points outside the playing part of a round
- Watch out for: a player on a slow connection seeing a pickup the host has already given away

### FR-6 — Timed rounds
- Priority: Must · Goal: G-1
- Done when: FR-6.a the game waits until at least two players are in, then plays a timed round, shows the results, and starts a new round with scores reset · FR-6.b every player is in the same part of the round at the same time
- Watch out for: the player count dropping below two during a round (the round goes on; see FR-9)

### FR-7 — Scoreboard and timer
- Priority: Must · Goal: G-1
- Done when: FR-7.a every player sees every player's score and the time left · FR-7.b the values on different screens agree within a moment
- Watch out for: a timer that drifts between machines; clients show the host's time, they do not count on their own

### FR-8 — Winner
- Priority: Must · Goal: G-1
- Done when: FR-8.a at the end of a round every player sees who won · FR-8.b a tie is shown as a tie between the tied players
- Watch out for: a winner who left before the round ended

### FR-9 — Leaving and joining mid-round
- Priority: Must · Goal: G-1
- Done when: FR-9.a when a client leaves or loses the connection the others play on and the scoreboard shows the player left · FR-9.b a player who joins mid-round starts at zero and plays the rest of the round · FR-9.c when the host quits, every client is told the session ended and returns to the start screen instead of hanging
- Watch out for: this is the first candidate to cut if the first version must shrink (the mid-round join only)

### FR-10 — Match settings without recompiling
- Priority: Should · Goal: G-3
- Done when: FR-10.a round length, number of pickups, points per pickup, the player limit and the running speed are read from a config file · FR-10.b a missing or out-of-range value falls back to its default with a line in the log
- Watch out for: clients with a different config; only the host's values count
- Changed 2026-12-18 at the T-4 playtest: running speed added (default 7 m/s, up from the engine's 6 m/s)

### FR-11 — Camera distance and view
- Priority: Should · Goal: G-1 · Added 2026-12-18 at the T-4 playtest (answers Q-1)
- Done when: FR-11.a the view starts third-person · FR-11.b the mouse wheel moves the camera nearer or farther, between a minimum and a maximum · FR-11.c one key switches between first-person and third-person and back
- Watch out for: the camera going through walls when zoomed out; in first-person the player's own body blocking the view. Camera choices are each player's own and are not sent to the host.

### FR-12 — Power-up pickups and high pickups
- Priority: Should · Goal: G-1 · Added 2026-12-18 at the T-4 playtest
- Done when: FR-12.a some pickups also give a timed boost, faster running or a higher jump, and the boost ends by itself · FR-12.b some pickups are placed high enough that only a player with the jump boost can reach them · FR-12.c only the host grants and ends a boost · FR-12.d other players can tell which kind a pickup is before touching it
- Watch out for: a speed or jump change known only to the host makes the boosted player's movement jerk back (the client's prediction disagrees with the host); a boost running into the results screen or a new round

## Not doing

- Advanced visual or sound effects, and final art: the owner asked for placeholder assets and no advanced effects.
- Accounts, friends lists, matchmaking, session browsing, voice chat: joining is by address among people who know each other.
- A dedicated server: one of the players hosts.
- Saving anything between sessions.
- AI opponents and single-player.
- Cheat protection beyond the host deciding the score.
- Gamepad, consoles, mobile, Mac, Linux, store publishing. (Gamepad reconsidered at the T-4 playtest, 2026-12-18: later, not in this base.)
- Camera views other than first- and third-person, such as top-down (T-4 playtest, 2026-12-18).
- Other scoring rules (holding a zone, tag): revisited only if the playtest says pickups alone are not fun.

## Approach

**Game design.** Core loop: see a pickup, reach it before the others, score, look for the next one, until the timer ends. Starting numbers, to be tuned at the prototype playtest: rounds of three minutes, five pickups on the map at once, one point each. Controls: keyboard and mouse, move, look, jump, mouse wheel for camera distance, one key for first- or third-person, one key for the scoreboard, one way back to the start screen. The camera starts third-person (Q-1). After the base works, some pickups also give a timed speed or jump boost, and a few sit high up where only a boosted jump reaches (FR-12).

**Authority model.** The host's game is the server (a "listen server": it plays and serves at once). Only the server admits players, places pickups, decides who touched a pickup first, awards points, runs the timer, moves the round from waiting to playing to results, and names the winner. Clients send movement input and display replicated state. Nothing a client sends can set a score.

**Structure.** One blank C++ project and one game module (D-3), on the engine's standard gameplay classes, each used for what the engine designed it for: the game mode exists only on the server and holds the rules; the game state replicates the round and the timer to everyone; each player state replicates one player's score; the pickup is a replicated actor whose touch is handled on the server only; the character uses the engine's built-in movement with its client-side prediction. The decisions that need no engine at all (the round's state changes, who wins, ties, validating settings) live in plain C++ classes so they can be tested without starting a world. Screens (start screen, scoreboard, results) are written in C++. The map is a floor, a few walls, player starts and pickup spots made from the engine's basic shapes. Engine version and plugins are pinned in the project file in the first task (D-2).

**How it is built.** The engine is found through its registry entry or an environment variable, never a hard-coded user path. Building and testing go through two small scripts that call the engine's own build tool and its automation test runner from the command line; their exact flags are confirmed in the first task. A test is written for each checkable "Done when" item that needs no screen: rule logic as plain automation tests, the authority rule as a two-client network test (A-3). What only eyes can judge (smooth movement, readable screens, fun) is checked at the two playtest gates and recorded as evidence. Formatting follows a `.clang-format` matching Epic's coding standard, and the code follows Epic's naming conventions so that it reads like engine code.

## Risks

- The two-client test may not run unattended from the command line (A-3). Reduced by trying it early, right after the prototype, with a scripted two-instance run and a written manual check as fallbacks.
- The installed 5.9.0 may be a preview build, or its compiler requirements may not match the installed Visual Studio (A-1). Reduced by building an empty project first, before anything depends on it. Unverified note from Epic's setup page: for 5.9 the compiler toolset 14.51 is listed as not supported.
- Claude cannot see or operate the editor, so editor-only steps and "does it feel right" depend on the owner (A-4). Reduced by keeping almost everything in C++ and config, and by short written steps with what the owner should see.
- Something works in the editor's play mode and fails between two separately started game instances. Reduced by the final playtest using a packaged build on separate machines.

## Decisions, assumptions, questions

- **D-1** Track Lite, tailored for a game: prototype before final requirements, game design in place of UX, two playtest gates and a two-client network test, engine pinned first (Recommended; confirmed by the owner 2026-12-18) — only the owner and people they know, no data, no money. Revisit when: a public release, accounts or sales.
- **D-2** Engine: the installed Unreal Engine 5.9.0 (Owner decides; decided 2026-12-18) — nothing to download and work can start at once. Alternative: 5.8, the release Epic's pages confirm as stable (released 2026-06-23), if 5.9.0 proves to be a preview or misbehaves. Sources: local `Engine/Build/Build.version`; https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-5-8-release-notes (checked 2026-12-18).
- **D-3** A blank C++ project with basic shapes (Owner decides; decided 2026-12-18) — everything in the repository is ours and explainable, and nothing has to be stripped out by a later game. Alternatives: the Third Person template (faster to a moving mannequin, brings template assets); the newer Mover and Iris systems (less documented, status in this version unverified). Switch when: the character and camera cost more than a session at the prototype.
- **D-4** One player hosts and plays, the others join by address; no online platform, no dedicated server (Owner decides; decided 2026-12-18) — no accounts, no outside service, no cost. Consequence: play over the internet needs port forwarding or a VPN (Q-3), and the session ends when the host quits.
- **D-5** The host's game is the only authority for admission, pickups, points, timer, round state and winner (Recommended, and the owner asked for the authority model to be stated) — it is the engine's normal model and makes FR-5.c hold by construction.
- **D-6** The established replication and character movement systems, not Iris or Mover (Recommended) — the most documented path for a first game project. Checked in T-1 (2026-12-18): Iris is off by default in the 5.9.0 source (`IrisConfig.cpp`); pinned off in `Config/DefaultEngine.ini` and the Iris plugin is disabled.
- **D-7** Rule logic in plain C++ classes apart from engine classes (Recommended) — so it can be tested in milliseconds without a world; the same idea as keeping domain logic apart from infrastructure.
- **D-8** No spending and nothing sold (Owner decides; decided 2026-12-18) — free engine licence, Visual Studio Community, Git. Anything that would cost money is brought to the owner first. Source: https://www.unrealengine.com/en-US/faq (checked 2026-12-18).
- **D-9** Ask before each commit, never push without asking, pull requests off (Owner decides; from the owner's standing answers) — the repository has a private GitHub remote (Q-2).
- **D-10** A client marks each move with the boosts it was made with, and the host plays it that way only if it granted them, up to half a second after the end (Recommended; decided 2026-12-18 in T-14) — the two sides learn of a boost at different moments, and simply changing the speed on each made the host correct the player 38 times in the test. Consequence: a connection slower than half a second there and back still gets a small correction when a boost ends.
- **D-11** Friends outside the local network join through Tailscale, a VPN app: the host shares only their PC with each friend (Owner decides; decided 2026-12-18) — no game change, no cost, and it usually needs no router change, while the host's public address is most likely translated at the provider, where forwarding on the router alone would not help. Alternative: port forwarding, if the provider gives a public address of its own. Consequences: every friend installs Tailscale and has an account there; they see the host's network address; traffic that cannot go directly is relayed, with more delay. Sources: https://tailscale.com/pricing, https://tailscale.com/kb/1084/sharing, https://tailscale.com/kb/1257/connection-types (checked 2026-12-18). Switch when: a game should be joined without extra software.

- **A-1** The installed 5.9.0 builds a C++ project with the installed Visual Studio. Validated in T-1 by building an empty project. If wrong: install the toolset Epic lists, or fall back to 5.8 under D-2. State: confirmed 2026-12-18 (Visual Studio 2022, toolset 14.44)
- **A-2** An installed (launcher) engine build can host a listen server that others join by address; only a dedicated server needs a source build. Common knowledge, not confirmed on an Epic page. Validated in T-2. State: confirmed 2026-12-18 (two separate `-game` processes of the installed 5.9.0 on one machine, joined by address; a packaged build and separate machines are still A-7)
- **A-3** The engine's test tooling can start a server and a client and run a test against them unattended from the command line (Epic documents an editor-only network test fixture in its CQTest framework; headless use is unverified). Validated in T-5. If wrong: a script starts two game instances and checks their logs, or the check becomes a written manual step at each scoring change. State: confirmed 2026-12-18 (the CQTest network helper, `FPIENetworkComponent`, runs a listen-server host and a client in one editor process under `./scripts/test.ps1`, without a window; no fallback needed)
- **A-4** The owner does the editor-only steps (map, pressing Play, playtests) from written instructions. Validated in T-2. If wrong: more is built from code. State: confirmed 2026-12-18 (the owner made the map from `docs/owner-guide.md`)
- **A-5** Windows PC with keyboard and mouse is enough for everyone who will play. Validated at T-4 by asking the playtesters. State: confirmed 2026-12-18 (owner: "should be"; gamepad later)
- **A-6** A player who joins mid-round is let in at zero points. Validated at the final playtest. If unwanted: late joiners wait for the next round. State: open
- **A-7** Friends can run a packaged build made with the installed engine without installing the engine. Validated in T-12. State: open
- **A-8** The few binary files (one map, a handful of assets) can live in plain git without large-file storage. Validated by their size once they exist: T-1 created none, so this moves to T-2 (the first map). State: confirmed 2026-12-18 (the first map is 62 KB)
- **A-9** The packaged game can be hosted and joined through Tailscale, with movement still smooth. Validated in T-12, with one friend before the full playtest. If wrong: check Windows Firewall first, then ask the provider about a public address (D-11). Checked 2026-12-18 on the host PC: a second window joined through the Tailscale address, and Tailscale's own firewall rule allows inbound traffic to it; the host line shows that address since T-16. State: open, a friend's PC is untested

- **Q-1** Third-person or top-down camera? Owner decides, at the prototype playtest. Default: third-person. Blocks nothing before T-4. State: answered 2026-12-18: third-person by default, mouse-wheel distance and a first-person toggle (FR-11); no other views
- **Q-2** Should the repository get a GitHub remote? Owner decides. Default: local only, pull requests off. Blocks nothing. State: answered 2026-12-18: a private GitHub repository `ue5-multiplayer-base`; pull requests stay off
- **Q-3** For play outside the local network: port forwarding or a VPN? Owner decides. Default: the final playtest runs on one local network. Blocks only an internet playtest in T-12. Changed 2026-12-18: the owner wants the playtest over the internet, so this now blocks T-12. Recommended: Tailscale, the host sharing only their PC with each friend (free for personal use, up to 6 users, usually no router change; https://tailscale.com/pricing, https://tailscale.com/kb/1084/sharing, checked 2026-12-18). Unverified: that the game is reachable through it, and Windows Firewall on its adapter. Found 2026-12-18 by tracing the route from the host PC: the public address is held by neither the router nor the second private device behind it, so it is most likely translated at the provider, and forwarding on the router alone would not work. State: answered 2026-12-18: Tailscale (D-11)

## Tasks

The first four tasks are the prototype. T-4 is a gate: nothing after it is built until the owner has played.

### T-1 — Empty project that builds and tests from the command line
- Status: done
- Why: enabler — everything else needs a pinned, building project; settles A-1 and A-8
- Do: initialise git with `.gitignore` and `.gitattributes`; create a blank C++ project pinned to 5.9 with its plugins listed explicitly; check and pin the replication system setting (D-6); add the build script and the test script with one trivial passing test; add `.clang-format`; write a short `CLAUDE.md` and README with the commands
- Done when: the build script exits 0 on a clean checkout; the test script runs the trivial test and reports it passed; no file contains a user-specific path
- Verify: run both scripts; search the repository for the user folder name
- Size: M · Model: standard
- Evidence (2026-12-18):
  - build verified: `./scripts/build.ps1` exit 0 in a clean copy of the files git would commit
  - test verified: `./scripts/test.ps1` in that copy, `Success MultiplayerBase.Smoke`, 1 passed, exit 0; it exits 1 with no matching test, and with Iris turned on in the copy (1 failed)
  - paths verified: case-insensitive search of those files for the user name and user folders found nothing
  - independent check: not required

### T-2 — Prototype: two players move on a grey map
- Status: done
- Why: FR-4; settles A-2 and A-4
- Do: placeholder character with move, look and jump; a grey map with a floor, walls and player starts (the owner's editor steps, written out); spread spawn points
- Done when: FR-4.a holds; with two players in one session each sees the other move; two players never spawn on the same spot
- Verify: build and test scripts; owner: start two players from the editor and from two separately started instances, and say what they see (steps in `docs/owner-guide.md`)
- Size: M · Model: standard
- Evidence (2026-12-18):
  - FR-4.a verified: owner-reported "All passed" after the checks in `docs/owner-guide.md`; `MultiplayerBase.Input.KeyboardAndMouse` passes
  - each sees the other move verified: owner-reported, in the same check; a headless host and client also connected and each got a character
  - never the same spot verified: `MultiplayerBase.Spawn.ChoosesStartFarthestFromPlayers` and `.FourPlayersGetFourStarts` pass; in the headless run, on an engine map with only one start, the second character was moved beside the first (Y=68)
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 5 passed, 0 failed, run again with the map in place
  - independent check: not required

### T-3 — Prototype: a pickup gives a point on the host
- Status: done
- Why: FR-5
- Do: one replicated pickup that the server awards and moves; a replicated score per player; scores shown as plain text on screen
- Done when: FR-5.a holds with two players; both screens show the same scores; the award code runs on the server only
- Verify: test script (award logic); owner: two players, collect a few, compare both screens
- Size: M · Model: standard
- Evidence (2026-12-18):
  - FR-5.a with two players, verified: owner-reported "All passed" after `docs/owner-guide.md`, "Collect pickups"; `MultiplayerBase.Pickup.TouchScoresAndMoves` passes in a test world
  - both screens show the same scores, verified: owner-reported, in the same check; `MultiplayerBase.Score.LinesInJoiningOrder` covers the listing order only
  - award code runs on the server only, verified: the game mode gives the point and exists only on the host, the pickup reports a touch only where it has authority, and `MultiplayerBase.Pickup.ClientCopyDoesNotAward` passes; the two-machine proof is T-5
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 9 passed, 0 failed; the three pickup and score tests written first failed against stubs
  - independent check: not required

### T-4 — Prototype playtest gate
- Status: done
- Why: G-1; settles Q-1 and A-5
- Do: Owner: play the prototype with at least one other player or a second instance for ten minutes; answer three things: is chasing pickups worth a second go, which camera view, which numbers feel off
- Done when: the owner's answers are recorded; Q-1 is answered; the requirements above are confirmed or changed with the date
- Verify: the record in this file
- Size: S · Model: deep
- Evidence (2026-12-18, owner-reported):
  - answers recorded, verified: worth a second go: "not bad", with ideas for boosts (more speed, higher jump), pickups placed high that only a boosted jump reaches, and more than one pickup at once (already planned in T-7); camera: mouse-wheel distance with a minimum and maximum, and a key for first-person; numbers: "a little bit more speed than default"; input: keyboard and mouse should be enough, gamepad maybe later
  - Q-1 answered, verified: third-person by default, plus FR-11; no other views
  - requirements confirmed or changed, verified: FR-1 to FR-9 confirmed; FR-10 gains running speed (7 m/s); FR-11 and FR-12 added, both Should; gamepad and other camera views recorded under "Not doing"; A-5 confirmed
  - owner's choices on the follow-ups (2026-12-18): power-ups after the base, before the final playtest; zoom and first/third toggle; 7 m/s in config; gamepad later
  - independent check: not required

### T-5 — Two-client network test
- Status: done
- Why: FR-5, G-2; settles A-3
- Do: an automated test that starts a server and a client, lets a pickup be awarded, and asserts that the score changes only through the server and reaches the client; if the unattended route does not work, take the fallback named in A-3 and record it
- Done when: FR-5.c is covered by a test that fails when the award is moved to the client; the test runs from the test script
- Verify: test script; break the rule on purpose once and see the test fail
- Size: M · Model: deep
- Evidence (2026-12-18):
  - FR-5.c covered by a test that fails when the award is moved to the client, verified: `MultiplayerBase.Network.OnlyTheHostGivesPoints` (`Tests/NetworkTest.cpp`) starts a host and one joined client with the real game mode; the client touches its own copy of the pickup and writes itself a score, the host's score and pickup stay as they were, then the host's touch gives one point that reaches the client and replaces what the client wrote. With the award moved into the client's copy of the pickup, `./scripts/test.ps1 -Filter MultiplayerBase.Network` failed (`Expected 0 to equal 1`, at the client's touch, exit 1); the pickup code was then restored (`git status` shows it unchanged)
  - runs from the test script, verified: `./scripts/test.ps1` unattended, 10 passed, 0 failed, exit 0; the log shows the host listening on port 17777, the client joining through it and one award by the host
  - build verified: `./scripts/build.ps1` succeeded (editor target only; the test is compiled only in editor builds, a packaged build is T-12)
  - note: the host plays too (D-4), so the test has two players, the host and one client, not two clients beside a server; it runs on an empty map the test helper creates, not on Arena
  - independent check: not required

### T-6 — Rounds and timer
- Status: done
- Why: FR-6, FR-5
- Do: round states waiting, playing and results as a plain C++ rule class driven by the game mode; replicated state and server time left; scores reset on a new round; points only while playing
- Done when: FR-6.a, FR-6.b and FR-5.d hold; every state change has a rule test
- Verify: test script; owner: watch one full round with two players
- Size: M · Model: standard
- Evidence (2026-12-18):
  - every state change has a rule test, verified: the `MultiplayerBase.Round.*` tests cover waiting to playing, playing to results, results to playing and results to waiting
  - FR-5.d verified: `MultiplayerBase.Pickup.PointsOnlyWhilePlaying` (no point while waiting or on the results; a new round starts at zero)
  - FR-6.a verified: the tests above, and a full round with two players in the running game, owner-reported "All passed" after `docs/owner-guide.md`, "Watch one round"
  - FR-6.b: `MultiplayerBase.Network.OnlyTheHostGivesPoints` verifies that a joined client is told the round is being played, with time left; both screens changing part and counting together is owner-reported, in the same check
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 15 passed, 0 failed; before the implementation the six new or changed tests failed against stubs
  - independent check: not required

### T-7 — Pickup spawning and simultaneous touches
- Status: done
- Why: FR-5
- Do: several pickups at once on marked spots; a collected pickup reappears on a free spot; one winner when two players touch at once
- Done when: FR-5.a and FR-5.b hold; a test covers two touches in the same frame
- Verify: test script; owner: two players run into one pickup together
- Size: S · Model: standard
- Evidence (2026-12-18):
  - FR-5.a verified in tests: `MultiplayerBase.Pickup.FiveWhenPlayStarts`, `.OnlyOnMarkedSpots`, `.TouchScoresAndMoves` and `MultiplayerBase.Spawn.ChoosesAFreeSpot`
  - FR-5.b and two touches in the same frame, verified: `MultiplayerBase.Pickup.TwoTouchesOneFrameOnePoint` gave 2 points before the fix and gives 1 now
  - two players running into one pickup, verified: owner-reported "All passed" after `docs/owner-guide.md`, "Collect pickups"
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 18 passed, 0 failed; the four new or changed tests failed before the implementation
  - note: five pickups, on the map's Target Points or on nine built-in spots when it has none
  - independent check: not required

### T-8 — Scoreboard, timer and winner on screen
- Status: done
- Why: FR-7, FR-8
- Do: scoreboard and timer during play, results with the winner or the tie; winner and tie logic as a rule class
- Done when: FR-7.a, FR-7.b, FR-8.a and FR-8.b hold; ties and a departed leader have rule tests
- Verify: test script; owner: compare two screens during and after a round
- Size: M · Model: standard
- Evidence (2026-12-18):
  - ties and a departed leader have rule tests, verified: `MultiplayerBase.Score.WinnersAndTies`, `.ResultLine`, `.WinnerWhoLeft` and `MultiplayerBase.Round.DepartedLeaderDoesNotWin`
  - FR-7.b and FR-8.a in data, verified: `MultiplayerBase.Network.OnlyTheHostGivesPoints` has a joined client receive the winner and the winning score from the host
  - FR-7.a, FR-7.b, FR-8.a and FR-8.b on screen, verified: owner-reported "All passed" after `docs/owner-guide.md`, "See who won"
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 22 passed, 0 failed; the five new or changed tests failed against stubs first
  - note: the winner is named from who is still in when play ends; a winner who leaves during the results is shown as "a player who left"
  - independent check: not required

### T-9 — Start screen: host and join by address
- Status: done
- Why: FR-1, FR-2
- Do: start screen with Host and Join; address entry with validation; the host sees its address and port; a message for each join failure and a return to the start screen
- Done when: FR-1.a, FR-1.b, FR-2.a and FR-2.b hold; address validation has tests
- Verify: test script; owner: host and join between two instances, then try a wrong address and a stopped host
- Size: M · Model: standard
- Evidence (2026-12-18):
  - address validation has tests, verified: `MultiplayerBase.Join.Address` and `.Messages`; the three `Join` tests failed against stubs first
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 25 passed, 0 failed
  - FR-1.b: a headless host logged `Others join at: 192.168.0.100:7777`; on screen, owner-reported in the same check
  - FR-2.b verified with separate game processes joining from the command line: a fifth player, a game of a different version and an address with no host each got their own message and went back to the start screen's map. A wrong address that is well formed and a host that is not running look the same (nothing answers), so they share one message
  - start screen draws, verified: the engine's screenshot shows the title, Host, the address box and Join
  - FR-1.a, FR-2.a with the Host and Join buttons, and moving afterwards, verified: owner-reported "All passed" after `docs/owner-guide.md`, "Host and join from the start screen"
  - note: the four-player limit is already set (`Config/DefaultGame.ini`), which T-10 still has to check against FR-3; IPv6 and one-word computer names are not accepted as addresses
  - independent check: not required

### T-10 — Player limit, leaving, late joining, host quitting
- Status: done
- Why: FR-3, FR-9
- Do: refuse the fifth player on the server with a reason the client shows; mark a departed player on the scoreboard; late joiners start at zero; clients return to the start screen with a message when the host is gone
- Done when: FR-3.a, FR-3.b, FR-9.a, FR-9.b and FR-9.c hold
- Verify: test script (admission rule); owner: five instances on one machine, then quit a client, then quit the host
- Size: M · Model: standard
- Evidence (2026-12-18):
  - FR-3.a, FR-3.b verified in a test: `MultiplayerBase.Session.FourPlayersFillTheGame` (four in, a fifth and a spectator refused, four stay, a freed place opens); the fifth player's "session full" message was seen with separate processes in T-9
  - FR-9.a verified: `MultiplayerBase.Round.LeaverStaysOnTheScoreboard`, `.Score.PlayerWhoLeft` and `.Session.LateJoinerStartsAtZeroAndIsShownAsLeft`; with separate processes a client closed its window, the host noted it and the other client stayed connected. The `(left)` line on screen: owner-reported "All passed" after `docs/owner-guide.md`, "A full game, leaving and quitting"
  - FR-9.b verified in a test: `MultiplayerBase.Session.LateJoinerStartsAtZeroAndIsShownAsLeft`
  - FR-9.c verified with separate processes: the client was back on the start screen's map 1 s after the host closed and 15 s after it was killed, with "The session ended: lost the connection to the host." in its log. The message on screen: owner-reported, in the same check
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 29 passed, 0 failed; the six new or changed tests failed first
  - note: a silent player or host is now given up on after 15 s (was 60 s); spectators are refused
  - independent check: not required

### T-11 — Match settings in a config file
- Status: done
- Why: FR-10
- Do: read round length, pickup count, points per pickup, player limit and running speed (default 7 m/s) from config on the host; validate with defaults; note them in the README. The running speed reaches every player's character, so that a client's own movement prediction uses the same speed as the host
- Done when: FR-10.a and FR-10.b hold; validation has tests
- Verify: test script; owner: change the round length in the file, restart, see it apply without a rebuild
- Size: S · Model: standard
- Evidence (2026-12-18):
  - validation has tests, verified: `MultiplayerBase.Match.ReadsEveryValue` and `.BadValuesFallBack`
  - FR-10.a and FR-10.b reach the game, verified: `MultiplayerBase.Match.ConfigReachesTheGame` (round length, pickups, points, player limit and speed); `MultiplayerBase.Session.ClientRunsAtTheHostsSpeed` (a joined client's own character takes the host's speed)
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 33 passed, 0 failed; the four new tests failed against stubs first
  - edit the file, restart, no rebuild, verified without screens: with `RoundSeconds=45` and `PickupCount=many` in `Config/DefaultGame.ini`, a headless host logged the fallback to 5 pickups and `round 45 s`, and the round with a joined client started at 0:45; the file was then restored
  - change the round length in the file, restart, see it apply without a rebuild, verified: owner-reported "All passed" after `docs/owner-guide.md`, "Change the match settings"
  - note: the player limit moved from `[/Script/Engine.GameSession]` to `[MultiplayerBase.Match]`; where a packaged build reads an edited file is unverified, for T-12
  - independent check: not required

### T-13 — Camera distance and first-person toggle
- Status: done
- Why: FR-11 (added at the T-4 playtest)
- Do: mouse wheel changes the spring arm length between a minimum and a maximum (starting numbers 150 cm to 600 cm, default 400 cm); one key (V) toggles first-person, hiding the player's own body from their own camera only; both are input on the player's own machine and nothing is sent to the host; the clamping is a small rule with a test
- Done when: FR-11.a, FR-11.b and FR-11.c hold; zoom clamping has a test
- Verify: test script; owner: zoom in and out, toggle the view, and check the other player sees no change
- Size: S · Model: standard
- Evidence (2026-12-18):
  - zoom clamping has a test, verified: `MultiplayerBase.Camera.ZoomStaysInLimits`
  - FR-11.a, FR-11.b, FR-11.c verified in tests: `MultiplayerBase.Camera.ViewToggles` (starts third-person, wheel, toggle there and back, own body hidden from its own camera only) and `.Input.KeyboardAndMouse` (wheel and V); the three failed before the implementation
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 35 passed, 0 failed
  - on screen (zoom, walls, first-person view, the other player sees no change), verified: owner-reported "All passed" after `docs/owner-guide.md`, "Move the camera"
  - independent check: not required

### T-14 — Boost pickups
- Status: done
- Why: FR-12 (added at the T-4 playtest)
- Do: a pickup kind with a speed boost and one with a jump boost, each with its own colour; the host grants the boost on touch, along with the point, and ends it after a set time or when the round leaves playing; the boost is replicated so the boosted player's own movement prediction matches the host; boost timing is a plain rule class with tests
- Done when: FR-12.a, FR-12.c and FR-12.d hold; a boosted player moves without being pulled back
- Verify: test script; owner: two players, take each kind of boost, watch it end, and check the movement stays smooth
- Size: M · Model: deep
- Evidence (2026-12-18):
  - boost timing has rule tests, verified: `MultiplayerBase.Boost.EndsByItself`, `.GraceIsShort` and `.SomePickupsGiveOne`
  - FR-12.a verified in tests: `MultiplayerBase.Pickup.GivesATimedBoost` (the point comes with it, each kind ends on its own time) and `.BoostEndsWithThePlay`
  - FR-12.c verified: `MultiplayerBase.BoostNetwork.OnlyTheHostGivesBoosts` (a client that says it is boosted runs no faster on the host); it failed when the host was made to trust the client
  - FR-12.d verified: `MultiplayerBase.Pickup.KindsLookDifferent`, `MultiplayerBase.BoostNetwork.ClientSeesEachKind`, and the engine's own picture of Arena shows white spheres, an orange cube and a blue cone
  - not pulled back, verified in a test: `MultiplayerBase.BoostNetwork.BoostedPlayerIsNotPulledBack`, with 50 ms of lag each way, through the start, a boosted jump and the end: 0 corrections by the host, against 38 when the host switched speed by its own clock
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 44 passed, 0 failed; the rule and pickup tests failed against stubs first
  - both boosts, their end and smooth movement on screen, verified: owner-reported "All passed" after `docs/owner-guide.md`, "Take a boost"
  - note: a boost lasts 8 s and makes running or the take-off 1.5 times as fast (7 to 10.5 m/s; a jump of about 0.9 m becomes about 2 m); the numbers are in `Rules/BoostRules.h`, not in the config file. Both kinds can be on at once; taking the same kind again starts its time again
  - independent check: not required

### T-15 — High pickups reachable only with a jump boost
- Status: done
- Why: FR-12.b
- Depends on: T-14
- Do: a few pickup spots placed high on simple platforms (the owner's editor steps, written out); the height sits between the normal and the boosted jump
- Done when: FR-12.b holds
- Verify: owner: try to reach a high pickup without and with the jump boost
- Size: S · Model: standard
- Evidence (2026-12-18):
  - FR-12.b in a test, verified: `MultiplayerBase.Pickup.HighOneNeedsTheJumpBoost` runs and jumps a character at a 150 cm platform from 15 distances: never touches the pickup without the jump boost (with or without speed), does with it
  - which pickups lie high, verified: `MultiplayerBase.Spawn.HighSpotsAreForSomePickups` and `.Pickup.SomeLieHigh` (two high spots filled by plain pickups, boosts stay on the floor, every collected pickup still finds a spot)
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 47 passed, 0 failed; the two spot tests failed against a stub first
  - the platforms on the owner's map, reached only with the boost, verified: owner-reported "Added, all passed" after `docs/owner-guide.md`, "Put pickups up high" and "Reach a high pickup"
  - note: a spot higher than Z = 150 is high; high spots do not raise the number of pickups; a map that marks only high spots keeps the built-in floor spots
  - independent check: not required

### T-16 — The host line shows VPN addresses
- Status: done
- Why: FR-1.b, D-11 (added 2026-12-18 at the owner's request)
- Do: list the IPv4 addresses of every network adapter that is up, not only Ethernet and Wi-Fi, still without the ones no other machine can reach
- Done when: with Tailscale running, the host line shows its address next to the local one; addresses no other machine can reach stay out, with a test
- Verify: build and test scripts; a packaged host's log line
- Size: S · Model: standard
- Evidence (2026-12-18):
  - unreachable addresses stay out and a VPN address stays in, verified: `MultiplayerBase.Join.Messages`, which failed before the filter was added
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 47 passed, 0 failed
  - in a new package, verified without a screen: with Tailscale running the host logged both its Tailscale and its local address, and a second copy on the same PC joined through the Tailscale one
  - note: `HostAddresses.cpp` asks Windows for the adapters, because the engine's list has only Ethernet and Wi-Fi; other virtual adapters on a PC are listed too
  - independent check: not required

### T-17 — Join by computer name
- Status: done
- Why: FR-2 (added 2026-12-19 at the owner's request)
- Do: look a typed computer name up in the background and join its IP address; say so when nobody answers to the name
- Done when: a name joins, with and without a port; an unknown name gives a message and the game keeps running meanwhile; nothing typed can add travel options, with a test
- Verify: build and test scripts; joins with separate game processes
- Size: S · Model: standard
- Evidence (2026-12-19):
  - what may be typed and each message, verified: `MultiplayerBase.Join.Address` and `.Messages`
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 47 passed, 0 failed
  - with separate processes on one PC, without a screen, in a copy of the project with a trial command that calls `Join`: the PC's own name joined a host with and without a port; an unknown name gave its message after 2.7 s without a pause in the game; a second join during a lookup was not disturbed; a name with no host on the port gave the no-answer message after 15 s
  - unverified: another PC's name, the start screen by eye, a new package
  - note: a PC with several addresses is joined at the first one found, which was the Tailscale address here; names usually work only on one local network, or on a VPN that provides them
  - independent check: not required

### T-12 — Final playtest gate with a packaged build
- Status: in progress
- Why: G-1, G-3; settles A-6, A-7 and A-9
- Depends on: T-5 to T-11 and T-13 to T-16 (it runs last, after the tasks added at the T-4 playtest)
- Do: package the game; finish the README (build, host, join, firewall, where the host decides, how to extend); Owner: play full rounds with up to three others on separate machines and work through the checklist in "Checks"
- Done when: the checklist is filled in with what was seen; anything that failed is a new task or a recorded decision
- Verify: the filled-in checklist in this file
- Size: M · Model: standard
- Evidence (2026-12-18, Claude's part; the playtest is open):
  - packaged, verified: `./scripts/package.ps1` ended with exit code 0 and made a 619 MB folder (the first run took 18 minutes, the second 2)
  - the package plays, verified with separate processes of the packaged game on the build machine, without a screen: a host and three joined by address; the fifth was told the session is full; one killed mid-round was recorded as left and the place was taken again; the round went on to results and a new round; after the host was killed the three still in went back to the start screen with a message
  - the package draws, verified: captured pictures of the start screen and of the map with pickups and platforms
  - settings without a rebuild in a package, verified: `RoundSeconds=40` in the package's `Game.ini` gave 40-second rounds
  - README finished: package, host, join, firewall, where the host decides, how to extend
  - build verified: `./scripts/build.ps1` succeeded; `./scripts/test.ps1` 47 passed, 0 failed
  - unverified, owner: the checklist below on separate machines, after `docs/owner-guide.md`, "The final playtest"; a PC without the engine (A-7); joining mid-round as wanted (A-6); the firewall prompt and the C++ runtime offer, which the README describes but nobody has seen here
  - note: a Development build, so that the log and the settings sit next to the game; `Arena` is listed for packaging in `Config/DefaultGame.ini`, because only C++ names it
  - independent check: not required

## Checks

- Automated, on every change: the build script, then the test script (rule tests and the two-client network test). Both must pass before a task is called done.
- Prototype playtest (T-4): two players; is it worth a second go, camera view, numbers.
- Final playtest (T-12), packaged build, separate machines, ideally four players:
  - Everyone joins by address; a fifth is refused.
  - One full round: all screens show the same scores, the same time and the same winner.
  - Two players run into one pickup together: one scores.
  - A client quits mid-round: the others play on. The host quits: everyone is returned to the start screen with a message.
  - Movement looks smooth for everyone, also while boosted.
  - Mouse-wheel zoom and the first-person key work; a high pickup is reached only with a jump boost.
  - At least two of three playtesters would play a second round. A weak answer is a reason to adjust the rules, not a failure of the base.
- Handover: the owner explains where the host decides, and changes one match setting without a rebuild.
