#include "atm_logic.h"
#include <fstream>
using namespace std;

// <---- global state ---->
long long g_account[CAPACITY] = {};
long long g_pin[CAPACITY] = {};
long long g_balance[CAPACITY] = {};
char      g_status[CAPACITY] = {};
long long g_failed[CAPACITY] = {};
long long g_locked[CAPACITY] = {};
long long g_na = 0;

long long g_tAccount[T_CAP] = {};
long long g_tType[T_CAP] = {};
long long g_tOther[T_CAP] = {};
long long g_tAmount[T_CAP] = {};
long long g_tl = 0;

// <---- pin encryption ---->
long long encrypt_pin(long long pin) { return pin - 1111; }
long long decrypt_pin(long long pin) { return pin + 1111; }

// <---- persistence ---->
// input.txt line: account|encrypted_pin|balance|status|failed|locked|
bool load_accounts() {
	ifstream fin("input.txt");
	if (!fin) { g_na = 0; return false; }
	char ch = 0;
	long long count = 0;
	g_na = 0;
	for (long long i = 0; i < CAPACITY; i++) {
		long long p = 0;
		g_account[i] = 0; g_pin[i] = 0; g_balance[i] = 0;
		g_status[i] = 0; g_failed[i] = 0; g_locked[i] = 0;
		fin >> g_account[i]; fin >> ch;
		fin >> p;            fin >> ch;
		g_pin[i] = decrypt_pin(p);
		fin >> g_balance[i]; fin >> ch;
		fin >> g_status[i];  fin >> ch;
		fin >> g_failed[i];  fin >> ch;
		fin >> g_locked[i];  fin >> ch;
		if (g_account[i] == 0) {
			count++;
			if (count == 1) g_na = i;
		}
	}
	if (count == 0) g_na = CAPACITY;   // file completely full
	return true;
}

bool save_accounts() {
	ofstream fout("input.txt");
	if (!fout) return false;
	for (long long i = 0; i < g_na; i++) {
		fout << g_account[i] << "|" << encrypt_pin(g_pin[i]) << "|"
		     << g_balance[i] << "|" << g_status[i] << "|"
		     << g_failed[i] << "|" << g_locked[i] << "|" << endl;
	}
	return true;
}

// trans.txt line: account|type|other|amount|
bool load_transactions() {
	ifstream fin("trans.txt");
	if (!fin) { g_tl = 0; return false; }
	char ch = 0;
	g_tl = 0;
	for (long long i = 0; i < T_CAP; i++) {
		g_tAccount[i] = 0; g_tType[i] = 0; g_tOther[i] = 0; g_tAmount[i] = 0;
		fin >> g_tAccount[i]; fin >> ch;
		fin >> g_tType[i];    fin >> ch;
		fin >> g_tOther[i];   fin >> ch;
		fin >> g_tAmount[i];  fin >> ch;
		if (g_tAccount[i] != 0) g_tl++;
	}
	return true;
}

bool log_transaction(long long acc, long long type, long long other, long long amount) {
	ofstream fout("trans.txt", ios::app);
	if (!fout) return false;
	fout << acc << "|" << type << "|" << other << "|" << amount << "|" << '\n';
	g_tl++;
	return true;
}

long long load_admin_pin() {
	ifstream rdr("Admin.txt");
	if (!rdr) return -1;
	long long p = 0;
	rdr >> p;
	return decrypt_pin(p);
}

// <---- lookups ---->
long long find_account(long long accountNo) {
	if (accountNo == 0) return -1;   // empty slots hold 0 — no phantom account
	for (long long i = 0; i < g_na; i++) {
		if (g_account[i] == accountNo) return i;
	}
	return -1;
}

// <---- operations ---->
AtmResult atm_login(long long accountNo, long long pin, long long& indexOut) {
	long long index = find_account(accountNo);
	indexOut = index;
	if (index == -1)            return ATM_ERR_NOT_FOUND;
	if (g_status[index] == 'C') return ATM_ERR_CLOSED;
	if (g_status[index] == 'L') return ATM_ERR_LOCKED;
	if (g_pin[index] != pin)    return ATM_ERR_WRONG_PIN;
	return ATM_OK;
}

