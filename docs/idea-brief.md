# Idea brief — UE5 multiplayer base

Updated: 2026-12-18 · Written with Brief 1.2.1 · Input for Blueprint: approved Blueprint documents win over this file.

## In short

A small multiplayer game base in Unreal Engine 5, written in C++: two to four players join one session, move around a small map and collect pickups for points in a timed round. It is the owner's first game project and is meant as a clean, working starting point, with placeholder assets and no advanced effects.

## Start

- **Idea** `[stated]` — "A simple multiplayer game base in Unreal Engine 5 (C++): 2 to 4 players join one session, move around a small map and score points in a basic replicated game loop, with placeholder assets and no advanced effects." A minimal working multiplayer game that later games can be built on.
- **People** `[assumed]` — The owner and up to three people they know, playing together to try it. Not the public.
- **Problem** `[assumed]` — The owner has no working multiplayer starting point in Unreal Engine and this is their first game project. Today the alternative is starting from an engine template and working out joining, replication and scoring alone.
- **Kind** `[stated]` — Game. Project type: game, not app. Multiplayer, two to four players, Unreal Engine 5 with C++ (the owner named both).
- **Exists already** `[stated]` — Nothing: `D:\Projects\AI\ue5-multiplayer-base` was created empty for this brief. Whether Unreal Engine and its C++ build tools are installed on the owner's machine was not said.
- **Owner experience** `[standing]` — experienced developer (C#/.NET); newer to Python. Wants a one-line "why" for non-obvious decisions.
  - `[stated]` in the request: this is the owner's first game project.
- **Owner involvement** `[standing]` — reviews plans and results; Claude writes the code.
  - `[assumed]`: work that only the Unreal Editor can do (creating the map and placeholder assets, pressing Play, playtesting) is done by the owner from written step-by-step instructions, or scripted where that is possible.
- **Claude Code** `[standing]` — desktop app on Windows 11, PowerShell 5.1 as the main shell, Git Bash available.
- **Languages** `[standing]` — conversation, documents, code and commit messages in English.
- **Commit policy** `[standing]` — ask before each commit; never push, force-push or delete branches without asking.
- **Engineering conventions** `[standing]` — Conventional Commits; short-lived branches instead of committing non-trivial work to main; full type hints or strict typing; tests with every behaviour change; cross-platform scripts.
  - `[stated]` in the request: for a game, test-first covers little of what lives in the editor, so verification adds a playtest gate and a two-client network test.
- **Budget** `[open]` — Is there any money for building or running this? Default: none; only free tools and the free Unreal Engine licence terms, with no paid assets, plugins or services.
- **Deadline** `[assumed]` — None.
- **Platform** `[assumed]` — Windows PC only, keyboard and mouse, the owner's Windows 11 machine and similar machines of the other players.
- **Hosting** `[stated]` — No hosting. One player hosts and plays, the others join by the host's address over the local network or by typing its IP (the owner chose this). No dedicated server, no accounts.
- **Data and privacy** `[assumed]` — None kept. A player name typed for the match at most, held only for the session; nothing saved, nothing sent to a third party.
- **Accounts and roles** `[n/a]` — No accounts: players join by address. The only difference between players is that one of them hosts.
- **Money** `[open]` — Will this ever be sold or take money from players? Default: no; it is a personal base project with placeholder assets and nothing is sold.
- **Outside services** `[n/a]` — None: joining is by direct address, so no online platform, matchmaking, voice or analytics service is involved.
- **Expected life** `[assumed]` — Experiment and learning project that should stay usable as a base for later games.
- **Manage without code** `[assumed]` — A few match settings the owner can change in the editor or a config file without recompiling: round length, number of pickups, points per pickup, player limit.
- **Worries** `[stated]` — None stated as worries. The owner did point out, from the request, that "is it fun" can't be specified up front and that test-first covers little of what lives in the editor.
- **Track** `[assumed]` — Lite, sized for a game: only the owner and a few people they know, no data from strangers, no money, a cheap failure, under ten capabilities. A public release, an online service with accounts or selling it would raise it to Standard.
- **What a game changes** `[stated]` — From the request, for Blueprint's phases:
  - A playable prototype comes before the full specification, since "is it fun" can't be specified up front.
  - UX design becomes game design: core loop, controls, rules, and for multiplayer the authority model (what the server decides).
  - Verification adds a playtest gate and a two-client network test.
  - Engine version and plugins are pinned in the standards phase. The owner chose: latest stable Unreal Engine 5 release, which Blueprint checks at that time.

## Spec

- **Users and situations** `[assumed]` — The owner, and two or three friends or test clients, each on a Windows PC, playing short sessions now and then to try the base. On other days the owner runs several clients on one machine to test. Not for the public and not for players who expect a finished game.
- **Value** `[assumed]` — A multiplayer loop that demonstrably works for every player at once, in code the owner can read and extend, instead of an engine template with joining, replication and scoring still to be worked out.
- **Success** `[assumed]`
  - Early check, at the prototype: 2 players on one machine join the same session and see each other move; checked on the day the prototype is ready.
  - 4 players complete a full round and all 4 screens show the same scores and the same winner at the end; checked in the playtest before the first version is accepted.
  - A two-client network test passes in which a client cannot give itself a point the host did not award; checked with every change to scoring.
  - The owner can explain where the host decides and where clients only display, after reading the documentation; checked at handover.
  - At least 2 of 3 playtesters say they would play a second round; checked at the playtest gate. A weak answer is a reason to adjust the rules, not a failure of the base.
- **First version** `[assumed]`
  - Host a session from a simple start screen
  - Join a session by typing the host's address
  - Limit of four players, with a clear refusal for a fifth
  - Each player controls a placeholder character and sees the others move
  - Pickups appear around a small map; touching one gives a point and it reappears elsewhere (the owner chose pickups)
  - A timed round: waiting for at least two players, playing, results, then a new round
  - A scoreboard and a round timer that show the same values to every player
  - The winner is shown to everyone when the round ends
  - A player leaving, or joining mid-round, does not break the round for the others
- **Later** `[assumed]`
  - Finding sessions over the internet through an online platform; brought in when the owner wants to play with people outside the local network without sharing an address
  - A dedicated server; brought in when a session must outlive the host
  - Other scoring rules such as holding a zone or tag; brought in after the playtest, if pickups alone are not fun
  - Real art, sound and effects; brought in when a specific game is built on the base
  - Gamepad support; brought in when a player asks for it
  - A lobby with ready-up and player names; brought in when sessions with four people feel disorganised
- **Not doing** `[assumed]`
  - Advanced visual or sound effects: the owner said no advanced effects
  - Final art: the owner said placeholder assets
  - Accounts, friends lists, matchmaking, voice chat: joining is by address among people who know each other
  - Saving progress between sessions: a round has no lasting state
  - AI opponents and single-player: the point is the multiplayer loop
  - Cheat protection beyond the host deciding the score: the players know each other
  - Consoles, mobile, Mac, Linux and store publishing: Windows only, nothing is released
- **Journeys** `[assumed]`
  - Hosting: the owner starts the game and chooses to host; the map loads and they can move while waiting; when a second player arrives the round starts. Goes wrong: the firewall blocks the port and nobody can join, so the host needs to be told which address and port to share and what to allow.
  - Joining: a friend starts the game, types the host's address and joins; they appear on the map and in the scoreboard. Goes wrong: wrong address or host not running, the session is full, or the game versions differ; each gives a message that says which, and returns to the start screen.
  - Playing a round: players run to pickups, scores rise, the timer runs out, the winner is shown, a new round begins. Goes wrong: two players touch the same pickup at the same moment and only one may score; a player with a slow connection sees a pickup the host has already given away; scores are tied at the end.
  - Leaving: a player quits or loses the connection; the others carry on and the scoreboard shows they left. Goes wrong: the host quits, which ends the session for everyone, and the clients are told so and returned to the start screen instead of hanging.
  - Testing alone: the owner starts two or more clients on one machine to check a change. Goes wrong: something works in the editor's play mode and fails between two separately started game instances.
- **Roles and permissions** `[assumed]` — Host and client. The host's game decides everything that counts: who is in the session, where pickups are, who scored, the timer, the round state and the winner. Clients send their movement input and display what the host reports. No administrator beyond the host.
- **Content and data** `[assumed]` — One small map built from the engine's basic shapes, a placeholder character and a placeholder pickup, all from engine starter content or made in the editor, so no licences beyond the engine's own. Nothing is imported, exported or saved.
- **Quality** `[assumed]` — Smooth movement for four players on a local network on an ordinary gaming PC; a player's own movement responds without visible delay; scores and timer never differ between players for more than a moment. English on-screen text only. No accessibility targets beyond readable text and colours that do not rely on red versus green alone.
- **Constraints** `[stated]` — Unreal Engine 5 and C++ gameplay code (the owner named both); latest stable engine release, pinned in the standards phase; two to four players; placeholder assets; no advanced effects; Windows 11 development machine; the Unreal Engine licence terms apply.
- **Sensitive ground** `[n/a]` — None: no personal data is kept, no money is taken, nothing is published, and the players are people the owner knows.
- **Core loop** `[assumed]` — See a pickup, run to it before the others, score, look for the next one, until the timer ends. Default numbers to tune in the prototype: rounds of about three minutes, several pickups on the map at once, one point each.
- **Controls** `[assumed]` — Keyboard and mouse: move, look, jump. A key to show the scoreboard and a way back to the start screen. Third-person or top-down view is decided in the game design phase after the prototype.
- **Authority model** `[stated]` — The owner chose one player hosting and the others joining, and asked that the design state what the server decides. Reading of that: the host is the server and the only one that awards points, places pickups, runs the timer and changes the round state; a client never reports its own score.
- **Prototype first** `[stated]` — From the request: a playable prototype comes before the full specification. Reading of that: the first thing built is two players moving on a grey map and collecting one kind of pickup, and the specification is completed after the owner has played it.

## Changes

None yet.
