#include <algorithm>
#include <cctype>
#include <ctime>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include "include/account.h"
#include "include/customer.h"
#include "include/design.h"
#include "include/transaction.h"

using namespace std;

static bool parseTransactionInteger(const string &text, int &value)
{
    try
    {
        size_t consumed = 0;
        value = stoi(text, &consumed);
        return consumed == text.size();
    }
    catch (...)
    {
        return false;
    }
}

static bool parseTransactionAmount(const string &text, double &value)
{
    try
    {
        size_t consumed = 0;
        value = stod(text, &consumed);
        return consumed == text.size() && isfinite(value);
    }
    catch (...)
    {
        return false;
    }
}

static bool hasCentPrecision(double value)
{
    return isfinite(value) && fabs(value * 100.0 - round(value * 100.0)) < 1e-7;
}

static bool validTransactionTimestamp(const string &timestamp)
{
    if (timestamp == "unknown")
        return true;
    if (timestamp.size() != 19 || timestamp[4] != '-' || timestamp[7] != '-' ||
        timestamp[10] != ' ' || timestamp[13] != ':' || timestamp[16] != ':')
        return false;
    for (size_t i = 0; i < timestamp.size(); ++i)
        if (i != 4 && i != 7 && i != 10 && i != 13 && i != 16 &&
            !isdigit(static_cast<unsigned char>(timestamp[i])))
            return false;

    const int year = stoi(timestamp.substr(0, 4));
    const int month = stoi(timestamp.substr(5, 2));
    const int day = stoi(timestamp.substr(8, 2));
    const int hour = stoi(timestamp.substr(11, 2));
    const int minute = stoi(timestamp.substr(14, 2));
    const int second = stoi(timestamp.substr(17, 2));
    if (year < 1 || month < 1 || month > 12 || hour > 23 || minute > 59 || second > 59)
        return false;

    const bool leapYear = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int daysInMonth[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    return day >= 1 && day <= daysInMonth[month - 1];
}

static bool validHistoryMonth(const string &month)
{
    if (month.size() != 7 || month[4] != '-')
        return false;
    for (size_t i = 0; i < month.size(); ++i)
        if (i != 4 && !isdigit(static_cast<unsigned char>(month[i])))
            return false;
    const int year = stoi(month.substr(0, 4));
    const int monthNumber = stoi(month.substr(5, 2));
    return year > 0 && monthNumber >= 1 && monthNumber <= 12;
}

static bool validTransaction(const TransactionRecord &transaction)
{
    if (transaction.transactionId <= 0 || !hasCentPrecision(transaction.amount) || transaction.amount <= 0)
        return false;

    if (transaction.type == "DEPOSIT")
        return transaction.fromAccount == 0 && transaction.toAccount > 0;
    if (transaction.type == "WITHDRAWAL" || transaction.type == "LOAN_PAYMENT")
        return transaction.fromAccount > 0 && transaction.toAccount == 0;
    if (transaction.type == "TRANSFER")
        return transaction.fromAccount > 0 && transaction.toAccount > 0 &&
               transaction.fromAccount != transaction.toAccount;
    return false;
}

vector<TransactionRecord> readTransactions()
{
    vector<TransactionRecord> transactions;
    ifstream file("data/transactions.txt");
    string row;

    while (getline(file, row))
    {
        stringstream fields(row);
        string id, type, from, to, amount, timestamp;
        if (!getline(fields, id, '|') || !getline(fields, type, '|') ||
            !getline(fields, from, '|') || !getline(fields, to, '|') ||
            !getline(fields, amount, '|') || !getline(fields, timestamp))
            continue;
        TransactionRecord transaction{};
        if (!parseTransactionInteger(id, transaction.transactionId) ||
            !parseTransactionInteger(from, transaction.fromAccount) ||
            !parseTransactionInteger(to, transaction.toAccount) ||
            !parseTransactionAmount(amount, transaction.amount))
            continue;
        transaction.type = type;
        transaction.timestamp = timestamp;
        const bool duplicateId = any_of(transactions.begin(), transactions.end(),
                                        [&transaction](const TransactionRecord &stored)
                                        { return stored.transactionId == transaction.transactionId; });
        if (validTransaction(transaction) && validTransactionTimestamp(transaction.timestamp) && !duplicateId)
            transactions.push_back(transaction);
    }
    return transactions;
}

static bool writeTransactionsCsv(vector<TransactionRecord> transactions, const string &path)
{
    const size_t rowCount = transactions.size();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId < right.transactionId; });

    ofstream file(path, ios::trunc);
    if (!file.is_open())
        return false;
    file << "transaction_id,type,from_account,to_account,amount,timestamp\n";
    file << fixed << setprecision(2);
    for (const TransactionRecord &transaction : transactions)
        file << transaction.transactionId << ',' << transaction.type << ','
             << transaction.fromAccount << ',' << transaction.toAccount << ','
             << transaction.amount << ',' << transaction.timestamp << '\n';
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << rowCount << " transaction(s) to " << path << ".\n";
    return true;
}

