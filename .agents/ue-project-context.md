# UE Project Context

*Engine: UE 5.9 · Last updated: 2026-12-18*

The installed UE skills target 5.8: check APIs against the 5.9 headers.

## Engine & Project
- **Engine version:** `EngineAssociation` 5.9; installed build 5.9.0, not a source build. Scripts find it through the registry or `UE_ROOT`.
- **Project:** MultiplayerBase, a game. A 2 to 4 player host-and-join pickup game, as a base for later games.
- **Platform:** Windows (Win64), keyboard and mouse
- **Plan and status:** `docs/STATE.md`, `docs/blueprint.md`

## Modules
**Primary game module:** MultiplayerBase

| Module | Host type | Public deps | Private deps |
|---|---|---|---|
| MultiplayerBase | Runtime | Core, CoreUObject, Engine, InputCore, EnhancedInput | Slate, SlateCore, Sockets, EngineSettings; editor builds also CQTest, IrisCore, NetCore, UnrealEd |

- It also links the system library `iphlpapi.lib`, used to list the host's addresses.
- IrisCore is linked only for the network tests; the game does not use Iris.

## Plugins

| Plugin | State | Maturity | Notes |
|---|---|---|---|
| EnhancedInput | enabled | stable | player input |
| Iris | disabled | Beta | deliberate (D-6) |
| AndroidFileServer | disabled | not checked | not needed |

- Other engine plugins keep their engine defaults. CommonUI, GameplayAbilities, StateTree and ReplicationGraph are off by default and not enabled here.
- No in-house plugins and no Fab or marketplace plugins listed.

## Coding conventions
- **Style:** Epic's standard and prefixes; `.clang-format` (tabs, Allman braces, no include sorting)
- **Names:** engine classes start with `MultiplayerBase`; rule classes are `F...Rules`
- **Object references:** `TObjectPtr` in `UPROPERTY`
- **API macro:** none used (single module)
- **Log category:** `LogMultiplayerBase`
- **Assertions:** no `check`, `ensure` or `verify` in the source, only `CastChecked`. Policy: `[unknown]`
- **Layout:** flat module with `Rules/` and `Tests/`; includes are written from the module root
- **Rules:**
  - Only the host decides admission, pickups, points, timer, round state and winner (D-5).
  - Rule logic goes in plain C++ with tests (D-7).
  - No user-specific paths, and no generated tokens in config.

## Gameplay framework

| Role | Class |
|---|---|
| GameMode | `AMultiplayerBaseGameMode` (arena), `AMultiplayerBaseMenuGameMode` (start screen); both derive from `AGameModeBase` |
| GameState | `AMultiplayerBaseGameState` (`AGameStateBase`) |
| PlayerController, PlayerState | no project subclass; the score is the engine's `APlayerState` score |
| Character | `AMultiplayerBaseCharacter` |
| Movement | `UMultiplayerBaseMovement` (`UCharacterMovementComponent`) |
| HUD | `AMultiplayerBaseHUD`, `AMultiplayerBaseMenuHUD` |
| GameInstance | `UMultiplayerBaseGameInstance` (host, join, failure messages) |
| Pickup | `AMultiplayerBasePickup` |

No project subsystems. GAS is not used.

## Networking
- **Model:** listen server, joined by IP address; no online platform. UDP 7777, or the next free port.
- **Replication:** classic; `net.Iris.UseIrisReplication=0`
- **Push model:** not used; the engine default is off. ReplicationGraph is not used.
- **Boosts:** client moves carry boost flags, and the host accepts only boosts it granted (D-10).
- **Timeouts:** 15 s to connect and 15 s of silence
- **Players:** 2 to 4, no spectators. Tick rate and bandwidth budget: `[unknown]`

## Input
Enhanced Input. `FMultiplayerBaseInput` creates the actions and mapping context in C++, so there are no input assets. `AMultiplayerBaseCharacter` adds the context.

## UI
Start screen in Slate; scoreboard, timer and results drawn on the HUD canvas. No UMG or CommonUI.

## AI, streaming and saves
- No AI and no saves; both are out of scope.
- One map, `/Game/Maps/Arena`, with no sign of World Partition. The start screen uses `/Engine/Maps/Entry`.

## Build and test
- **Targets:** Game and Editor (`BuildSettingsVersion.V8`, include order 5.9); toolset 14.44
- **Scripts:** `./scripts/build.ps1`, `./scripts/test.ps1`, `./scripts/package.ps1` (Development package)
- **Tests:** named `MultiplayerBase.<Area>.<Case>`; network tests use CQTest
- **Match settings:** `[MultiplayerBase.Match]` in `Config/DefaultGame.ini`
- **New maps:** add them to `MapsToCook`, or they are missing from the package

## Team
- Solo owner, with Claude Code writing the code
- Git with a private GitHub remote, short-lived branches, pull requests off; ask before each commit or push
- Commit subjects: the profile says Conventional Commits, but recent ones use `T-12: ...`. Which applies: `[unknown]`
