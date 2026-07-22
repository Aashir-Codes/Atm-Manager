# Bank CrownLedger — ATM Manager: Logic & Design

A bank-management system written for a **Programming Fundamentals** course,
built with **parallel arrays and free functions** — no structs, classes,
vectors, or STL containers. All data persists in plain text files.

It ships as **two front-ends over one shared logic module**:

| File | What it is |
|------|------------|
| `atm_logic.h` / `atm_logic.cpp` | All account/transaction logic + file I/O (no UI) |
| `AtmManager.cpp` | Console UI (the classic `<====>` screens) |
| `AtmRaylib.cpp` | Raylib GUI (modern banking-app look, mouse + keyboard) |
| `AtmManager_original.cpp` | The original single-file version, kept for reference |

```
                 +------------------+
                 |   atm_logic      |   arrays + file I/O + operations
                 | (h / cpp)        |   atm_login, atm_withdraw, ...
                 +--------+---------+
                          |
            +-------------+--------------+
            |                            |
     AtmManager.cpp                AtmRaylib.cpp
     (console screens)             (Raylib windows/buttons)
```

Both apps read/write the **same** `input.txt`, `trans.txt`, `Admin.txt`, so a
deposit made in the GUI shows up in the console app and vice versa.

## 1. High-level flow (both UIs)

```
   Welcome ──> Customer login (account + PIN, 3 attempts -> lock)
          │        └─> Home: withdraw / deposit / transfer / history /
          │                  change PIN / balance (deactivated = balance only)
          └─> Manager login (admin PIN)
                   └─> open / close / (de)activate / search / list / unlock
```

---

## 2. Data model (parallel arrays)

All account data is kept in **six parallel arrays**, index `i` describing one
account:

| Array         | Meaning                                             |
|---------------|-----------------------------------------------------|
| `account1[i]` | Account number                                      |
| `passk[i]`    | PIN (decrypted, in memory)                          |
| `balance[i]`  | Current balance                                     |
| `status[i]`   | `A`=Active, `D`=Deactivated, `C`=Closed, `L`=Locked |
| `failed_A[i]` | Failed login attempts (reserved)                    |
| `locked[i]`   | Lock flag (reserved)                                |

`n_a` holds the **number of loaded accounts** (also the index of the first free
slot). Capacity is `2000`.

Transactions use a **second set of parallel arrays** (capacity `1000`):

| Array         | Meaning                                              |
|---------------|------------------------------------------------------|
| `account[i]`  | The account this transaction belongs to              |
| `t_t[i]`      | Type: `1`=Withdraw, `2`=Deposit, `3`=TransferOut, `4`=TransferIn |
| `account2[i]` | The other party (self for withdraw/deposit)          |
| `amount[i]`   | Transaction amount                                   |

`t_l` holds the number of loaded transactions.

---

## 3. Account status lifecycle

```
        (new account)
             |
             v
           [D] Deactivated  <---- manager can toggle ---->  [A] Active
             |                                                 |
             |  (customer enters 3 wrong PINs)                 |
             +----------------------> [L] Locked <------------+
                                        |
                          (manager "Unlock" restores L -> A)
             manager "Close" from any state ----> [C] Closed (terminal)
```

- New accounts are created **Deactivated (`D`)**; a manager activates them.
- Three wrong PINs at login lock the account (`L`). Only a manager can unlock it.
- Closed (`C`) accounts cannot log in and are skipped by transfers.

---

## 4. File formats (persistent storage)

### `input.txt` — accounts (one line per account)
```
account | encrypted_pin | balance | status | failed_attempts | locked |
```
Example: `10002|3211|313002|A|0|0|`

Fields are separated by `|`. **The PIN is stored encrypted** (see §5).

### `trans.txt` — transaction log (appended, one line per transaction)
```
account | type | other_account | amount |
```
Example: `10001|3|10002|100000|`  (account 10001 transferred out to 10002)

### `Admin.txt` — a single encrypted admin PIN
```
3211
```

**Loading:** `file_to_array()` reads `input.txt` into the account arrays and
sets `n_a` to the first empty slot. `gettxt()` reads `trans.txt` into the
transaction arrays and counts `t_l`.

**Saving:** `append_in_array()` rewrites the whole `input.txt` from the account
arrays. Each banking operation appends a line to `trans.txt`.

---

## 5. PIN encryption

A deliberately simple, reversible scheme (course-appropriate):

```
encrypt_pin(p) = p - 1111     // used when writing to disk
decrypt_pin(p) = p + 1111     // used when reading from disk
```

PINs live **decrypted in memory** and **encrypted on disk**. The transform is
symmetric, so `decrypt(encrypt(p)) == p` for any value (including PINs whose
encrypted form is negative, e.g. PIN `1000 -> -111`).

> Note: because PINs are stored as integers, a leading zero collapses
> (`0012` behaves as `12`). This is consistent throughout, so login still works.

