# Owner guide

Status: draft · Updated: 2026-12-18

## In short

What you can do without writing code: shape the map, change the match settings, try each feature, and run the final playtest with a packaged game.

## Make the grey map (once)

Build first (`./scripts/build.ps1`), then double-click `MultiplayerBase.uproject`. The editor opens on an empty, untitled level, because the map does not exist yet.

Distances are in centimetres. Set each object's Location, Rotation and Scale in the Details panel on the right. To add an object, use the toolbar's add button (a cube with a plus): Shapes → Cube, or Basic → Player Start.

1. File → New Level → **Basic** → Create. It comes with a floor, sun, sky and one player start.
2. In the Outliner, delete **Floor**. Keep the lights, sky, fog and clouds.
3. Add five cubes:

   | What | Location (X, Y, Z) | Scale (X, Y, Z) |
   |---|---|---|
   | floor | 0, 0, -50 | 30, 30, 1 |
   | wall | 1500, 0, 150 | 1, 30, 3 |
   | wall | -1500, 0, 150 | 1, 30, 3 |
   | wall | 0, 1500, 150 | 30, 1, 3 |
   | wall | 0, -1500, 150 | 30, 1, 3 |

4. Have four player starts (move the one that is there and add three). The yaw is the Z value of Rotation, and turns each player towards the middle:

   | Location (X, Y, Z) | Yaw |
   |---|---|
   | 1200, 1200, 100 | -135 |
   | -1200, 1200, 100 | -45 |
   | -1200, -1200, 100 | 45 |
   | 1200, -1200, 100 | 135 |

5. File → Save Current Level As → under **Content**, make a folder `Maps` and save as `Arena`. The name and folder must match exactly.

## Choose where pickups lie (optional)

Without this, the game uses nine built-in spots: the middle and eight around it.

1. Open `Arena`, then use the add button and search for **Target Point**.
2. Place at least six, each about 80 above the floor (Z = 80) and at least 200 apart. Five get a pickup, and the others are where a collected one can go.
3. Save the level.

Once the map has a Target Point on the floor, pickups use only the spots you marked. With fewer than six floor spots, there are fewer pickups than usual. Platform spots (below) do not count as floor spots.

## Put pickups up high

Two platforms, each with a spot that only a player with the jump boost (blue cone) can reach. Build first, then open `Arena` in the editor.

1. Add two cubes:

   | What | Location (X, Y, Z) | Scale (X, Y, Z) |
   |---|---|---|
   | platform | 450, 450, 75 | 3, 3, 1.5 |
   | platform | -450, -450, 75 | 3, 3, 1.5 |

2. Use the add button, search for **Target Point**, and place one on each platform:

   | Location (X, Y, Z) |
   |---|
   | 450, 450, 230 |
   | -450, -450, 230 |

3. Save the level.

Any Target Point higher than Z = 150 counts as high. White pickups take the high spots first; the cube and the cone always stay on the floor. If you marked no floor spots yourself, the nine built-in ones are still used.

## Reach a high pickup

Run `./scripts/play.ps1 -Role host`, then `./scripts/play.ps1 -Role join`, and try in the joined window while a round is being played.

- Each platform has a white sphere above it.
- Without a boost, run and jump at a platform from several sides: you never get up and never get the point.
- With only the speed boost (orange cube): the same.
- Take the blue cone and, within 8 seconds, jump onto a platform: you land on it and get the point.
- After a white sphere is collected elsewhere, an empty platform gets a sphere again.

## Try it with two players

**In the editor:** open the menu with three dots next to the Play button. Set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**, then press Play. Click in a window to control it; Shift+F1 frees the mouse, Esc stops.

**As two separate games:** close the editor, then run `./scripts/play.ps1 -Role host`, wait for the map, then `./scripts/play.ps1 -Role join`.

What you should see, both ways:

- Each window shows its own character from behind, a grey cylinder with a block marking its front.
- The two players start in different corners.
- W, A, S, D move, the mouse looks around (mouse up looks up), Space jumps.
- When one player moves or jumps, the other window shows it smoothly.

