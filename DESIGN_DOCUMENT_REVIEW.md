# Biquadris Design Document Review

This document contains suggested changes and additions for the Final Design Document.

---

## 🔴 Issues to Fix

### 1. Missing `-enhanced` CLI Flag

**Location:** Enhancement Question 1 section

**Problem:** The block expiry infrastructure is described but there's no mention of how to actually enable it.

**Fix:** Add the following after the implementation description:

```markdown
**How to Enable:** Run with the `-enhanced` flag:

```bash
./biquadris -enhanced -text -startlevel 0
```

This enables block expiry after 10 drops. You will see:
```
Enhanced mode: Blocks will disappear after 10 drops!
```
```

---

### 2. Empty UML Section

**Location:** Design Decisions section

**Problem:** The line says "Updated UML:" but has no content - appears to be a placeholder.

**Fix:** Either:
- Add the actual UML diagram image/link
- Remove the placeholder entirely

---

### 3. Incorrect File References

**Location:** Enhancement 3 (Multiple Effects) demo section

**Problem:** References `test_seq1.txt` and `test_seq2.txt` which don't exist.

**Fix:** Change to:
```bash
./biquadris -text -startlevel 0 -scriptfile1 sequence1.txt -scriptfile2 sequence2.txt
```

Or remove the scriptfile flags entirely since `sequence1.txt` and `sequence2.txt` are the defaults for level 0.

---

### 4. Missing Command Line Options Section

**Problem:** No comprehensive list of CLI flags.

**Fix:** Add this section after the Overview:

```markdown
## Command Line Options

| Flag | Description |
|------|-------------|
| `-text` | Text-only mode (no graphics window) |
| `-enhanced` | Enable block expiry feature (blocks disappear after 10 drops) |
| `-seed N` | Set random number seed |
| `-startlevel N` | Start at level N (0-4) |
| `-scriptfile1 F` | Block sequence file for player 1 |
| `-scriptfile2 F` | Block sequence file for player 2 |

### Example Usage

```bash
# Standard text mode
./biquadris -text -startlevel 0

# Enhanced mode with block expiry
./biquadris -enhanced -text -startlevel 2 -seed 42

# With custom sequence files
./biquadris -text -scriptfile1 myblocks.txt -scriptfile2 otherblocks.txt
```
```

---

### 5. Block Expiry Value Not Specified

**Location:** Enhancement Question 1 section

**Problem:** Says "blocks can expire after N drops" but doesn't specify the actual value.

**Fix:** Change to:
> "In enhanced mode, blocks expire after **10 drops**."

---

## 🟡 Suggested Additions

### 6. Add Built-in Aliases Section

**Location:** After the Command Pattern description

**Add:**
```markdown
**Built-in Aliases:**
The following aliases are pre-registered:
- `cw` → `clockwise`
- `ccw` → `counterclockwise`

These work in addition to prefix matching (e.g., `lef` → `left`).
```

---

### 7. Missing `sequence` Command

**Location:** Command system description

**Add:** Document the `sequence <filename>` command that executes commands from a file:
```markdown
The `sequence` command allows running commands from a file:
```
sequence commands.txt
```
Each line in the file is processed as if typed interactively.
```

---

### 8. Add In-Game Commands Reference

**Location:** New section after Design Decisions or in an Appendix

**Add:**
```markdown
## In-Game Commands Reference

### Movement Commands
| Command | Multiplier | Description |
|---------|:----------:|-------------|
| `left` | ✅ | Move block left |
| `right` | ✅ | Move block right |
| `down` | ✅ | Move block down |
| `clockwise` / `cw` | ✅ | Rotate clockwise |
| `counterclockwise` / `ccw` | ✅ | Rotate counter-clockwise |
| `drop` | ✅ | Hard drop block |

### Level Commands
| Command | Multiplier | Description |
|---------|:----------:|-------------|
| `levelup` | ✅ | Increase level |
| `leveldown` | ✅ | Decrease level |

### Game Commands
| Command | Description |
|---------|-------------|
| `restart` | Restart the game |
| `hint` | Show placement hint (not fully implemented) |

### Meta Commands
| Command | Arguments | Description |
|---------|-----------|-------------|
| `rename` | `<old> <new>` | Create command alias |
| `macro` | `<name> <cmd1> <cmd2>...` | Define a macro |
| `norandom` | `<file>` | Use block sequence from file |
| `random` | - | Resume random block generation |
| `sequence` | `<file>` | Execute commands from file |

### Block Override Commands
| Command | Description |
|---------|-------------|
| `I`, `J`, `L`, `O`, `S`, `Z`, `T` | Force next block to be this type |

### Special Action Commands (only after clearing 2+ lines)
| Command | Description |
|---------|-------------|
| `blind` | Obscure center of opponent's board |
| `heavy` | Opponent's blocks drop 2 extra rows per move |
| `force <type>` | Change opponent's current block to specified type |
```