---

## 6. Masked PIN entry

`pin_masked()` reads exactly 4 digits, echoing `*` for each. It uses a
**cross-platform `get_char()`** helper that reads a single keypress without
echoing it:

- **Windows:** `_getch()` from `<conio.h>`.
- **Linux/macOS:** temporarily switches the terminal to raw mode via `termios`
  (disable canonical mode + echo), reads one character, then restores.

`clear_screen()` similarly maps to `system("cls")` on Windows and
`system("clear")` elsewhere. This keeps the on-screen ATM look identical on
every platform.

---

## 7. Core operations

- **Login (`login`)** — look up the account (`linear_search`), reject
  Closed/Locked accounts, then allow up to 3 PIN attempts. On failure the
  caller marks the account `L`.
- **Withdraw** — re-prompts until the amount fits the balance, updates the
  balance, saves, and logs a type-`1` transaction.
- **Deposit** — rejects negative amounts, updates the balance, saves, and logs
  a type-`2` transaction.
- **Transfer** — validates the recipient (must exist, not be the sender, not be
  Closed), moves the money, and logs **two** transactions: type-`3` (out) for
  the sender and type-`4` (in) for the recipient.
- **Change PIN** — verifies the old PIN, then requires a different new PIN.
- **Mini-statement** — reloads transactions and prints up to *k* entries that
  belong to the current account.
- **Manager tools** — open, close, activate/deactivate, search, display-all,
  and unlock accounts.

---

## 8. Bugs fixed in this version

The original (`AtmManager_original.cpp`) had 18 defects. `AtmManager.cpp` fixes
them all while preserving the presentation and file formats. Highlights:

**Critical (crashes / memory / data corruption):**
1. `newaccount()` read `account1[-1]` when the database was empty.
2. `login()` fell through to `status[-1]` after "no such account".
3. `transfer()` passed the wrong index into its recursive retry and fell through.
4. `deposit()` re-applied a negative amount (missing `return`).
5. `newaccount()` created a garbage account on invalid input (missing `return`).
6. `close()` fell through after "not found" and could close account #0.
7. `deactivate()` fell through after "not found" / "already closed".
8. `manager()` re-showed the menu without re-authenticating after a wrong PIN.
9. `getindex()` had no `return` when the array was full (removed; it was dead).

**Logic errors:**
10. `close()` / `deactivate()` printed "already exist" when an account was *not* found.
11. `load_transactions()` used `while (fin.eof())` (never ran) — removed as dead code.
12. Main menu exited after a single session instead of looping until **Exit**.
13. "Unlock All" reactivated **Closed** accounts — now only unlocks `L`.
14. `gettxt()` never reset `t_l`, so the count grew on each mini-statement view.
19. `linear_search()` scanned all 2000 slots instead of the real accounts, so
    empty slots matched account number `0` — a "phantom" account with PIN
    `1111` (decrypt of 0) that could log in or silently receive transfers.
    Now `0` is never treated as a valid account number.

**Cosmetic / cleanup:** transfer prompt wording, dead globals, dead `break`,
etc.

**Portability:** replaced Windows-only `<conio.h>`, `_getch()`, and
`system("cls")` with the cross-platform helpers described in §6, so the program
now compiles and runs on Linux as well as Windows.

---

## 9. Build & run

```sh
# Linux (quick)
./build.sh          # builds both apps
./build.sh run      # build + run the GUI

# Cross-platform (CMake; fetches raylib automatically if not installed)
cmake -B build
cmake --build build
```

Manual build:
```sh
g++ -std=c++17 AtmManager.cpp atm_logic.cpp -o AtmManager
g++ -std=c++17 AtmRaylib.cpp atm_logic.cpp -o AtmRaylib \
    -lraylib -lm -lpthread -ldl -lrt -lX11
```

Requires `input.txt`, `trans.txt`, and `Admin.txt` in the working directory
(the CMake build copies them, plus `assets/`, next to the binaries).

## 10. Raylib UI notes

- **Screens** (`enum Screen`): Welcome → Login/AdminLogin → Home/Manager →
  Withdraw-Deposit / Transfer / History / ChangePIN / OpenAccount /
  AccountList / AccountAction. One `switch` in the main loop draws the active
  screen — same idea as the console menus, one case per screen.
- **Widgets**: two tiny helpers — `Button()` (rounded rect + hover + click)
  and `Field()` (click-to-focus text box; PIN fields render `*`). Typing is
  digits-only via `TypeInto()`; **Tab** switches fields, **Enter** confirms,
  **Esc** goes back.
- **Session state**: `sessionIndex` (logged-in account), `isManager`,
  `pinAttempts` (3 wrong PINs on the login screen locks the account, exactly
  like the console). A colored banner under the header shows
  success/warning/error messages for 3 seconds.
- The GUI calls the **same `atm_*` functions** as the console — no logic is
  duplicated, so both stay consistent by construction.