bool exportTransactionsCsv()
{
    ifstream source("data/transactions.txt");
    if (!source.is_open())
        return false;
    if (source.bad())
        return false;

    return writeTransactionsCsv(readTransactions(), "data/transaction_ledger.csv");
}

bool exportFilteredTransactionsCsv()
{
    int typeFilter;
    cout << "1. All activity\n2. Deposits\n3. Withdrawals\n4. Transfers\n5. Loan payments\n";
    if (!readint("Transaction type: ", typeFilter, 1, 5))
        return false;

    cout << "Start month (YYYY-MM, blank for any): ";
    string startMonth;
    if (!getline(cin, startMonth))
        return false;
    if (!startMonth.empty() && !validHistoryMonth(startMonth))
    {
        cout << "Enter the start month as YYYY-MM or leave it blank.\n";
        return false;
    }

    cout << "End month (YYYY-MM, blank for any): ";
    string endMonth;
    if (!getline(cin, endMonth))
        return false;
    if (!endMonth.empty() && !validHistoryMonth(endMonth))
    {
        cout << "Enter the end month as YYYY-MM or leave it blank.\n";
        return false;
    }
    if (!startMonth.empty() && !endMonth.empty() && endMonth < startMonth)
    {
        cout << "End month must be the same as or later than the start month.\n";
        return false;
    }

    const string typeNames[] = {"all activity", "deposits", "withdrawals", "transfers", "loan payments"};
    cout << "Exporting " << typeNames[typeFilter - 1] << " from "
         << (startMonth.empty() ? "any month" : startMonth) << " through "
         << (endMonth.empty() ? "any month" : endMonth) << ".\n";

    vector<TransactionRecord> filtered;
    for (const TransactionRecord &transaction : readTransactions())
    {
        const bool matchesType = typeFilter == 1 ||
                                 (typeFilter == 2 && transaction.type == "DEPOSIT") ||
                                 (typeFilter == 3 && transaction.type == "WITHDRAWAL") ||
                                 (typeFilter == 4 && transaction.type == "TRANSFER") ||
                                 (typeFilter == 5 && transaction.type == "LOAN_PAYMENT");
        if (!matchesType)
            continue;
        if (!startMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) < startMonth))
            continue;
        if (!endMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) > endMonth))
            continue;
        filtered.push_back(transaction);
    }
    return writeTransactionsCsv(filtered, "data/filtered_transaction_ledger.csv");
}

