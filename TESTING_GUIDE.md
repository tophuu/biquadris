# Biquadris Testing Guide

This document describes **how to systematically test special actions and enhancements** in Biquadris so they can be repeated in the future.

All commands below assume you run them from the project root:

```bash
cd /Users/toph/Documents/biquadris
```

---

## 1. Build and Run Modes

### 1.1 Build (using Makefile)

```bash
make
```

If this succeeds, the `biquadris` binary will be created in the project root.

### 1.2 Run Modes

- **Standard mode (no expiry):**
  ```bash
  ./biquadris -text -startlevel 0
  ```

- **Enhanced mode (block expiry after 10 drops):**
  ```bash
  ./biquadris -text -enhanced -startlevel 0
  ```

---

## 2. Testing Special Actions (blind / heavy / force)

Special actions are only available when a player clears **2 or more lines with a single drop**. After that, the game prompts:

> Select a special action (blind/heavy/force) before continuing.

Because setting up a 2-line clear by hand is tedious, we rely on **block override commands** (`I`, `J`, etc.) and multipliers to place blocks precisely.

### 2.1 General Strategy to Trigger a Special Action

To trigger any special action, you must engineer a move where one hard drop clears **at least 2 lines**. During development we used combinations of `I` blocks and horizontal placements to fill two complete rows.

A concrete sequence will depend on the current random or scripted blocks. The key regression check is:

1. Play until you clear 2+ lines with one `drop`.
2. Confirm the game prints:
   ```
   Select a special action (blind/heavy/force) before continuing.
   ```
3. Confirm that **only** `blind`, `heavy`, or `force <type>` are accepted until one of them is chosen.

Once you get the prompt, you can test each effect independently as below.

### 2.2 Testing `blind`

1. Trigger a special action (see 2.1) so that the prompt appears.
2. Enter:
   ```
   blind
   ```
3. **Expected behaviour:**
   - On the opponent's board (right side), a central region (rows 3–12, columns 2–8) is rendered with `?` characters regardless of actual contents.
   - In text mode you will see `?` replacing normal block characters in that band.
   - The effect lasts until the opponent completes a `drop`.
4. Have the opponent perform a `drop` and verify that the `?` region disappears and the real board state is shown again.

### 2.3 Testing `heavy`

1. Trigger a special action and at the prompt enter:
   ```
   heavy
   ```
2. Immediately control the opponent’s turn and issue a few movement commands, for example:
   ```
   left
   right
   down
   ```
3. **Expected behaviour:**
   - After each movement (`left`, `right`, or `down`), the current block automatically soft-drops by an additional 2 rows.
   - If the extra gravity causes a collision with existing blocks or the bottom, the block locks in place (equivalent to a forced drop).
4. After the opponent explicitly performs a `drop`, the heavy effect should end; subsequent moves should no longer cause extra auto-drop.

### 2.4 Testing `force`

1. Trigger a special action and at the prompt enter, for example:
   ```
   force S
   ```
2. **Expected behaviour:**
   - The opponent's **current active block** is immediately replaced by an `S`-block.
   - The `Next:` preview should not change (only the active block is overridden).
3. Repeat with other types to verify parsing and behaviour:
   ```
   force I
   force T
   force O
   ```
   For each, confirm that the active block shape matches the requested type.

---

## 3. Testing Enhancements

### 3.1 Command Renaming

1. Run in standard mode:
   ```bash
   ./biquadris -text -startlevel 0
   ```
2. In-game, run:
   ```
   rename drop d
   d
   d
   ```
3. **Expected behaviour:**
   - `d` acts exactly like `drop`.
4. Test that multipliers still work with the renamed command:
   ```
   3left d
   ```
   - The block should move three columns left and then hard-drop.

### 3.2 Macros

1. In the same session (or a new one), define a macro:
   ```
   macro qd 3left drop
   ```
2. Call the macro multiple times:
   ```
   qd
   qd
   ```
3. **Expected behaviour:**
   - Each `qd` executes `left`, `left`, `left`, then `drop`, placing blocks consistently on the left side.
4. Optional: Test a rotation macro:
   ```
   macro spinright clockwise clockwise clockwise clockwise
   spinright
   ```
   - The block should end up in its original orientation after a full rotation cycle.

### 3.3 Multiple Effects Pipeline

**Structural check:** The `EffectPipeline` sums contributions from all active effects on every movement and cleans them up on drop/turn boundaries.

Since the current concrete effects (`blind`, `heavy`) are short-lived, a practical regression check is:

1. Trigger a special action and choose `heavy`.
2. While `heavy` is active, verify moves cause extra gravity as in 2.3.
3. Inspect code (or rely on prior tests) to know that if additional long-lived effects were added, they would stack via:
   - `EffectPipeline::onMove()` adding all `onMove` contributions.
   - `EffectPipeline::isBlind()` returning true if **any** effect reports blindness.

*(This ensures future effects can be tested with the same pipeline logic.)*

### 3.4 Block Expiry (Enhanced Mode)

1. Run in enhanced mode:
   ```bash
   ./biquadris -text -enhanced -startlevel 0
   ```
2. Confirm the startup message:
   ```
   Enhanced mode: Blocks will disappear after 10 drops!
   ```
3. Repeatedly drop blocks without clearing lines, for example:
   ```
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   drop
   ```
4. **Expected behaviour:**
   - After roughly 10 drops, some of the earliest placed blocks begin to disappear from the bottom of the board.
   - You will observe holes forming where expired blocks were removed.
5. Internally, this exercises:
   - `LifecycleTag.expiryCounter` being initialized from `LevelProfile::expiryFor()`.
   - `BlockLifecycleTracker::onAnotherDrop()` decrementing counters on each `Player::drop()`.
   - `BlockLifecycleTracker::expiredBlocks()` returning IDs of expired blocks.
   - `Board::removeBlocks()` actually clearing those cells.

### 3.5 Level Behaviour (0–4)

1. Run separate sessions for each level:
   ```bash
   ./biquadris -text -startlevel 0
   ./biquadris -text -startlevel 1
   ./biquadris -text -startlevel 2
   ./biquadris -text -startlevel 3
   ./biquadris -text -startlevel 4
   ```
2. For each, qualitatively check:
   - **Level 0:** Deterministic sequence-based blocks (if sequence files present).
   - **Level 1:** Random blocks with S/Z rarer than others.
   - **Level 2:** Uniform random distribution.
   - **Level 3:** Same as Level 2 but with built-in heavy behaviour (extra gravity every move).
   - **Level 4:** Like Level 3 but occasionally drops a `Star` block after several non-clearing moves.
3. Additionally, in any session, test runtime level change:
   ```
   levelup
   leveldown
   ```
   - Confirm that block distribution and gravity behaviour change consistently with the new level.

---

## 4. Quick Regression Script (Optional)

For a fast, semi-automated sanity check after refactors:

```bash
cd /Users/toph/Documents/biquadris
make

# 1) Standard mode: renaming + macro
./biquadris -text -startlevel 0 << 'EOF'
rename drop d
macro fast 3left d
d
fast
fast
EOF

# 2) Enhanced mode: expiry behaviour
./biquadris -text -enhanced -startlevel 0 << 'EOF'
drop
drop
drop
drop
drop
drop
drop
drop
drop
drop
EOF
```

Then manually inspect the output to verify:
- Renamed commands and macros work.
- In enhanced mode, older blocks begin disappearing after about 10 drops.
- Special actions still behave correctly when triggered interactively (see Section 2).
