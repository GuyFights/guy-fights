# Challenges

- `Challenges.hpp`: definitions, match setup per tier, records per tier.
- `Tuning.hpp`: every number of a Challenge and the rule modifiers.
- `ChallengeCatalog.hpp`: reads `Assets/Challenges`.
- `Live.hpp`: the state of a running Challenge.
- `Describe.hpp`: tier differences, the progress line of the fight.

The rules run in `Shared/Gameplay/ChallengeRules.cpp`; the screens are in `Assets/UI/Challenges.cpp`; the bot harness is `Tools/ChallengeSim.cpp`.
