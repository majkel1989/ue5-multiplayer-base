# MultiplayerBase

A 2 to 4 player host-and-join pickup game in Unreal Engine 5.9 and C++, meant as a base for later games. Right now it is a prototype: players move around a grey map together and collect a pickup for points in timed rounds. A round starts once two players are in, lasts three minutes, and shows the scores for ten seconds before the next one.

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

## Play two instances

The map is `Content/Maps/Arena`. After a build, from the project folder:

```powershell
./scripts/play.ps1 -Role host
```

Wait for the host's window to show the map, then:

```powershell
./scripts/play.ps1 -Role join
```

To join a host on another machine, add `-Address` with its IP address; Windows Firewall on the host must allow the editor on UDP port 7777.

Controls: W, A, S, D to move, the mouse to look, Space to jump. Click in a window to give it the mouse; Alt+Tab to get it back; Alt+F4 closes a game window.

## Where things are

| Path | What |
|---|---|
| `Source/MultiplayerBase/` | the game's C++ code; tests are in `Tests/` |
| `Source/MultiplayerBase/MultiplayerBaseGameMode.cpp` | what only the host decides, including giving points and running the round |
| `Source/MultiplayerBase/MultiplayerBaseHUD.cpp` | what every screen only displays |
| `Config/` | engine and project settings |
| `scripts/` | build and test |
| `docs/` | the plan (`docs/blueprint.md`) and status (`docs/STATE.md`) |
