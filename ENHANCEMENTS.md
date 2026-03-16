# Biquadris Enhancements Guide

This document describes the enhancements implemented in Biquadris and how to demo each one.

---

## Running With and Without Enhancements

| Mode | Command | Description |
|------|---------|-------------|
| **Standard Mode** | `./biquadris` | All base features + in-game enhancements (renaming, macros, multiple effects) |
| **Enhanced Mode** | `./biquadris -enhanced` | Adds block expiry feature (blocks disappear after 10 drops) |

### Standard Mode (Default)
```bash
./biquadris -text -startlevel 0
```
Includes:
- ✅ Command Renaming
- ✅ Macros
- ✅ Multiple Effects (Pipeline Pattern)
- ❌ Block Expiry (disabled)

### Enhanced Mode
```bash
./biquadris -text -enhanced -startlevel 0
```
Includes:
- ✅ Command Renaming
- ✅ Macros
- ✅ Multiple Effects (Pipeline Pattern)
- ✅ Block Expiry (blocks vanish after 10 drops)

---

## Enhancement 1: Command Renaming

**Design Pattern:** Command Pattern with aliasing

**Description:** Players can rename any command to a custom alias.

### How to Demo

```bash
./biquadris -text -startlevel 0
```

In-game commands:
```
rename drop d
d                    # Now 'd' works as 'drop'
d
d

rename left l
rename right r
l l l d              # Move left 3 times, then drop
```

### Implementation
- `CommandBinding::rename()` and `CommandBinding::addAlias()` in `command-impl.cc`
- Prefix matching allows shortcuts (e.g., `lef` matches `left`)

---

## Enhancement 2: Macros

**Design Pattern:** Command Pattern with macro expansion

**Description:** Define custom commands that expand to multiple actions.

### How to Demo

```bash
./biquadris -text -startlevel 0
```

In-game commands:
```
macro qd 3left drop           # Define 'qd' = move left 3 times, then drop
qd                            # Executes: left left left drop
qd
qd

macro spinright clockwise clockwise clockwise clockwise
spinright                     # Rotates block 4 times (full rotation)

macro setup left left clockwise drop
setup                         # Complex move in one command
```

### Implementation
- `MacroLibrary::addMacro()` and `MacroLibrary::expand()` in `command-impl.cc`
- Macros are expanded before command execution

---

## Enhancement 3: Multiple Effects Applied Simultaneously

**Design Pattern:** Pipeline/Composite Pattern

**Description:** Multiple status effects can be active at the same time and compose cleanly.

### How to Demo

```bash
./biquadris -text -startlevel 0 -scriptfile1 test_seq1.txt -scriptfile2 test_seq2.txt
```

Setup to clear 2+ lines (triggers special action):
```
I
drop
drop
I
4right drop
drop
I
drop
drop
I
4right drop
drop
I
cw 8right drop
drop
I
cw 9right drop
drop
I
cw 10right drop        # Clears 2 lines!
```

When prompted "Select a special action":
```
heavy                  # Apply heavy effect to opponent
```

Or:
```
blind                  # Apply blind effect (hides center of opponent's board)
```

Or:
```
force S                # Force opponent's block to become S-block
```

### Implementation
- `EffectPipeline` class holds a `vector<unique_ptr<StatusEffect>>`
- `EffectPipeline::onMove()` iterates through ALL effects and sums their values
- Effects are additive - no if/else branches needed

```cpp
int EffectPipeline::onMove(Board &board) {
  int extra = 0;
  for (auto &e : effects_) {
    extra += e->onMove(board);  // Each effect contributes
  }
  return extra;
}
```

---

## Enhancement 4: Block Expiry (Requires -enhanced flag)

**Design Pattern:** Strategy Pattern with lifecycle tracking

**Description:** In enhanced mode, blocks automatically disappear after 10 more blocks are placed.

### How to Demo

```bash
./biquadris -text -enhanced -startlevel 0
```

You will see:
```
Enhanced mode: Blocks will disappear after 10 drops!
```

Then play normally:
```
drop
drop
drop
drop
drop
drop        # Keep dropping...
drop
drop        # Watch blocks vanish from the bottom as you play
```

### What to Look For
- After ~10 drops, the earliest placed blocks start disappearing
- The bottom row will become empty as old blocks expire
- This creates gaps in your stack!

### Implementation
- `LifecycleTag.expiryCounter` stores the expiry countdown
- `BlockLifecycleTracker::recordSpawn()` tracks blocks with expiry
- `BlockLifecycleTracker::onAnotherDrop()` decrements all counters
- `BlockLifecycleTracker::expiredBlocks()` returns IDs of blocks to remove
- `Board::removeBlocks()` clears the expired cells

---

## Enhancement 5: Additional Levels with Minimum Recompilation

**Design Pattern:** Strategy Pattern

**Description:** New levels can be added by creating a new class inheriting from `LevelProfile`.

### How to Demo

```bash
./biquadris -text -startlevel 0    # Level 0: Blocks from sequence file
./biquadris -text -startlevel 1    # Level 1: Random, fewer S/Z blocks
./biquadris -text -startlevel 2    # Level 2: Equal probability
./biquadris -text -startlevel 3    # Level 3: Heavy (blocks drop on move), more S/Z
./biquadris -text -startlevel 4    # Level 4: Heavy + drops star every 5 non-clears
```

In-game level changes:
```
levelup                # Increase difficulty
leveldown              # Decrease difficulty
```

### Implementation
- Abstract base class `LevelProfile` with virtual methods
- Concrete classes: `Level0Profile`, `Level1Profile`, `Level2Profile`, `Level3Profile`, `Level4Profile`
- Factory function `makeLevel(int level, int seed)` creates the appropriate profile

---

## Quick Demo Script

For a comprehensive demo, run:

```bash
./biquadris -text -enhanced -startlevel 0
```

Then enter these commands:
```
# Demo renaming
rename drop d

# Demo macro
macro fast 3left d

# Use renamed command
d
d

# Use macro
fast
fast
fast
fast
fast
fast

# Watch blocks disappear after 10 drops!
# The bottom blocks will vanish as new ones are placed
```

---

## Summary Table

| Enhancement | Always Available | Requires Flag | In-Game Command |
|-------------|------------------|---------------|-----------------|
| Command Renaming | ✅ Yes | - | `rename <old> <new>` |
| Macros | ✅ Yes | - | `macro <name> <cmd1> <cmd2>...` |
| Multiple Effects | ✅ Yes | - | `blind`, `heavy`, `force <type>` |
| Block Expiry | ❌ No | `-enhanced` | (automatic) |
| Level Strategy | ✅ Yes | - | `-startlevel N`, `levelup`, `leveldown` |

---

## Full Command Reference

```bash
# Standard mode
./biquadris [-text] [-seed N] [-startlevel N] [-scriptfile1 F] [-scriptfile2 F]

# Enhanced mode (with block expiry)
./biquadris -enhanced [-text] [-seed N] [-startlevel N] [-scriptfile1 F] [-scriptfile2 F]
```

| Flag | Description |
|------|-------------|
| `-text` | Text-only mode (no graphics) |
| `-enhanced` | Enable block expiry feature (blocks disappear after 10 drops) |
| `-seed N` | Set random seed |
| `-startlevel N` | Start at level N (0-4) |
| `-scriptfile1 F` | Block sequence file for player 1 |
| `-scriptfile2 F` | Block sequence file for player 2 |

