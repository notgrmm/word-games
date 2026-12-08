# Mini-Games Assembly (8086 DOS Arcade)

A 16-bit 8086 Assembly (`.MODEL SMALL`, 80×25 text mode) multi-game arcade compatible with **TASM**, **MASM**, and **DOSBox**.

## Project Structure

```
Mini-Games Assembly/
├── arcade/
│   ├── dosasm.jsonc  # VS Code MASM/TASM multi-file build config
│   ├── main.asm      # Entry point, Main Menu, shared helpers, and INCLUDEs
│   ├── hangman.inc   # Game 1: Hangman (HANGMAN_GAME PROC)
│   ├── typing.inc    # Game 2: Typing Byte — PvZ-style typing defense (TYPING_GAME PROC)
│   └── rps.inc       # Game 3: RPS: Minus One / Hana Bbaegi (RPS_GAME PROC)
└── README.md
```

> **Note:** Only assemble `arcade/main.asm`. The `.inc` files are automatically merged at assembly time via `INCLUDE`.

---

## How to Run

### Option 1: Visual Studio Code (`MASM/TASM` Extension by `clcxsrolau`)

1. Open the **`Mini-Games Assembly`** folder in VS Code.
2. Open **`arcade/main.asm`**.
3. Right-click inside the `main.asm` editor and select **Run ASM code**.

> `arcade/dosasm.jsonc` automatically mounts the entire `arcade/` folder as `D:\` (so TASM can find `hangman.inc`, `typing.inc`, and `rps.inc`) and runs `TASM main.asm` → `TLINK main.obj` → `main.exe`.

### Option 2: DOSBox + TASM / MASM

Mount the `arcade` folder in DOSBox, then assemble and run `main.asm`:

```bat
mount c "C:\Users\Administrator\Desktop\Mini-Games Assembly\arcade"
c:
```

**With TASM:**
```bat
tasm main.asm
tlink main.obj
main.exe
```

**With MASM:**
```bat
ml main.asm
main.exe
```
*(Older MASM 5.x: `masm main.asm;` then `link main.obj;` then `main.exe`)*

---

## Games & Controls

### Main Menu
- `1` — Hangman
- `2` — Typing Byte (PvZ Style)
- `3` — RPS: Minus One (Hana Bbaegi)
- `4` or `ESC` — Exit

### 1. Hangman (`hangman.inc`)
- Guess the random computer-science word one letter at a time (`A–Z`, case-insensitive).
- 6 wrong guesses completes the gallows and ends the round.
- Duplicate guesses are ignored.
- Press `ESC` to return to the menu, or `R` at the end of a round to play again.

### 2. Typing Byte (`typing.inc`)
- Defend your 3 Brains `(@)` across 5 horizontal lanes from incoming code zombies.
- **Controls:**
  - `UP` / `DOWN` arrows — Switch active lane (`>>>`)
  - `A–Z` — Attack the zombie in the currently selected lane
  - `ESC` — Return to main menu
- **Zombie Types:**
  - **Normal** `[WORD]` — Moves 1 column every 2 game ticks.
  - **Armored** `{K}[WORD]` — Type the armor letter (`K`) first to break the armor, then type the word.
  - **Fast** `>>[WORD]` — Moves 1 column every game tick (2× speed).

### 3. RPS: Minus One / Hana Bbaegi (`rps.inc`)
- **Phase 1:** Pick signs for your **Left** and **Right** hands (`1` = Rock, `2` = Paper, `3` = Scissors).
- **Phase 2:** Both your hands and the CPU's hands are revealed.
- **Phase 3 (Minus One):** Choose which hand to keep (`L` = Left, `R` = Right); the other hand is pulled back.
- **Phase 4 (Showdown):** Remaining hands battle (`Rock > Scissors > Paper > Rock`). Ties automatically trigger a rematch.
- Press `R` to play another round or `ESC` to return to the main menu.
