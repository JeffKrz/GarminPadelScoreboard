# Connect IQ store listing (private beta)

Upload `watch/bin/PadelScore.iq` (build it with `scripts/build-watch.sh --package`)
at https://apps.garmin.com/developer/upload and tick **Beta app**, so only
your account can see and install it.

- **Type:** Device app
- **Title:** Padel Scoreboard Remote
  (the store already has an unrelated app called "Padel Score")
- **Category:** Sports / Fitness
- **Icon:** `watch/store/icon-500.png`

## Description

Remote control for a DIY padel scoreboard (Interstate 75W / Pico 2 W with a
Hub75 LED panel) over Bluetooth LE.

- UP / DOWN: point for team A / B; START: undo; tap a half: point for that team
- Shows points, games per set, and who serves from which side
- Records the match as a padel activity: heart rate, calories and time from the
  watch, plus the score — points and games charts, one lap per set, final
  score and winner in the summary
- Hold UP for the match menu: serving corrections, new match, save / discard

Needs the scoreboard firmware from https://github.com/JeffKrz/GarminPadelScoreboard.

## What's new

First beta: score control, serve side indicator, activity recording.
