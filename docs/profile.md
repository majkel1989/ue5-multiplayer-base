# UE5 multiplayer base — profile

Status: approved 2026-12-18 · Updated: 2026-12-18

## In short

A small multiplayer game base in Unreal Engine 5, written in C++: two to four players join one session, move around a small map and collect pickups for points in timed rounds. It is the owner's first game project and is meant as a clean, working starting point for later games, with placeholder assets and no advanced effects. The owner's own input for every planning step is `docs/idea-brief.md`; approved Blueprint documents win over it.

## Owner and way of working

- Owner: the project owner, sole decision maker
- Coding experience: experienced (C#/.NET); first game project, new to Unreal Engine. Wants a one-line "why" for non-obvious decisions.
- Involvement: reviews plans and results; Claude writes the code. Steps that only the Unreal Editor can do (creating a map, pressing Play, playtesting) are the owner's, from written step-by-step instructions (assumption, see the plan).
- Uses Claude Code through: desktop app on Windows 11, PowerShell 5.1 as the main shell, Git Bash available
- Languages: conversation in English, documents in English, code and commit messages in English
- Commit policy: ask before each commit; never push, force-push or delete branches without asking
- Pull requests: off (no git repository or GitHub remote yet)
- Engineering conventions: Conventional Commits; short-lived branches instead of committing non-trivial work to main; strict typing; tests with every behaviour change; cross-platform scripts; new repositories get `.gitattributes` with `* text=auto eol=lf`; no hard-coded user paths. For a game, test-first covers little of what lives in the editor, so verification adds a playtest gate and a two-client network test (owner said).
- Technology preferences: Unreal Engine 5 with C++ gameplay code (owner named both); engine 5.9.0 as installed; a blank C++ project with basic shapes, not a template (both chosen 2026-12-18). Projects live under `D:\Projects\AI\`.
- Constraints: budget none, free tools only (owner said 2026-12-18) · deadline none (assumed) · platform Windows PC, keyboard and mouse (assumed) · hosting none, one player hosts and the others join by address (owner said) · privacy nothing kept beyond a session (assumed) · accessibility readable text, no colour-only signals (assumed)

## Stakeholders

A personal project: the owner holds every role.

| Role | Who | Involvement |
|---|---|---|
| Decides scope, money and approvals | The owner | approves every checkpoint |
| Uses the product | The owner and up to three people they know | playtesters at the two playtest gates |
| Operates and maintains it | The owner, with Claude Code | builds on their own machine; nothing is hosted |
| Must be consulted | None | no money, no personal data, nothing published |

Hard constraints, with their source: Unreal Engine 5 and C++ (owner, the idea); two to four players (owner, the idea); placeholder assets and no advanced effects (owner, the idea); host-and-join by address, no dedicated server (owner, answer of 2026-12-18); no spending (owner, answer of 2026-12-18); the Unreal Engine licence terms (Epic's FAQ, checked 2026-12-18: free below US$1M lifetime revenue; the full licence text could not be read, so anything beyond that is unverified).

First risks seen, detailed in the plan: an automated two-client test may not run unattended; the installed engine may be a preview build; editor-only work cannot be done or checked by Claude.

## Classification

| Dimension | Value | Basis |
|---|---|---|
| Kind of application | Game: multiplayer, 2 to 4 players, Unreal Engine 5, C++ | owner said |
| Users and scale | The owner and up to three people they know | assumption, recorded in the plan |
| Data sensitivity | None | assumption: nothing is saved or sent to a third party |
| Accounts and roles | None; one player hosts, the others are clients | owner said (join by address) |
| Money | None: nothing is sold, nothing is spent | owner said 2026-12-18 |
| Outside services | None | owner said (join by address, no online platform) |
| Where data lives | Nowhere: match state exists only while a session runs | assumption |
| Expected life | Experiment and learning project, kept usable as a base | assumption |
| Starting point | Empty folder with the idea brief; engine 5.9.0 and Visual Studio already installed | fact: folder listing, `Engine/Build/Build.version`, Visual Studio folders, 2026-12-18 |

## Track

**Lite** — only the owner and a few people they know play it, it keeps no data, takes no money, and a failure costs an evening. A public release, an online service with accounts, or selling it would move it to Standard.

Tailoring for a game, from the owner's request. The installed Blueprint kit has no game-specific reference file, so these four points are applied by hand:

- A playable prototype comes before the requirements are final, because "is it fun" cannot be specified up front.
- Game design (core loop, controls, rules, and what the server decides) takes the place of UX design.
- Verification adds two playtest gates and a two-client network test.
- The engine version and plugins are pinned before any code is written.

## What applies

| Area | Depth | Reason, and what is left out |
|---|---|---|
| Product summary and success measures | light | In the plan; no market or user research for a personal base |
| Journeys and requirements | light | About ten requirements in the plan; journeys stay in the idea brief |
| UX and frontend | light, as game design | Core loop, controls, rules and the authority model; two plain screens and a scoreboard; no wireframes or design system |
| Architecture and modules | light | One game module on the engine's standard gameplay classes; no separate architecture document |
| Technology choices | light | Engine and language were named by the owner; the remaining choices are decisions in the plan |
| Data and integrations | n/a | Nothing is stored and no outside service is used |
| Security and privacy | light | Only the authority rule (clients cannot award themselves points); no cheat protection beyond it, the players know each other |
| Phases and tasks | light | One ordered task list in the plan, no delivery phases |
| Verification and quality | full | The point of a base is that the loop provably works for every player: automated rule tests, a two-client network test, two playtest gates |
| Managing without code | light | A handful of match settings in a config file |
| Engineering standards | light | The owner's standing conventions plus the engine pin, set up in the first task; no separate standards document |
| Claude Code setup | light | A short `CLAUDE.md` with the build and test commands, written with the first task |
| Automation | light | Build and test scripts run locally; no pipeline, nothing is hosted |
| Documentation and support | light | A README: how to build, host and join, and where the host decides |
| Deployment and operations | n/a | Nothing is deployed; a packaged build is handed to friends for the playtest |
| Estimates and risks | light | Task sizes and a few named risks in the plan |

## What already exists

Not an adoption: the folder held only the idea brief. Tools found on the machine are listed under "Starting point" above.
