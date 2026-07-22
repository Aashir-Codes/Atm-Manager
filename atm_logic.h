#ifndef ATM_LOGIC_H
#define ATM_LOGIC_H

// <================ Bank CrownLedger — shared logic ================>
// Data model + file persistence + banking operations, shared by the
// console app (AtmManager.cpp) and the Raylib app (AtmRaylib.cpp).
// Programming Fundamentals style: parallel arrays + free functions only.

const long long CAPACITY = 2000;   // max accounts
const long long T_CAP    = 1000;   // max transactions

// <---- account arrays (parallel, index = one account) ---->
extern long long g_account[CAPACITY];
extern long long g_pin[CAPACITY];
extern long long g_balance[CAPACITY];
extern char      g_status[CAPACITY];   // A=Active D=Deactivated C=Closed L=Locked
extern long long g_failed[CAPACITY];
extern long long g_locked[CAPACITY];
extern long long g_na;                 // number of accounts loaded

// <---- transaction arrays (parallel, index = one transaction) ---->
// types: 1=Withdraw 2=Deposit 3=TransferOut 4=TransferIn
extern long long g_tAccount[T_CAP];
extern long long g_tType[T_CAP];
extern long long g_tOther[T_CAP];
extern long long g_tAmount[T_CAP];
extern long long g_tl;                 // number of transactions loaded

// <---- pin encryption (same scheme as always: +/- 1111) ---->
long long encrypt_pin(long long pin);
long long decrypt_pin(long long pin);

// <---- persistence (formats identical to the original files) ---->
bool load_accounts();                  // input.txt  -> arrays, sets g_na
bool save_accounts();                  // arrays     -> input.txt
bool load_transactions();              // trans.txt  -> arrays, sets g_tl
bool log_transaction(long long acc, long long type,
                     long long other, long long amount);  // append to trans.txt
long long load_admin_pin();            // Admin.txt  -> decrypted pin (-1 on error)

// <---- lookups ---->
long long find_account(long long accountNo);   // index or -1 (0 never matches)

// Result codes shared by all operations
enum AtmResult {
    ATM_OK = 0,
    ATM_ERR_NOT_FOUND,      // no such account
    ATM_ERR_CLOSED,         // account is closed
    ATM_ERR_LOCKED,         // account is locked
    ATM_ERR_WRONG_PIN,      // bad pin
    ATM_ERR_AMOUNT,         // invalid amount (negative / exceeds balance)
    ATM_ERR_SELF,           // transfer to own account
    ATM_ERR_SAME_PIN,       // new pin equals old pin
    ATM_ERR_FULL            // account/transaction capacity reached
};

// <---- operations (pure logic: no cin/cout, UI-agnostic) ---->
// login: checks status then pin; on wrong pin increments the caller's
// attempt counter; caller locks after 3 (lock_account).
AtmResult atm_login(long long accountNo, long long pin, long long& indexOut);
void      lock_account(long long index);                    // sets 'L' + saves

AtmResult atm_withdraw(long long index, long long amount);
AtmResult atm_deposit (long long index, long long amount);
AtmResult atm_transfer(long long fromIndex, long long toAccountNo, long long amount);
AtmResult atm_change_pin(long long index, long long oldPin, long long newPin);

// manager operations
AtmResult atm_open_account(long long pin, long long initialDeposit,
                           long long& newAccountNoOut);     // status starts 'D'
AtmResult atm_close_account(long long accountNo);
AtmResult atm_toggle_active(long long accountNo, char& newStatusOut); // A<->D, L->A
void      atm_unlock_all();                                 // every 'L' -> 'A'

// mini statement: fills outIdx with up to k transaction indexes (newest last)
// belonging to accountNo; returns how many were found.
long long atm_mini_statement(long long accountNo, long long k, long long outIdx[]);

#endif
