# CW Logic — OK1TED prototype

Two new local modes in **Koch Trainer → CW Logic / CW Logic RX** on Classic
and Pocket. This prototype does not transmit RF or key an external rig.

- A round selects a secret of 3–6 characters uniformly from the active Koch
  lesson, filtered to plain ASCII letters and digits. Repetitions are permitted;
  the same symbol can only count once in a score. A round lasts at most 10 guesses.
- At the lobby, black single click cycles the length (initially 4), paddle starts.
- Key a full guess with the paddle or configured straight key. The attempt is
  submitted automatically at the selected length. The two numbers after the
  guess mean exact-position matches / matches at a different position. Both
  are also sent in CW (e.g. "1 2"). Wait until the audio finishes before keying.
- CW Logic RX adds one listening/copy challenge before each guess. Key the
  received character; an incorrect copy repeats the same prompt. Errors raise
  that character's weight in future listening challenges; successful copies
  reduce it. Logical guessing errors never affect the training weights.
- A black single click clears an unfinished guess, or repeats the previous
  CW feedback when the guess is empty. In the copy stage it repeats the prompt.
  At the result screen a black single click starts a new round.
- Black double click opens the usual preferences and returns to the lobby
  (the previous round is discarded, because the Koch alphabet may have changed).
  Black long press exits. Encoder and red button retain speed, volume,
  brightness and scroll-back controls.
- No new NVS writes for puzzles, length or skill weights (session RAM only).
  The Accessibility build excludes the visual modes pending a spoken design.
- This is a prototype, not a released firmware. Update the English/German
  manuals and regenerate the HTML/PDF after on-device testing. TODO:
  persistent optional per-character practice statistics with a versioned blob,
  dedicated preference list and display/straight-key timing verification.

## Validation

From the repository root:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror devdocs/cw-logic/test_logic.cpp -o /tmp/cwlogic-test
/tmp/cwlogic-test
python3 Software/tests/menu_ring/check_menu_ring.py
pio run -d Software/src -e heltec_wifi_lora_32_V2 -e pocketwroom
```

Bench checks before release: both boards, all paddle modes including straight
key, repeated symbols, zero scores, length changes, holding paddles during
feedback, abort during a tone, timeout, preferences mid-round, encoder/scroll
and volume, no transmitter keying, and downgrade to stock firmware.

## LX automatic synchronization (milazajicek/Morserino-LX)

The fork-specific workflow `.github/workflows/lx-sync.yml` checks for the
latest non-prerelease upstream GitHub release every six hours. It merges it into
the fork's default branch in a temporary read-only build job, checks the CW
Logic unit tests and menu rings, then builds the original OLED target and verifies Pocket compatibility. Only
after successful checks and compilation does a separate job obtain write
permissions and fast-forward the branch to the exact tested candidate. Any
merge conflict or build failure stops publication. The release includes the
firmware binary, a SHA-256 checksum and the upstream/source commit IDs.
All automatically generated releases are marked prereleases until bench tested.
The workflow intentionally keeps the fork's workflow files rather than merging
upstream changes to CI automatically; CI updates can be reviewed manually.

Enable GitHub Actions on the fork. The workflow must exist on the default
branch, with repository workflow permissions allowing the publish job to write
contents. Start the initial build with **Actions → LX upstream sync and OLED
build → Run workflow** on the default branch. The scheduled job only builds
when it finds a new upstream stable release or no LX release for the current branch; manual
runs can always build the current source. Public fork schedules can be disabled
after extended inactivity; check Actions periodically. Failure logs are visible
in Actions, with normal GitHub notification preferences.
