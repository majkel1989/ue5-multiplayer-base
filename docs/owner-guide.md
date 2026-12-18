# Owner guide

Status: draft · Updated: 2026-12-18

## In short

What you can change in the game without writing code. For now that is the map: a grey floor with walls and the spots where players appear.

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

## Try it with two players

**In the editor:** open the menu with three dots next to the Play button. Set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**, then press Play. Click in a window to control it; Shift+F1 frees the mouse, Esc stops.

**As two separate games:** close the editor, then follow "Play two instances" in the README.

What you should see, both ways:

- Each window shows its own character from behind, a grey cylinder with a block marking its front.
- The two players start in different corners.
- W, A, S, D move, the mouse looks around (mouse up looks up), Space jumps.
- When one player moves or jumps, the other window shows it smoothly.

## Collect pickups

Points count only while a round is being played, so use two players:

- A sphere lies in the middle of the map, and both windows show it in the same place.
- The top left lists `Player 1: 0` and `Player 2: 0`; your own line ends in `(you)`.
- Walk into the sphere. Your score goes up by one in both windows, and the sphere jumps to another spot.
- Collect a few with each player. Both windows always show the same numbers and the same sphere position.

## Watch one round

A round takes three minutes. Use two separate games ("Play two instances" in the README), so that the second player joins when you choose.

- With only the host in, the yellow line says `Waiting for players`, and walking into the sphere gives no point.
- When the second player joins, both windows show `Time left 3:00` counting down, the same time in both.
- Collect a few points with each player.
- At `0:00` both windows say `Round over, next in 0:10`. The scores stay, and the sphere gives no point.
- Ten seconds later a new round starts and both scores are 0.