---

### 9. macOS/XQuartz Note

**Location:** Graceful Graphics Fallback section

**Add:**
```markdown
**Note for macOS users:** 
XQuartz must be installed and running for graphics mode to work.
- Install from https://www.xquartz.org/
- Restart your machine after installation
- Ensure XQuartz is running before launching Biquadris with graphics

If XQuartz is not available, the game will automatically fall back to text-only mode with the message:
```
X11 display unavailable; continuing in text mode only.
```
```

---

### 10. Expand Special Actions Section

**Location:** Could be a new subsection or expanded in the Effects section

**Add:**
```markdown
## Special Actions System

Special actions are triggered when a player clears **2 or more lines** with a single drop.

### When Triggered
- The game pauses and prompts: "Select a special action (blind/heavy/force) before continuing."
- The player MUST choose an action before any other command will be accepted
- The chosen effect is applied to the opponent

### Available Actions

| Action | Effect | Duration |
|--------|--------|----------|
| `blind` | Hides rows 3-12, columns 2-8 of opponent's board with `?` characters | Until opponent's next drop |
| `heavy` | Opponent's block drops 2 extra rows after each move | Until opponent's next drop |
| `force <type>` | Replaces opponent's current block with specified type (I/J/L/O/S/Z/T) | Immediate |

### Implementation
Effects are managed by `EffectPipeline`, which allows multiple effects to stack additively.
```

---

## 🟢 Minor Suggestions

### 11. Typo Fix

**Location:** Final Questions, Question 2

**Problem:** "maknig sure everyone knows"

**Fix:** "making sure everyone knows"

---

### 12. Add Demo Examples to Enhancements Section

**Location:** End of Enhancements section

**Add:**
```markdown
## Quick Demo Guide

### Demo All Enhancements
```bash
./biquadris -text -enhanced -startlevel 0
```

Then enter these commands:
```
# Test command renaming
rename drop d
d
d

# Test macros  
macro fast 3left d
fast
fast
fast
fast
fast

# Watch blocks disappear after 10 drops!
# The earliest placed blocks will vanish as new ones are added
```

### Demo Special Actions
To trigger a special action, you need to clear 2+ lines at once. This requires careful block placement to fill two complete rows simultaneously.
```

---

### 13. Add `player` Module to Cohesion Table

**Location:** Cohesion Analysis table

**Add row:**
```markdown
| `player` | Sequential | Aggregates per-player state (board, queue, effects, level, score) |
```

---

## Summary

| Category | Count | Priority |
|----------|-------|----------|
| 🔴 Issues to Fix | 5 | High - these are errors or missing critical info |
| 🟡 Suggested Additions | 5 | Medium - would improve completeness |
| 🟢 Minor Suggestions | 3 | Low - polish items |

### Most Critical Fixes

1. **Document the `-enhanced` flag** - Without this, readers cannot demo the block expiry feature
2. **Fix the empty UML placeholder** - Looks incomplete
3. **Add Command Line Options section** - Essential for running the game

---

## Checklist

- [ ] Add `-enhanced` flag documentation to Enhancement Question 1
- [ ] Fix or remove empty UML section
- [ ] Change `test_seq1.txt` → `sequence1.txt` references
- [ ] Add Command Line Options section
- [ ] Specify block expiry is 10 drops
- [ ] Add built-in aliases (`cw`, `ccw`)
- [ ] Document `sequence` command
- [ ] Add In-Game Commands Reference table
- [ ] Add macOS/XQuartz note
- [ ] Expand Special Actions documentation
- [ ] Fix "maknig" typo
- [ ] Add demo examples
- [ ] Add `player` module to cohesion table