void lock_account(long long index) {
	if (index < 0 || index >= g_na) return;
	g_status[index] = 'L';
	save_accounts();
}

AtmResult atm_withdraw(long long index, long long amount) {
	if (index < 0 || index >= g_na) return ATM_ERR_NOT_FOUND;
	if (amount < 0 || amount > g_balance[index]) return ATM_ERR_AMOUNT;
	g_balance[index] -= amount;
	save_accounts();
	log_transaction(g_account[index], 1, g_account[index], amount);
	return ATM_OK;
}

AtmResult atm_deposit(long long index, long long amount) {
	if (index < 0 || index >= g_na) return ATM_ERR_NOT_FOUND;
	if (amount < 0) return ATM_ERR_AMOUNT;
	g_balance[index] += amount;
	save_accounts();
	log_transaction(g_account[index], 2, g_account[index], amount);
	return ATM_OK;
}

AtmResult atm_transfer(long long fromIndex, long long toAccountNo, long long amount) {
	if (fromIndex < 0 || fromIndex >= g_na) return ATM_ERR_NOT_FOUND;
	long long to = find_account(toAccountNo);
	if (to == -1)              return ATM_ERR_NOT_FOUND;
	if (g_status[to] == 'C')   return ATM_ERR_CLOSED;
	if (to == fromIndex)       return ATM_ERR_SELF;
	if (amount < 0 || amount > g_balance[fromIndex]) return ATM_ERR_AMOUNT;
	g_balance[fromIndex] -= amount;
	g_balance[to] += amount;
	save_accounts();
	log_transaction(g_account[fromIndex], 3, g_account[to], amount);
	log_transaction(g_account[to], 4, g_account[fromIndex], amount);
	return ATM_OK;
}

AtmResult atm_change_pin(long long index, long long oldPin, long long newPin) {
	if (index < 0 || index >= g_na) return ATM_ERR_NOT_FOUND;
	if (g_pin[index] != oldPin)     return ATM_ERR_WRONG_PIN;
	if (newPin == oldPin)           return ATM_ERR_SAME_PIN;
	g_pin[index] = newPin;
	save_accounts();
	return ATM_OK;
}

AtmResult atm_open_account(long long pin, long long initialDeposit, long long& newAccountNoOut) {
	if (g_na >= CAPACITY) return ATM_ERR_FULL;
	if (initialDeposit < 0) return ATM_ERR_AMOUNT;
	long long accountNo = (g_na == 0) ? 10001 : g_account[g_na - 1] + 1;
	g_account[g_na] = accountNo;
	g_pin[g_na] = pin;
	g_balance[g_na] = initialDeposit;
	g_status[g_na] = 'D';          // new accounts start Deactivated
	g_failed[g_na] = 0;
	g_locked[g_na] = 0;
	g_na++;
	save_accounts();
	newAccountNoOut = accountNo;
	return ATM_OK;
}

AtmResult atm_close_account(long long accountNo) {
	long long index = find_account(accountNo);
	if (index == -1)            return ATM_ERR_NOT_FOUND;
	if (g_status[index] == 'C') return ATM_ERR_CLOSED;
	g_status[index] = 'C';
	save_accounts();
	return ATM_OK;
}

AtmResult atm_toggle_active(long long accountNo, char& newStatusOut) {
	long long index = find_account(accountNo);
	if (index == -1)            return ATM_ERR_NOT_FOUND;
	if (g_status[index] == 'C') return ATM_ERR_CLOSED;
	if (g_status[index] == 'A')      g_status[index] = 'D';
	else                             g_status[index] = 'A';  // 'D' or 'L' -> 'A'
	newStatusOut = g_status[index];
	save_accounts();
	return ATM_OK;
}

void atm_unlock_all() {
	for (long long i = 0; i < g_na; i++) {
		if (g_status[i] == 'L') g_status[i] = 'A';
	}
	save_accounts();
}

long long atm_mini_statement(long long accountNo, long long k, long long outIdx[]) {
	long long count = 0;
	for (long long i = 0; i < g_tl && count < k; i++) {
		if (g_tAccount[i] == accountNo && g_tType[i] != 0) {
			outIdx[count] = i;
			count++;
		}
	}
	return count;
}