bool exportAccountTransactionsCsv()
{
    int accountNumber;
    if (!readint("Account number: ", accountNumber, 1, 2147483647))
        return false;

    AccountRecord account;
    if (!findAccount(accountNumber, account))
    {
        cout << "Account was not found.\n";
        return false;
    }

    int typeFilter;
    cout << "1. All activity\n2. Deposits\n3. Withdrawals\n4. Transfers\n5. Loan payments\n";
    if (!readint("Transaction type: ", typeFilter, 1, 5))
        return false;

    cout << "Start month (YYYY-MM, blank for any): ";
    string startMonth;
    if (!getline(cin, startMonth))
        return false;
    if (!startMonth.empty() && !validHistoryMonth(startMonth))
    {
        cout << "Enter the start month as YYYY-MM or leave it blank.\n";
        return false;
    }

    cout << "End month (YYYY-MM, blank for any): ";
    string endMonth;
    if (!getline(cin, endMonth))
        return false;
    if (!endMonth.empty() && !validHistoryMonth(endMonth))
    {
        cout << "Enter the end month as YYYY-MM or leave it blank.\n";
        return false;
    }
    if (!startMonth.empty() && !endMonth.empty() && endMonth < startMonth)
    {
        cout << "End month must be the same as or later than the start month.\n";
        return false;
    }

    const string typeNames[] = {"all activity", "deposits", "withdrawals", "transfers", "loan payments"};
    cout << "Exporting " << typeNames[typeFilter - 1] << " for account " << accountNumber
         << " from " << (startMonth.empty() ? "any month" : startMonth) << " through "
         << (endMonth.empty() ? "any month" : endMonth) << ".\n";

    vector<TransactionRecord> accountTransactions;
    for (const TransactionRecord &transaction : readTransactions())
    {
        if (transaction.fromAccount != accountNumber && transaction.toAccount != accountNumber)
            continue;
        const bool matchesType = typeFilter == 1 ||
                                 (typeFilter == 2 && transaction.type == "DEPOSIT") ||
                                 (typeFilter == 3 && transaction.type == "WITHDRAWAL") ||
                                 (typeFilter == 4 && transaction.type == "TRANSFER") ||
                                 (typeFilter == 5 && transaction.type == "LOAN_PAYMENT");
        if (!matchesType)
            continue;
        if (!startMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) < startMonth))
            continue;
        if (!endMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) > endMonth))
            continue;
        accountTransactions.push_back(transaction);
    }
    const string path = "data/account_" + to_string(accountNumber) + "_transaction_ledger.csv";
    return writeTransactionsCsv(accountTransactions, path);
}

bool saveTransaction(const string &type, int fromAccount, int toAccount, double amount)
{
    TransactionRecord newTransaction{1, type, fromAccount, toAccount, amount, ""};
    if (!validTransaction(newTransaction))
        return false;

    int nextId = 1;
    for (const TransactionRecord &transaction : readTransactions())
        if (transaction.transactionId >= nextId)
        {
            if (transaction.transactionId == numeric_limits<int>::max())
                return false;
            nextId = transaction.transactionId + 1;
        }

    time_t now = time(nullptr);
    tm *local = localtime(&now);
    char timestamp[32] = "unknown";
    if (local)
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", local);

    ofstream file("data/transactions.txt", ios::app);
    if (!file.is_open())
        return false;
    file << nextId << '|' << type << '|' << fromAccount << '|' << toAccount << '|'
         << fixed << setprecision(2) << amount << '|' << timestamp << '\n';
    file.flush();
    if (!file.good())
        return false;
    file.close();
    return !file.fail();
}

static void showHistory()
{
    heading("|| TRANSACTION HISTORY ||");
    vector<TransactionRecord> transactions = readTransactions();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId < right.transactionId; });
    if (transactions.empty())
        cout << "No transactions have been recorded.\n";
    else
    {
        cout << left << setw(8) << "ID" << setw(18) << "TYPE" << setw(14) << "FROM"
             << setw(14) << "TO" << setw(14) << "AMOUNT" << "DATE / TIME\n";
        line();
        cout << fixed << setprecision(2);
        for (auto it = transactions.rbegin(); it != transactions.rend(); ++it)
            cout << left << setw(8) << it->transactionId << setw(18) << it->type
                 << setw(14) << (it->fromAccount == 0 ? "-" : to_string(it->fromAccount))
                 << setw(14) << (it->toAccount == 0 ? "-" : to_string(it->toAccount))
                 << setw(14) << it->amount << it->timestamp << '\n';
    }
    ps();
}