## Collect pickups

Points count only while a round is being played, so use two players:

- Five pickups lie on the map, one of them in the middle, and both windows show them in the same places: three white spheres, an orange cube and a blue cone.
- The top left lists `Player 1: 0` and `Player 2: 0`; your own line ends in `(you)`.
- Walk into one. Your score goes up by one in both windows, and that pickup jumps to a spot that had none.
- Collect a few with each player. Both windows always show the same numbers and the same pickup positions.
- Run both players into one pickup together, from opposite sides. Only one of them gets the point.

## Take a boost

Build, close the editor, then run `./scripts/play.ps1 -Role host`, then `./scripts/play.ps1 -Role join`. Boosts are given only while a round is being played. Try each step in the joined window first: that is where a fault would show.

- Both windows show the same orange cube and the same blue cone among the white spheres.
- Take the orange cube: you get a point and run half as fast again. After 8 seconds you are back at your normal speed.
- Take the blue cone: you get a point and jump about twice as high. After 8 seconds your jump is normal again.
- While boosted, keep running and jumping, also at the moment the boost ends: you are never jerked back or forward.
- Take both shortly after each other: you run faster and jump higher at once.
- The other window shows the boosted player moving smoothly, and its own player is no faster.
- Take a boost in the last seconds of a round: it is gone when the results show.

## Watch one round

A round takes three minutes. Use two separate games (`-Role host`, then `-Role join`, as above), so that the second player joins when you choose.

- With only the host in, the yellow line says `Waiting for players`, and walking into a pickup gives no point.
- When the second player joins, both windows show `Time left 3:00` counting down, the same time in both.
- Collect a few points with each player.
- At `0:00` both windows say `Round over, next in 0:10`. The scores stay, and the pickups give no point.
- Ten seconds later a new round starts and both scores are 0.

## See who won

Use two separate games again, side by side.

- During a round, both windows list the same scores and the same time.
- End one round with different scores. At `0:00` both windows show a large line such as `Winner: Player 1, 3 points` for ten seconds. Your own player is marked `(you)`.
- End one round with equal scores (collecting nothing is enough). Both windows show `Tie: Player 1 and Player 2, 0 points`.
- The large line disappears when the next round starts.

## Host and join from the start screen

Build, close the editor, then run `./scripts/play.ps1 -Role menu` twice. Alt+Tab moves between the windows.

- Both windows show **MultiplayerBase**, a **Host** button, an address box and a **Join** button.
- In the first, press **Host**. The grey map loads, you can move, and the bottom left says `Others join at:` with one or more addresses.
- In the second, type one of those addresses (`localhost` also works on the same machine) and press **Join**. It lands on the map and both scoreboards list two players.
- Close the second and open it again. Type `hello?` and press Join: the yellow line says it is not an address.
- Type `hello` and press Join: it says `Looking for hello...`, and after a few seconds that it could not find that computer. The window keeps responding meanwhile.
- Type the host's computer name (run `hostname` in PowerShell to see it) and press Join: it joins like an address does.
- Type `127.0.0.1:7999` and press Join: after about 15 seconds it says nothing answered. This is also what a host that is not running looks like.
- Run `./scripts/play.ps1 -Role menu -OtherVersion` and join the host: it says the host runs a different version.
- A full session needs five windows: with four in, the fifth is told the session is full.

## A full game, leaving and quitting

Build, close the editor, then run `./scripts/play.ps1 -Role host` once and `./scripts/play.ps1 -Role join` three times, waiting for each window to reach the map. Five games at once need a fair amount of memory.

- Every window lists four players.
- Run `./scripts/play.ps1 -Role menu`, type `localhost` and press Join: it says the session is full, and the four carry on.
- While a round is on, close one of the joined windows. The others play on, and their list shows that player as `(left)`.
- In the start screen window, join again: the freed place lets you in, at 0 points, with the round's time left.
- Close the host's window. Every other window returns to the start screen and says `The session ended: lost the connection to the host.`

## Move the camera

