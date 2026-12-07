# Challenges

One folder per Challenge: `<id>/manifest.json` (format `guy-fights.challenge`) and `<id>/challenge.json` (the Challenge itself: Guys, rule, text, numbers and its own area). Read when the game is built, so rebuild after a change. A Challenge with an unknown Guy or rule, or a number out of range, is left out.

## Numbers

- `tuning`: the numbers of Normal. `limit` (seconds, 0 for none) stays at the top level.
- `tiers`: `easy`, `normal`, `hard`, `expert`; each names only what differs from Normal. Tiers change numbers, never rules, objectives or layouts.
- `rating` (1 gentlest to 5) and `quickWin` (seconds) come from the bot harness (`Tools/TuneChallenges.py --ratings`).
- `summary`: one line on what is different here (shown on the card and in the fight).

| Number | Meaning | Absent |
|---|---|---|
| `heroHp`, `heroDamage` | the player Guy's HP and attack damage | the Guy's own Classic value |
| `foeHp`, `foeSize` | the opponent's HP and size in percent | own value, 100 |
| `heroPower`, `foePower` | multiplier on all damage that side deals | 1 |
| `foeSpeed` | opponent movement multiplier | 1 |
| `foeAi` | 0 moves like a Basic Guy; 1 Easy to 4 Expert Computer | 0 |
| `gloveInterval` | Boxing Guy's punch interval multiplier | 1 |

## Rule modifiers

Each is applied whenever the data has it: `waves` {groups, size (1 to 3, at most 10 Henchmen), hp, damage}, `treasure` {claims, heal, respawn}, `blasts` {interval, warning, damage, radius}, `stress` {interval, step, max}, `volume` {interval, duration, multiplier}, `lights` {interval, duration, cone, noteSpeed}. A modifier must be in `tuning` to exist; tiers change its numbers.