static void showAccountHistory()
{
    int accountNumber;
    heading("|| ACCOUNT TRANSACTION HISTORY ||");
    if (!readint("Account number: ", accountNumber, 1, 2147483647))
        return;

    AccountRecord account;
    if (!findAccount(accountNumber, account))
    {
        cout << "Account was not found.\n";
        ps();
        return;
    }

    int typeFilter;
    cout << "1. All activity\n2. Deposits\n3. Withdrawals\n4. Transfers\n5. Loan payments\n";
    if (!readint("Transaction type: ", typeFilter, 1, 5))
        return;
    cout << "Start month (YYYY-MM, blank for any): ";
    string startMonth;
    if (!getline(cin, startMonth))
        return;
    if (!startMonth.empty() && !validHistoryMonth(startMonth))
    {
        cout << "Enter the start month as YYYY-MM or leave it blank.\n";
        ps();
        return;
    }
    cout << "End month (YYYY-MM, blank for any): ";
    string endMonth;
    if (!getline(cin, endMonth))
        return;
    if (!endMonth.empty() && !validHistoryMonth(endMonth))
    {
        cout << "Enter the end month as YYYY-MM or leave it blank.\n";
        ps();
        return;
    }
    if (!startMonth.empty() && !endMonth.empty() && endMonth < startMonth)
    {
        cout << "End month must be the same as or later than the start month.\n";
        ps();
        return;
    }

    vector<TransactionRecord> transactions = readTransactions();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId > right.transactionId; });
    bool found = false;
    cout << "Account " << accountNumber << " | Customer " << account.customerSerial
         << " | " << (account.active ? "Active" : "Closed") << '\n';
    const string typeNames[] = {"All activity", "Deposits", "Withdrawals", "Transfers", "Loan payments"};
    cout << "Type: " << typeNames[typeFilter - 1] << " | Period: "
         << (startMonth.empty() ? "any" : startMonth) << " through "
         << (endMonth.empty() ? "any" : endMonth) << '\n';
    cout << left << setw(8) << "ID" << setw(18) << "TYPE" << setw(14) << "FROM"
         << setw(14) << "TO" << setw(14) << "AMOUNT" << "DATE / TIME\n";
    line();
    cout << fixed << setprecision(2);
    for (const TransactionRecord &transaction : transactions)
    {
        if (transaction.fromAccount != accountNumber && transaction.toAccount != accountNumber)
            continue;
        const bool matchesType = typeFilter == 1 ||
                                 (typeFilter == 2 && transaction.type == "DEPOSIT") ||
                                 (typeFilter == 3 && transaction.type == "WITHDRAWAL") ||
                                 (typeFilter == 4 && transaction.type == "TRANSFER") ||
                                 (typeFilter == 5 && transaction.type == "LOAN_PAYMENT");
        if (!matchesType)
            continue;
        if (!startMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) < startMonth))
            continue;
        if (!endMonth.empty() &&
            (transaction.timestamp == "unknown" ||
             transaction.timestamp.substr(0, 7) > endMonth))
            continue;
        cout << left << setw(8) << transaction.transactionId << setw(18) << transaction.type
             << setw(14) << (transaction.fromAccount == 0 ? "-" : to_string(transaction.fromAccount))
             << setw(14) << (transaction.toAccount == 0 ? "-" : to_string(transaction.toAccount))
             << setw(14) << transaction.amount << transaction.timestamp << '\n';
        found = true;
    }
    if (!found)
        cout << "No transactions matched the selected account, type, and month filters.\n";
    ps();
}

static void depositFunds()
{
    int number;
    double amount;
    if (!readint("Account number: ", number, 1, 2147483647))
        return;

    AccountRecord account;
    if (!findAccount(number, account) || !account.active)
    {
        cout << "Active account was not found.\n";
        ps();
        return;
    }
    if (!readmoney("Deposit amount: ", amount, 0.01, 1000000000.0))
        return;

    if (!updateAccountBalance(number, account.balance + amount))
    {
        cout << "Unable to update the account balance.\n";
        ps();
        return;
    }
    if (!saveTransaction("DEPOSIT", 0, number, amount))
    {
        if (updateAccountBalance(number, account.balance))
            cout << "Deposit was not recorded; the previous balance was restored.\n";
        else
            cout << "Deposit logging failed and the balance could not be restored. Check the account record.\n";
        ps();
        return;
    }
    cout << fixed << setprecision(2) << "Deposit successful. New balance: " << account.balance + amount << '\n';
    ps();
}

