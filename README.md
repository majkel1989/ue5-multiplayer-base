# MultiplayerBase

A 2 to 4 player host-and-join pickup game in Unreal Engine 5.9 and C++, meant as a base for later games. Right now it is a prototype: players move around a grey map together and collect pickups for points in timed rounds. A round starts once two players are in, lasts three minutes, and shows the scores for ten seconds before the next one.

## What you need

- Windows 11
- Unreal Engine 5.9
- Visual Studio 2022 17.14 with the C++ game development tools (toolset 14.44)

The scripts find the engine in the Windows registry. To use another install, set the `UE_ROOT` environment variable to its folder.

## Build and test

From the project folder, in PowerShell:

```powershell
./scripts/build.ps1
```

```powershell
./scripts/test.ps1
```

`build.ps1` compiles the project for the editor. `test.ps1` runs the automation tests without opening a window and fails if a test fails or if none ran. Build first: the tests run what was last built. The engine log of a test run is `Saved/Logs/Test.log`.

If PowerShell refuses to run scripts, run one like this: `powershell -ExecutionPolicy Bypass -File scripts/build.ps1`.

To open the editor, double-click `MultiplayerBase.uproject` after a build.

## Host and join

The game opens on a start screen. **Host** loads the grey map (`Content/Maps/Arena`) and shows, at the bottom left, the address and port for the others. They type it on their start screen and press **Join** (or Enter). A computer with several network adapters lists several addresses: give the one on the network you share. To leave, close the window. Four can play at once. Someone who leaves during a round stays on the scoreboard as `(left)` until the next one; when the host leaves, everyone returns to the start screen.

Windows Firewall on the host must allow the game (from this project, `UnrealEditor.exe`) on UDP port 7777. If another program holds that port, the host takes the next one and shows it.

To try it on one machine, after a build, from the project folder, open a window on the start screen twice:

```powershell
./scripts/play.ps1 -Role menu
```

`-Role host` and `-Role join` skip the start screen; `-Address` says whom to join, and `-OtherVersion` makes that window a different version, which a host refuses.

Controls: W, A, S, D to move, the mouse to look, Space to jump. Click in a window to give it the mouse; Alt+Tab to get it back; Alt+F4 closes a game window.

## Where things are

| Path | What |
|---|---|
| `Source/MultiplayerBase/` | the game's C++ code; tests are in `Tests/` |
| `Source/MultiplayerBase/MultiplayerBaseGameMode.cpp` | what only the host decides, including giving points and running the round |
| `Source/MultiplayerBase/MultiplayerBaseHUD.cpp` | what every screen only displays |
| `Source/MultiplayerBase/MultiplayerBaseMenu.cpp` | the start screen |
| `Source/MultiplayerBase/MultiplayerBaseGameInstance.cpp` | hosting, joining and what to say when a join fails |
| `Config/` | engine and project settings |
| `scripts/` | build and test |
| `docs/` | the plan (`docs/blueprint.md`) and status (`docs/STATE.md`) |