Build, close the editor, then run `./scripts/play.ps1 -Role host`, then `./scripts/play.ps1 -Role join`. Click in the window you are trying.

- You start behind your character.
- Turn the mouse wheel up: the camera comes nearer, and stops before it reaches the character. Turn it down: it goes farther, and stops too.
- Zoomed out, back up to a wall and turn towards the middle: the camera stays inside the wall.
- Press V: you see through your character's eyes, without your own body in the way. Turn the wheel: nothing changes.
- Press V again: you are behind your character at the distance you had before.
- Throughout, the other window shows your character as before, body and all.

## Change the match settings

No rebuild is needed. The values are in `Config/DefaultGame.ini`, under `[MultiplayerBase.Match]`; the README lists what each allows.

- Change `RoundSeconds=180` to `RoundSeconds=30` and save.
- Run `./scripts/play.ps1 -Role host`, then `./scripts/play.ps1 -Role join`. The round counts down from 0:30, and you run a little faster than before this change (7 m/s).
- Close both windows and put `180` back.

## Play over the internet

Tailscale is a free app that lets friends in other homes reach your PC as if they were on your network. Try this with one friend before the full playtest.

You, once:

1. Install Tailscale from https://tailscale.com/download and sign in.
2. Open https://login.tailscale.com/admin/machines, open the menu of your PC and choose **Share**. Send each friend their own invite.

Each friend, once: install Tailscale, sign in with their own account, then open your invite and accept it.

Every time you play:

1. Check that Tailscale is connected on every PC.
2. Start the packaged game and press **Host**. The bottom left lists your addresses: give your friends the Tailscale one, which starts with `100.`, including the port (`:7777`). Connect Tailscale before you press Host, or its address is missing.
3. They type it on the start screen and press **Join**.

If a friend is told there is no answer:

- Ask them to run `tailscale ping <your Tailscale address>` in PowerShell. No reply means that Tailscale does not connect you: check the invite, and that both are signed in. `via DERP` in the reply means that the traffic is relayed, so expect more delay.
- If it replies, check that the game is still hosting and that the port is the one at the bottom left. Tailscale adds its own Windows Firewall rule (`Tailscale-In`), so the game normally needs no extra one.

A friend you share with can reach more on your PC than the game. When you no longer play together, remove the share in the same menu.

## The final playtest

Best with four players on separate PCs; two are enough for everything except the full session. For friends in other homes, first do "Play over the internet" above, with one friend.

Before the others come:

1. Close the editor and every game window, then run `./scripts/package.ps1`. At the end it prints where the package is.
2. Zip the `Windows` folder it names and give the zip to each player. They unzip it and start `MultiplayerBase.exe`. If Windows warns about an unknown publisher, choose **More info**, then **Run anyway**.
3. Start it yourself and press **Host**. When Windows Firewall asks, allow the type (private or public) that Windows Settings shows for the network you play over.

Play, and note what you see:

1. **Joining.** Everyone types the address you gave them (over the internet, the Tailscale one) and presses Join. Did it start on PCs without Unreal Engine?
2. **A fifth.** With four in, start the game once more on any PC and join: it says the session is full.
3. **A full round.** At the end, compare all screens: the same scores, the same time, the same winner.
4. **One pickup, two players.** Run into it together: only one gets the point.
5. **Movement.** Watch the others run and jump, also while boosted: no jerking.
6. **Camera and high pickups.** The mouse wheel and V work for everyone; a platform is reached only with the blue cone.
7. **Leaving.** One player closes the game mid-round (Alt+F4): the others play on and see `(left)`. They join again in the same round and start at 0. Is letting them in mid-round what you want?
8. **The host quits.** Close your game: within about 15 seconds everyone is back on the start screen with a message.
9. **Ask each player:** would you play a second round?

Then, for yourself:

- Say in your own words where the host decides and what the others only display (README, "Where the host decides").
- Make the settings file described in the README under "Match settings", with `RoundSeconds=60`, and host again: the round counts down from 1:00, without a rebuild.

Report the results with `/blueprint build`.