static void withdrawFunds()
{
    int number;
    double amount;
    if (!readint("Account number: ", number, 1, 2147483647))
        return;

    AccountRecord account;
    if (!findAccount(number, account) || !account.active)
    {
        cout << "Active account was not found.\n";
        ps();
        return;
    }
    if (!readmoney("Withdrawal amount: ", amount, 0.01, 1000000000.0))
        return;
    if (amount > account.balance)
    {
        cout << fixed << setprecision(2) << "Insufficient funds. Available balance: " << account.balance << '\n';
        ps();
        return;
    }

    if (!updateAccountBalance(number, account.balance - amount))
    {
        cout << "Unable to update the account balance.\n";
        ps();
        return;
    }
    if (!saveTransaction("WITHDRAWAL", number, 0, amount))
    {
        if (updateAccountBalance(number, account.balance))
            cout << "Withdrawal was not recorded; the previous balance was restored.\n";
        else
            cout << "Withdrawal logging failed and the balance could not be restored. Check the account record.\n";
        ps();
        return;
    }
    cout << fixed << setprecision(2) << "Withdrawal successful. New balance: " << account.balance - amount << '\n';
    ps();
}

static void transferFunds()
{
    int sourceNumber, destinationNumber;
    double amount;
    if (!readint("Source account number: ", sourceNumber, 1, 2147483647) ||
        !readint("Destination account number: ", destinationNumber, 1, 2147483647))
        return;
    if (sourceNumber == destinationNumber)
    {
        cout << "Choose two different accounts.\n";
        ps();
        return;
    }
    if (!readmoney("Transfer amount: ", amount, 0.01, 1000000000.0))
        return;

    vector<AccountRecord> accounts = readAccounts();
    auto source = accounts.end();
    auto destination = accounts.end();
    for (auto it = accounts.begin(); it != accounts.end(); ++it)
    {
        if (it->accountNumber == sourceNumber && it->active)
            source = it;
        if (it->accountNumber == destinationNumber && it->active)
            destination = it;
    }
    if (source == accounts.end() || destination == accounts.end())
    {
        cout << "Both accounts must exist and be active.\n";
        ps();
        return;
    }
    if (source->balance < amount)
    {
        cout << "Insufficient funds in the source account.\n";
        ps();
        return;
    }

    const map<int, string> customerNames = customerNamesBySerial();
    const auto sourceName = customerNames.find(source->customerSerial);
    const auto destinationName = customerNames.find(destination->customerSerial);
    cout << fixed << setprecision(2)
         << "Review transfer: " << amount << '\n'
         << "From account " << source->accountNumber << " | Customer " << source->customerSerial
         << " (" << (sourceName == customerNames.end() ? "Unknown customer" : sourceName->second)
         << ") | Balance " << source->balance << '\n'
         << "To account   " << destination->accountNumber << " | Customer " << destination->customerSerial
         << " (" << (destinationName == customerNames.end() ? "Unknown customer" : destinationName->second)
         << ") | Balance " << destination->balance << '\n';
    bool confirmed;
    if (!readconfirmation("Proceed with this transfer? (Y/N): ", confirmed))
        return;
    if (!confirmed)
    {
        cout << "Transfer cancelled.\n";
        ps();
        return;
    }

    const double sourceBalance = source->balance;
    const double destinationBalance = destination->balance;
    source->balance -= amount;
    destination->balance += amount;
    if (!saveAccounts(accounts))
    {
        cout << "Unable to update account balances.\n";
        ps();
        return;
    }
    if (!saveTransaction("TRANSFER", sourceNumber, destinationNumber, amount))
    {
        source->balance = sourceBalance;
        destination->balance = destinationBalance;
        if (saveAccounts(accounts))
            cout << "Transfer was not recorded; the previous balances were restored.\n";
        else
            cout << "Transfer logging failed and the balances could not be restored. Check both account records.\n";
        ps();
        return;
    }
    cout << fixed << setprecision(2)
         << "Transfer completed. Source account " << sourceNumber << " new balance: "
         << source->balance << " | Destination account " << destinationNumber
         << " new balance: " << destination->balance << '\n';
    ps();
}

void transactionmanagement()
{
    int choice;
    do
    {
        heading("|| TRANSACTION MANAGEMENT ||");
        cout << "1. Deposit funds\n2. Withdraw funds\n3. Transfer funds\n"
             << "4. View transaction history\n5. View history for one account\n6. Back\n";
        if (!readint("Select an option: ", choice, 1, 6))
            return;
        if (choice == 1)
            depositFunds();
        else if (choice == 2)
            withdrawFunds();
        else if (choice == 3)
            transferFunds();
        else if (choice == 4)
            showHistory();
        else if (choice == 5)
            showAccountHistory();
    } while (choice != 6);
}
