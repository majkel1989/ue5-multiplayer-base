# MultiplayerBase

A 2 to 4 player host-and-join pickup game in Unreal Engine 5.9 and C++, meant as a base for later games. Players move around a grey map together and collect pickups for points in timed rounds. A round starts once two players are in, lasts three minutes, and shows the scores for ten seconds before the next one.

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

To work on the code in Visual Studio, generate the solution, and again after adding, moving or deleting source files:

```powershell
./scripts/generate-project-files.ps1
```

In Visual Studio, choose **Development Editor** and **Win64**, then right-click **MultiplayerBase** under **Games** and choose **Build**. Do not use **Build Solution**: it also compiles the engine's own C# projects, and with an engine installed by the launcher that can fail with `'EditorApp' could not be found` and missing `UE5ProgramRules.dll` and `MarketplaceRules.dll`. Those errors are not from this project.

## Package it for others

Close the editor and every game window, then:

```powershell
./scripts/package.ps1
```

This makes `Saved/Package/Windows`, a folder that runs on a Windows PC without the engine. The first run took 18 minutes. Each run replaces the folder, including settings changed inside it.

Zip the folder and give it to the others; they unzip it and start `MultiplayerBase.exe`. If Microsoft's C++ runtime is missing, the game offers to install it (it is in the package). Windows may warn that the publisher is unknown, because the game is not signed. Everyone needs a package made from the same version of the project.

## Host and join

The game opens on a start screen. **Host** loads the grey map (`Content/Maps/Arena`) and shows, at the bottom left, the address and port for the others. They type it on their start screen and press **Join** (or Enter). On one local network the host's computer name, such as `bob-pc`, usually works too: the game looks up its address. A computer with several network adapters lists several addresses: give the one on the network you share (with Tailscale, the one that starts with `100.`). To leave, close the window. Four can play at once. Someone who leaves during a round stays on the scoreboard as `(left)` until the next one; when the host leaves, everyone returns to the start screen.

Windows Firewall on the host must allow the game on UDP port 7777: when Windows asks, allow it for the type (private or public) that Windows Settings shows for the network you play over. The program is `UnrealEditor.exe` when run from this project, and `MultiplayerBase\Binaries\Win64\MultiplayerBase.exe` in a package. Only the host needs this. A local address works on one local network; to play over the internet, use Tailscale (`docs/owner-guide.md`, "Play over the internet"). If another program holds that port, the host takes the next one and shows it.

To try it on one machine, after a build, from the project folder, open a window on the start screen twice:

```powershell
./scripts/play.ps1 -Role menu
```

`-Role host` and `-Role join` skip the start screen; `-Address` says whom to join, and `-OtherVersion` makes that window a different version, which a host refuses.

Every pickup gives a point. The orange cube also makes you run faster for 8 seconds, and the blue cone makes you jump higher for 8 seconds. With that jump you can reach the pickups on the platforms.

Controls: W, A, S, D to move, the mouse to look, Space to jump, the mouse wheel to move the camera nearer or farther, V to switch between third-person and first-person. Click in a window to give it the mouse; Alt+Tab to get it back; Alt+F4 closes a game window.

## Match settings

The host's game reads these from `Config/DefaultGame.ini`, section `[MultiplayerBase.Match]`. Change a value, close the host's window and start it again: no rebuild is needed. What the other players have in their own files does not count.

In a package that file is sealed inside. Make a text file `MultiplayerBase/Saved/Config/Windows/Game.ini` in the package folder instead, with the same section and only the values you change:

```ini
[MultiplayerBase.Match]
RoundSeconds=60
```

| Name | Default | Allowed |
|---|---|---|
| `RoundSeconds` | 180 | 10 to 3600, whole |
| `PickupCount` | 5 | 1 to 50, whole; at most one fewer than the map has floor spots |
| `PointsPerPickup` | 1 | 1 to 100, whole |
| `PlayerLimit` | 4 | 2 to 4 |
| `RunningSpeed` | 7 | 2 to 20, metres per second |

A missing or unusable value falls back to its default. The host's log (`Saved/Logs/Play-host.log` when started with `play.ps1`, `MultiplayerBase/Saved/Logs/MultiplayerBase.log` in a package) says which, and lists the values in use on a line starting `Match:`.

## Where the host decides

The player who hosts runs the only game that counts. The others send their movement and draw what the host reports.

- **Only on the host:** `AMultiplayerBaseGameMode`. The engine creates a game mode on the server and nowhere else, so no client has one to misuse. It lets players in, places pickups, runs the round and names the winner. `HandlePickupTouched` is the only place a point is given.
- **Sent to everyone:** `AMultiplayerBaseGameState` (round, time left, winners, who left) and each player's score. The host writes them; changing them on a client changes only that client's screen.
- **Display only:** `AMultiplayerBaseHUD` and the camera.
- **The exception is movement:** a client moves its own character at once, so that it feels immediate, and the host replays each move and corrects it if they disagree. That is why a boost needs `MultiplayerBaseMovement`: both sides must use the same speed for the same move.

## Extend it

Decide on the host, send the result, draw it on every screen. Put logic that needs no engine in `Rules/`, with a test in `Tests/`.

- **A new match setting:** add it to `Rules/MatchSettings`, use it in the game mode, list it in `Config/DefaultGame.ini` and in the table above.
- **A new kind of pickup:** add it to `EBoost` in `Rules/BoostRules.h`, give it a look in `AMultiplayerBasePickup::OnRep_Boost`, and its effect where `HandlePickupTouched` grants a boost. If it changes how a player moves, `MultiplayerBaseMovement` must know it too.
- **Another way to score:** give the points in the game mode, next to `HandlePickupTouched`, never in code a client runs.
- **Another map:** put it in `Content/Maps`, change `GameMap` in `MultiplayerBaseGameInstance.cpp`, and add it to `MapsToCook` in `Config/DefaultGame.ini`. Without that last step it works in the editor and is missing from the package.

`MultiplayerBase.Network.OnlyTheHostGivesPoints` fails if points can be given on a client. Keep it passing.

## Where things are

| Path | What |
|---|---|
| `Source/MultiplayerBase/` | the game's C++ code; tests are in `Tests/` |
| `Source/MultiplayerBase/MultiplayerBaseGameMode.cpp` | what only the host decides, including giving points and running the round |
| `Source/MultiplayerBase/MultiplayerBaseMovement.cpp` | how a boosted player moves the same on their own screen and on the host |
| `Source/MultiplayerBase/Rules/BoostRules.h` | how long boosts last and how strong they are |
| `Source/MultiplayerBase/MultiplayerBaseHUD.cpp` | what every screen only displays |
| `Source/MultiplayerBase/MultiplayerBaseMenu.cpp` | the start screen |
| `Source/MultiplayerBase/MultiplayerBaseGameInstance.cpp` | hosting, joining and what to say when a join fails |
| `Config/` | engine and project settings |
| `scripts/` | build, test, play and package |
| `docs/` | the plan (`docs/blueprint.md`) and status (`docs/STATE.md`) |
