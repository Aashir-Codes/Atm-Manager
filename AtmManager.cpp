// <================ Bank CrownLedger — Console UI ================>
// Same presentation as always; all account/transaction logic lives in
// atm_logic.h/.cpp (shared with the Raylib app AtmRaylib.cpp).
// Build: g++ -std=c++17 AtmManager.cpp atm_logic.cpp -o AtmManager

#include <iostream>
#include <fstream>
#include <iomanip>
#include "atm_logic.h"

// <========== Cross-platform layer ==========>
#if defined(_WIN32)
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif
using namespace std;

// Read a single key press without echoing it to the screen.
char get_char() {
#if defined(_WIN32)
    return (char)_getch();
#else
    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    char ch = (char)getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

// Clear the terminal screen.
void clear_screen() {
#if defined(_WIN32)
    int rc = system("cls");
#else
    int rc = system("clear");
#endif
    (void)rc;
}

long long pin_masked() {
	const long long pinlength = 4;
	long long pin = 0;

	cout << "Enter 4 digit PIN: ";

	for (long long i = 0; i < pinlength; ++i) {
		char ch = get_char();

		if (ch >= '0' && ch <= '9') {
			cout << '*';
			pin = pin * 10 + (ch - '0');
		}
		else {
			i--;
		}
	}

	cout << endl;
	return pin;
}

void _balance(long long balance) {
	clear_screen();

	cout << "<============================================>" << endl;
	cout << "      The Balance is " << balance << endl;
	cout << "<============================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
}

// <==================== Customer operations ====================>

void withdraw(long long index) {
	long long amount = 0;
	bool flag = true;
	do {
		if (flag == false) {
			cout << "      Enter Valid Amount!       " << endl;
		}
		cout << "Enter the amount you want to Withdraw" << endl;
		cin >> amount;
		flag = (atm_withdraw(index, amount) == ATM_OK);
	} while (flag == false);

	clear_screen();
	cout << "<============================================>" << endl;
	cout << "      The updated Balance is " << g_balance[index] << endl;
	cout << "<============================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
}

void deposit(long long index) {
	long long amount = 0;
	bool flag = true;
	do {
		if (flag == false) {
			cout << "<============      Invalid amount    =============>" << endl;
		}
		cout << "Enter the amount you want to Deposit" << endl;
		cin >> amount;
		flag = (atm_deposit(index, amount) == ATM_OK);
	} while (flag == false);

	clear_screen();
	cout << "<============================================>" << endl;
	cout << "      The updated Balance is " << g_balance[index] << endl;
	cout << "<============================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
}

void transfer(long long index_inuse) {
	long long amount = 0;
	long long account = 0;

	while (true) {
		cout << "Enter the Account you want to send money" << endl;
		cin >> account;
		long long to = find_account(account);
		if (to == -1) {
			clear_screen();
			cout << "The account Does not exist in the Database" << endl;
			continue;
		}
		if (g_status[to] == 'C') {
			clear_screen();
			cout << "<================== The Account Is Closed =============>\n\n\n" << endl;
			return;
		}
		if (to == index_inuse) {
			clear_screen();
			cout << "You cannot transfer in your own account" << endl;
			continue;
		}
		break;
	}

	clear_screen();
	bool flag = true;
	do {
		if (flag == false) {
			cout << "<------ The Amount you entered is in valid  ----->" << endl;
		}
		cout << "            Enter the amount you want to Transfer" << endl;
		cin >> amount;
		flag = (atm_transfer(index_inuse, account, amount) == ATM_OK);
	} while (flag == false);

	clear_screen();
	cout << "<============================================>" << endl;
	cout << "      Your updated Balance is " << g_balance[index_inuse] << endl;
	cout << "<============================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
}

void password_change(long long index) {
	long long pinOld = 0;
	long long pin2 = 0;

	while (true) {
		cout << "<------ Enter orginal pin --------->" << endl;
		pinOld = pin_masked();
		if (pinOld != g_pin[index]) {
			cout << "<------TRY Again------->" << endl;
			continue;
		}
		break;
	}

	bool flag = true;
	do {
		if (flag == false) {
			cout << "<--- Don't enter same pin --->" << endl;
		}
		cout << "    <------- Enter new pin ------>" << endl;
		pin2 = pin_masked();
		flag = (atm_change_pin(index, pinOld, pin2) == ATM_OK);
	} while (flag == false);

	cout << "<============================================>" << endl;
	cout << "     Pin changed Successfully" << endl;
	cout << "<============================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
}

void display_mini_statement(long long account_in_use) {
	load_transactions();
	clear_screen();
	long long k = 0;
	cout << "<========================================================================>" << endl;
	cout << "    Enter k for Mini Statement: ";
	cin >> k;
	cout << "<========================================================================>" << endl;
	cout << "\n";
	cout << "\n";
	cout << "\n";
	cout << "<=========================== Mini Statement ! ==========================>" << endl;
	cout << "\n";
	cout << "\n";
	cout << "\n";
	if (k < 0) k = 0;
	if (k > T_CAP) k = T_CAP;
	long long idx[T_CAP];
	long long n = atm_mini_statement(account_in_use, k, idx);
	for (long long j = 0; j < n; j++) {
		long long i = idx[j];
		cout << "Account: " << g_tAccount[i];
		if (g_tType[i] == 1)cout << " Transactiontype:    Withdraw";
		if (g_tType[i] == 2)cout << " Transactiontype:     Deposit";
		if (g_tType[i] == 3)cout << " Transactiontype: Transferout";
		if (g_tType[i] == 4)cout << " Transactiontype:  Transferin";

		if (g_tType[i] == 4 || g_tType[i] == 1) {
			cout << " Accountfrom: " << g_tOther[i];
		}
		else {
			cout << " AccountTo: " << g_tOther[i];
		}
		cout << " Amount: " << g_tAmount[i];
		cout << "\n";
	}
	if (n == 0) {
		cout << "<======================== no recent activity ========================>" << endl;
	}
	cout << "\n";
	cout << "\n";
	cout << "\n";
	cout << "<========================================================================>" << endl;
}

// <==================== Manager operations ====================>

void newaccount() {
	cout << "<===================  New Account Registeration ================>" << endl;

	long long pin = pin_masked();

	cout << "Enter initial deposit: ";
	long long deposit = 0;
	long long counts = 0;
	char ch = 0;
	bool flag2 = true;

	while (1) {
		ch = get_char();
		if (ch >= '0' && ch <= '9') {
			deposit = deposit * 10 + (ch - '0');
			cout << ch;
			counts++;
		}
		else if (ch == 13 || ch == 10 || ch == 32) {
			break;
		}
		else if ((ch == 8 || ch == 127) && counts > 0) {
			counts--;
			deposit = deposit / 10;
			cout << "\b \b";
		}
		else if (ch != 8 && ch != 127) {
			flag2 = false;
			counts++;
		}
	}

	if (flag2 == false) {
		cout << "You cannot enter characters " << endl;
		newaccount();
		return;
	}
	cout << endl;

	long long accountt = 0;
	if (atm_open_account(pin, deposit, accountt) != ATM_OK) {
		cout << "<================= Account could not be created =================>" << endl;
		return;
	}
	cout << "              <=========================================>" << endl;
	cout << "                       Accountd id: " << accountt << endl;
	cout << "              <=========================================>" << endl;
	cout << "              <=========================================>" << endl;
	cout << "                           Accountd id Created    " << endl;
	cout << "              <=========================================>" << endl;
}

void close_account() {
	cout << "	<============================ Close Account ==================>" << endl;
	long long accountt = 0;
	cout << "      Enter Account id: ";
	cin >> accountt;
	long long index = find_account(accountt);
	if (index == -1) {
		cout << "              <=========================================>" << endl;
		cout << "                      Accountd id does not exist     " << endl;
		cout << "              <=========================================>" << endl;
		return;
	}
	if (g_status[index] == 'C') {
		cout << "              <=========================================>" << endl;
		cout << "                      Accountd id is already Closed     " << endl;
		cout << "              <=========================================>" << endl;
		return;
	}
	cout << " Do you want to close the account    y/Y   ||  N/n" << endl;
	char choice = '0';
	cin >> choice;
	if (choice == 'Y' || choice == 'y') {
		atm_close_account(accountt);
		cout << "<======================= Account Closed Successfully ============================>" << endl;
	}
	else if (choice == 'N' || choice == 'n') {
		cout << "              <=========================================>" << endl;
		cout << "                      Account id is not Closed    " << endl;
		cout << "              <=========================================>" << endl;
	}
	else {
		cout << "Invalid Choice !" << endl;
	}
}

void deactivate() {
	cout << "	<============== Deactivate / Activate =============>" << endl;
	long long accountt = 0;
	cout << "      Enter Account id: ";
	cin >> accountt;
	long long index = find_account(accountt);
	char choice = 0;
	if (index == -1) {
		cout << "              <=========================================>" << endl;
		cout << "                      Accountd id does not exist     " << endl;
		cout << "              <=========================================>" << endl;
		return;
	}
	if (g_status[index] == 'C') {
		cout << "              <=========================================>" << endl;
		cout << "                    Accountd id is already closed!    " << endl;
		cout << "              <=========================================>" << endl;
		return;
	}
	else if (g_status[index] == 'D') {
		cout << "              <=========================================>" << endl;
		cout << "                    Accountd id  Status: 'D'    " << endl;
		cout << "              <=========================================>" << endl;
		cout << "                         IT IS DEACTIVATED !" << endl;
		cout << "                      DO YOU WANT TO ACTIVATE IT " << endl;
		cout << "                                   Y/N             " << endl;
		cout << "              <=========================================>" << endl;
		cout << "Choice: "; cin >> choice;
		if (choice == 'Y' || choice == 'y') {
			char ns = 0;
			atm_toggle_active(accountt, ns);
			cout << "<======================= Account Activated Successfully ============================>" << endl;
		}
		else if (choice == 'N' || choice == 'n') {
			cout << "Account is not Activated" << endl;
		}
		else {
			cout << "Invalid Choice !" << endl;
		}
	}
	else if (g_status[index] == 'A') {
		cout << "              <=========================================>" << endl;
		cout << "                    Accountd id  Status: 'A'    " << endl;
		cout << "              <=========================================>" << endl;
		cout << "                         IT IS ACTIVATED !" << endl;
		cout << "                      DO YOU WANT TO DEACTIVATE IT " << endl;
		cout << "                                   Y/N             " << endl;
		cout << "              <=========================================>" << endl;
		cout << "Choice: "; cin >> choice;
		if (choice == 'Y' || choice == 'y') {
			char ns = 0;
			atm_toggle_active(accountt, ns);
			cout << "<======================= Account DEACTIVATED Successfully ============================>" << endl;
		}
		else if (choice == 'N' || choice == 'n') {
			cout << "<============================  Account is ACTIVE  =========================================>" << endl;
		}
		else {
			cout << "Invalid Choice !" << endl;
		}
	}
	else {
		cout << "              <=========================================>" << endl;
		cout << "                    Accountd id  Status: 'L'    " << endl;
		cout << "              <=========================================>" << endl;
		cout << "                             IT IS Locked !" << endl;
		cout << "                      DO YOU WANT TO ACTIVATE IT " << endl;
		cout << "                                   Y/N             " << endl;
		cout << "              <=========================================>" << endl;
		cout << "Choice: "; cin >> choice;
		if (choice == 'Y' || choice == 'y') {
			char ns = 0;
			atm_toggle_active(accountt, ns);
			cout << "<======================= Account ACTIVATED Successfully ============================>" << endl;
		}
		else if (choice == 'N' || choice == 'n') {
			cout << "<===========================  Account is Locked ======================================>" << endl;
		}
		else {
			cout << "Invalid Choice !" << endl;
		}
	}
}

void account_display() {
	cout << "<===============================================>" << endl;
	cout << "            :Search Account Below:  " << endl;
	long long accountt = 0;
	cout << "<===============================================>" << endl;
	cout << "Enter the Account Number: ";
	cin >> accountt;
	cout << "<===============================================>" << endl;
	long long index = find_account(accountt);
	if (index == -1) {
		cout << "<===============================================>" << endl;
		cout << "     The Account YOU Entered doesn't exist  " << endl;
		cout << "<===============================================>" << endl;
		return;
	}

	cout << "<===============================================>" << endl;
	cout << "     The Account ID: " << g_account[index] << endl;
	cout << "            Balance: " << g_balance[index] << endl;
	cout << "             Status: " << g_status[index] << endl;
	cout << "<===============================================>" << endl;
}

void account_displayall() {
	cout << "<==================================================================================>" << endl;
	cout << "                       : Accounts oF BanK Crown Ledger:  " << endl;
	cout << "<===================================================================================>" << endl;
	cout << "\n\n";
	cout << "\n\n";
	cout << "<===================================================================================>" << endl;
	for (long long i = 0; i < g_na; i++) {
		cout << "     The Account ID: " << g_account[i] << "  ";
		cout << "            Balance: " << g_balance[i] << "  ";
		cout << "             Status: " << g_status[i] << "  ";
		cout << "\n";
	}
	cout << "<===================================================================================>" << endl;
}

void unlock() {
	cout << "<<=========================== Unlock All Account ==========================>" << endl;
	cout << "\n \n \n  Do You Want To Continue ?" << endl;
	cout << "Y/y Yes" << endl;
	cout << "N/n  No" << endl;
	char choice = 0;
	cin >> choice;
	if (choice == 'Y' || choice == 'y') {
		atm_unlock_all();
		cout << "All Account Unlocked" << endl;
	}
	else if (choice == 'N' || choice == 'n') {
		cout << "All Account status are same as Before" << endl;
	}
	else {
		cout << "Invalid choice Entered" << endl;
	}
}

// <==================== Login ====================>

// returns true on success (indexOut set); flag1Out true = closed/locked
bool login(long long& indexOut, bool& flag1Out) {
	long long account = 0;
	flag1Out = false;

	while (true) {
		cout << "Enter Account Number: ";
		cin >> account;
		indexOut = find_account(account);
		if (indexOut == -1) {
			cout << "<================== No Such Account Exists! ===================>" << endl;
			continue;
		}
		break;
	}
	if (g_status[indexOut] == 'C') {
		cout << "<================== Your Account is Closed ===================>" << endl;
		flag1Out = true;
		return false;
	}
	if (g_status[indexOut] == 'L') {
		cout << "<================== Your Account is Locked ===================>" << endl;
		flag1Out = true;
		return false;
	}

	long long count = 0;
	do {
		cout << "<------------Attempt Remaining : " << 3 - count << " ---------->" << endl;
		long long passk = pin_masked();
		if (g_pin[indexOut] == passk) {
			return true;
		}
		count++;
	} while (count < 3);
	return false;
}

// <==================== Modes ====================>

long long user() {
	clear_screen();
	cout << "<=========================================>" << endl;
	cout << "                Customer Mode      " << endl;
	cout << "<=========================================>" << endl;
	cout << "        Your Money. Your Control.   " << endl;

	load_accounts();

	long long index = -1;
	bool flag1 = false;
	bool ok = login(index, flag1);
	if (flag1 == true) {
		return 0;
	}
	if (ok == false) {
		lock_account(index);
		cout << "\n \n \n<-------------- The Account is locked ----------------->" << endl;
		cout << "        The Acoount's password  is incorrect" << endl;
		cout << "<---------------- CONTACT MANAGER! ------------------>" << endl;
		return 0;
	}
	else if (g_status[index] == 'D') {
		clear_screen();
		cout << "<==========================================================> " << endl;
		cout << "                         Customer Mode      " << endl;
		cout << "<==========================================================>" << endl;
		cout << "                    Your Money. Your Control.   " << endl;
		cout << "<==========================================================>" << endl;
		cout << "\n";
		cout << "\n";
		cout << "<--------------------=  Login successful  =----------------->" << endl;

		cout << "<=============- Your Account is Deactivated -==============>\n\n\n" << endl;

		char choice = 0;
		do {
			cout << "<==========================================================>" << endl;
			cout << "                           Menu   " << endl;
			cout << "<==========================================================>" << endl;
			cout << "\n\n               <======= 1.Balance  =======>" << endl;
			cout << "               <======= 2.Logout  ========>" << endl;
			cout << "<==========================================================>" << endl;
			cout << "Choice: ";
			cin >> choice;
			switch (choice) {
			case '1':
				_balance(g_balance[index]);
				break;
			case'2':
				cout << "<==========================================================> " << endl;
				cout << "                            Exiting                   " << endl;
				cout << "<==========================================================> " << endl;
				cout << endl;
				cout << endl;
				cout << endl;
				break;
			default:
				cout << "<==========================================================> " << endl;
				cout << "                       Invalid Choice!                   " << endl;
				cout << "<==========================================================> " << endl;
			}
		} while (choice != '2');
	}
	else {
		clear_screen();
		cout << "<==========================================================> " << endl;
		cout << "                         Customer Mode      " << endl;
		cout << "<==========================================================>" << endl;
		cout << "                    Your Money. Your Control.   " << endl;
		cout << "<==========================================================>" << endl;
		cout << "\n";
		cout << "\n";
		cout << "<--------------------=  Login successful  =----------------->" << endl;

		char choice = 0;
		do {
			cout << "                   1.  <===  WithDraw        ===>" << endl;
			cout << "                   2.  <===  Balance         ===>" << endl;
			cout << "                   3.  <===  Deposit         ===>" << endl;
			cout << "                   4.  <===  Transfer        ===>" << endl;
			cout << "                   5.  <===  Mini statement  ===>" << endl;
			cout << "                   6.  <===  Change password ===>" << endl;
			cout << "                   9.  <===  Logout          ===>" << endl;
			cout << "Choice: ";
			cin >> choice;
			switch (choice) {
			case '1':
				withdraw(index);
				break;
			case '2':
				_balance(g_balance[index]);
				break;
			case '3':
				deposit(index);
				break;
			case '4':
				transfer(index);
				break;
			case '9':
				cout << "<==========================================================> " << endl;
				cout << "                            Exiting                   " << endl;
				cout << "<==========================================================> " << endl;
				cout << endl;
				cout << endl;
				cout << endl;
				break;
			case '6':
				password_change(index);
				break;
			case '5':
				display_mini_statement(g_account[index]);
				break;
			default:
				clear_screen();
				cout << "Invalid choice" << endl;
			}
		} while (choice != '9');
	}

	return 0;
}

long long manager() {
	cout << "<=========================================>" << endl;
	cout << "                Manager Mode    " << endl;
	cout << "<=========================================>" << endl;
	cout << "         Navigate. Control. Succeed.      " << endl;
	cout << "<=========================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
	load_accounts();
	long long realpin = load_admin_pin();

	while (true) {
		long long pin = pin_masked();
		if (realpin != pin) {
			cout << "Enter Valid pin" << endl;
			continue;
		}
		break;
	}

	clear_screen();
	cout << "              <=========================================>" << endl;
	cout << "                               Manager Mode    " << endl;
	cout << "              <=========================================>" << endl;
	cout << "                          Navigate. Control. Succeed.      " << endl;
	cout << "              <=========================================>" << endl;
	cout << endl;
	cout << endl;
	cout << endl;
	cout << "<===========================  login succesful ===============================>" << endl;

	char choice;
	do {
		cout << "                   1.  <===  Open account        ===>" << endl;
		cout << "                   2.  <===  Close account       ===>" << endl;
		cout << "                   3.  <===  Deactivate/Activate ===>" << endl;
		cout << "                   4.  <===  Search Account      ===>" << endl;
		cout << "                   5.  <===  Display All Account ===>" << endl;
		cout << "                   6.  <===  Unlock Account      ===>" << endl;
		cout << "                   9.  <===  Logout              ===>" << endl;
		cout << "Choice: ";	cin >> choice;
		switch (choice) {
		case'1':
			clear_screen();
			newaccount();
			break;
		case '2':
			clear_screen();
			close_account();
			break;
		case '3':
			clear_screen();
			deactivate();
			break;
		case'4':
			clear_screen();
			account_display();
			break;
		case '5':
			clear_screen();
			account_displayall();
			break;
		case '6':
			clear_screen();
			unlock();
			break;
		case '9':
			cout << "              <=========================================>" << endl;
			cout << "                               Exiting   " << endl;
			cout << "              <=========================================>" << endl;
			break;
		default:
			cout << " <============== Invalid Choice  ============>" << endl;
			break;
		}
	} while (choice != '9');
	return 0;
}

int main() {
	char choice = 0;
	bool flag = true;
	do {
		clear_screen();
		cout << "<============== Welcome To Bank CrownLedger ==================>" << endl;

		cout << "              \"Where Innovation Meets Trust.\"  " << endl;

		cout << endl;
		cout << endl;
		cout << endl;

		cout << "<======================== MODES =============================>" << endl;
		if (flag == false) {
			cout << "            <-- Invalid Choice entered! -->" << endl;
		}
		flag = true;
		cout << " Manager MODE                 Enter: M  or m" << endl;
		cout << "Customer MODE                 Enter: C  or c" << endl;
		cout << "         EXIT                 Enter: E  or e" << endl;

		cout << "Choice: "; cin >> choice;
		switch (choice) {
		case 'M':
		case 'm':
			clear_screen();
			manager();
			break;
		case 'C':
		case 'c':
			clear_screen();
			user();
			break;
		case 'E':
		case 'e':
			clear_screen();
			cout << "Exiting ........." << endl;
			return 0;
		default:
			flag = false;
			break;
		}
	} while (true);

	return 0;
}
