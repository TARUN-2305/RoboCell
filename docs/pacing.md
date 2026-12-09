# Pacing simulation

Written by `RoboCell.Core.Game.Pacing` with `-WritePacing` (docs/12 §11, §19). Four scripted players live through 20 nights; each sleeps as soon as the receipt prints, so these are the shortest play times. Times are play time (minutes:seconds) since the game began.

| Player | Nights | Play time | First coins (after the shift starts) | First upgrade | Coins at the end | Grips | Slips | Drops | Program runs |
|---|---|---|---|---|---|---|---|---|---|
| eager | 20 | 72:12 | 15 s | 1:05 | 918 | 407 | 0 | 0 | 0 |
| careful | 20 | 104:04 | 23 s | 1:37 | 917 | 407 | 0 | 0 | 0 |
| saver | 20 | 72:11 | 15 s | never | 946 | 407 | 0 | 0 | 0 |
| programmer | 20 | 92:39 | 23 s | 1:37 | 913 | 407 | 0 | 0 | 362 |

## Something new (the careful player)

| When | Night | What | Since the last |
|---|---|---|---|
| 0:00 | 1 | the claw, blocks | 0:00 |
| 1:00 | 1 | first coins | 1:00 |
| 1:37 | 1 | rubber pads bought | 0:36 |
| 3:07 | 2 | balls | 1:29 |
| 3:07 | 2 | V-jaws in stock | 0:00 |
| 6:50 | 3 | the teach pendant | 3:43 |
| 11:45 | 4 | rubber ducks | 4:55 |
| 11:45 | 4 | loops and speed | 0:00 |
| 44:26 | 10 | plush bears | 32:41 |

## Night by night (the careful player)

| Night | Boxes | Stars | Earned | Bill | Slips | Drops | Night length |
|---|---|---|---|---|---|---|---|
| 1 | 5 of 5 | 15 | 22 | 2 | 0 | 0 | 3:07 |
| 2 | 6 of 6 | 18 | 33 | 3 | 0 | 0 | 3:43 |
| 3 | 7 of 7 | 21 | 42 | 4 | 0 | 0 | 4:55 |
| 4 | 7 of 7 | 21 | 50 | 5 | 0 | 0 | 5:51 |
| 5 | 7 of 7 | 21 | 53 | 4 | 0 | 0 | 5:23 |
| 6 | 7 of 7 | 21 | 44 | 4 | 0 | 0 | 4:51 |
| 7 | 7 of 7 | 21 | 53 | 5 | 0 | 0 | 5:50 |
| 8 | 7 of 7 | 21 | 51 | 5 | 0 | 0 | 5:50 |
| 9 | 7 of 7 | 21 | 45 | 4 | 0 | 0 | 4:54 |
| 10 | 7 of 7 | 21 | 55 | 4 | 0 | 0 | 5:25 |
| 11 | 7 of 7 | 21 | 61 | 5 | 0 | 0 | 5:50 |
| 12 | 7 of 7 | 21 | 54 | 4 | 0 | 0 | 5:26 |
| 13 | 7 of 7 | 21 | 59 | 5 | 0 | 0 | 6:24 |
| 14 | 7 of 7 | 21 | 45 | 3 | 0 | 0 | 4:11 |
| 15 | 7 of 7 | 21 | 56 | 4 | 0 | 0 | 5:20 |
| 16 | 7 of 7 | 21 | 56 | 4 | 0 | 0 | 4:54 |
| 17 | 7 of 7 | 21 | 57 | 4 | 0 | 0 | 4:51 |
| 18 | 7 of 7 | 21 | 67 | 5 | 0 | 0 | 5:43 |
| 19 | 7 of 7 | 21 | 62 | 5 | 0 | 0 | 5:33 |
| 20 | 7 of 7 | 21 | 64 | 5 | 0 | 0 | 5:58 |
