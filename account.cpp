#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <cmath>
#include "include/account.h"
#include "include/customer.h"
#include "include/design.h"

using namespace std;

static bool parseAccountInteger(const string &text, int &value)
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

static bool parseAccountBalance(const string &text, double &value)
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

vector<AccountRecord> readAccounts()
{
    vector<AccountRecord> accounts;
    ifstream file("data/accounts.txt");
    string row;

    while (getline(file, row))
    {
        stringstream fields(row);
        string number, customer, type, balance, active;
        if (!getline(fields, number, '|') || !getline(fields, customer, '|') ||
            !getline(fields, type, '|') || !getline(fields, balance, '|') ||
            !getline(fields, active) || (active != "0" && active != "1"))
            continue;

        AccountRecord account{};
        if (!parseAccountInteger(number, account.accountNumber) ||
            !parseAccountInteger(customer, account.customerSerial) ||
            !parseAccountBalance(balance, account.balance) ||
            !hasCentPrecision(account.balance))
            continue;
        account.accountType = type;
        account.active = (active == "1");
        const bool duplicateNumber = any_of(accounts.begin(), accounts.end(),
                                            [&account](const AccountRecord &stored)
                                            { return stored.accountNumber == account.accountNumber; });
        if (account.accountNumber > 0 && account.customerSerial > 0 &&
            account.balance >= 0 && (account.accountType == "Savings" || account.accountType == "Current") &&
            !duplicateNumber)
            accounts.push_back(account);
    }

    return accounts;
}

bool saveAccounts(const vector<AccountRecord> &accounts)
{
    for (size_t i = 0; i < accounts.size(); ++i)
    {
        const AccountRecord &account = accounts[i];
        if (account.accountNumber <= 0 || account.customerSerial <= 0 ||
            !hasCentPrecision(account.balance) || account.balance < 0 ||
            (account.accountType != "Savings" && account.accountType != "Current"))
            return false;
        for (size_t j = 0; j < i; ++j)
            if (accounts[j].accountNumber == account.accountNumber)
                return false;
    }

    ofstream file("data/accounts.txt", ios::trunc);
    if (!file.is_open())
        return false;

    file << fixed << setprecision(2);
    for (const AccountRecord &account : accounts)
        file << account.accountNumber << '|' << account.customerSerial << '|'
             << account.accountType << '|' << account.balance << '|'
             << (account.active ? 1 : 0) << '\n';

    file.flush();
    if (!file.good())
        return false;
    file.close();
    return !file.fail();
}

bool findAccount(int accountNumber, AccountRecord &account)
{
    for (const AccountRecord &stored : readAccounts())
    {
        if (stored.accountNumber == accountNumber)
        {
            account = stored;
            return true;
        }
    }
    return false;
}

bool updateAccountBalance(int accountNumber, double newBalance)
{
    if (!hasCentPrecision(newBalance) || newBalance < 0)
        return false;

    vector<AccountRecord> accounts = readAccounts();
    for (AccountRecord &account : accounts)
    {
        if (account.accountNumber == accountNumber && account.active)
        {
            account.balance = newBalance;
            return saveAccounts(accounts);
        }
    }
    return false;
}

static bool writeAccountsCsv(vector<AccountRecord> accounts, const string &path)
{
    const size_t rowCount = accounts.size();
    const map<int, string> customerNames = customerNamesBySerial();
    sort(accounts.begin(), accounts.end(),
         [](const AccountRecord &left, const AccountRecord &right)
         { return left.accountNumber < right.accountNumber; });

    ofstream file(path, ios::trunc);
    if (!file.is_open())
        return false;

    file << "account_number,customer_id,customer_name,account_type,balance,status\n";
    file << fixed << setprecision(2);
    for (const AccountRecord &account : accounts)
    {
        const auto customerName = customerNames.find(account.customerSerial);
        file << account.accountNumber << ',' << account.customerSerial << ','
             << (customerName == customerNames.end() ? "Unknown customer" : customerName->second) << ','
             << account.accountType << ',' << account.balance << ','
             << (account.active ? "Active" : "Closed") << '\n';
    }
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << rowCount << " account(s) to " << path << ".\n";
    return true;
}

bool exportAccountsCsv()
{
    return writeAccountsCsv(readAccounts(), "data/account_register.csv");
}

bool exportFilteredAccountsCsv()
{
    int statusFilter;
    cout << "1. All accounts\n2. Active accounts\n3. Closed accounts\n";
    if (!readint("Account status: ", statusFilter, 1, 3))
        return false;

    vector<AccountRecord> filtered;
    for (const AccountRecord &account : readAccounts())
        if (statusFilter == 1 ||
            (statusFilter == 2 && account.active) ||
            (statusFilter == 3 && !account.active))
            filtered.push_back(account);
    return writeAccountsCsv(filtered, "data/filtered_account_register.csv");
}

bool exportCustomerAccountsCsv()
{
    int customerSerial;
    if (!readint("Customer ID: ", customerSerial, 1, 2147483647))
        return false;
    if (!customerExists(customerSerial))
    {
        cout << "Customer ID was not found.\n";
        return false;
    }

    vector<AccountRecord> customerAccounts;
    for (const AccountRecord &account : readAccounts())
        if (account.customerSerial == customerSerial)
            customerAccounts.push_back(account);

    const string path = "data/customer_" + to_string(customerSerial) + "_account_register.csv";
    return writeAccountsCsv(customerAccounts, path);
}

static void openAccount()
{
    int customerSerial, typeChoice;
    heading("|| OPEN BANK ACCOUNT ||");
    if (!readint("Customer serial number: ", customerSerial, 1, 1000000))
        return;
    if (!customerExists(customerSerial))
    {
        cout << "Customer serial number was not found.\n";
        ps();
        return;
    }

    if (!readint("Account type (1 Savings, 2 Current): ", typeChoice, 1, 2))
        return;

    vector<AccountRecord> accounts = readAccounts();
    int nextNumber = 100001;
    for (const AccountRecord &account : accounts)
        if (account.accountNumber >= nextNumber)
        {
            if (account.accountNumber == numeric_limits<int>::max())
            {
                cout << "No more account numbers are available.\n";
                ps();
                return;
            }
            nextNumber = account.accountNumber + 1;
        }

    AccountRecord account{nextNumber, customerSerial,
                          typeChoice == 1 ? "Savings" : "Current", 0.0, true};
    accounts.push_back(account);
    if (!saveAccounts(accounts))
    {
        cout << "Unable to save account. Check the data folder.\n";
        ps();
        return;
    }

    cout << "Account opened successfully. Account number: " << account.accountNumber << '\n';
    ps();
}

static void listAccounts()
{
    heading("|| BANK ACCOUNTS ||");
    vector<AccountRecord> accounts = readAccounts();
    const map<int, string> customerNames = customerNamesBySerial();
    sort(accounts.begin(), accounts.end(),
         [](const AccountRecord &left, const AccountRecord &right)
         { return left.accountNumber < right.accountNumber; });
    if (accounts.empty())
        cout << "No accounts have been opened yet.\n";
    else
    {
        int statusFilter;
        cout << "1. All accounts\n2. Active accounts\n3. Closed accounts\n";
        if (!readint("Show: ", statusFilter, 1, 3))
        {
            ps();
            return;
        }
        vector<AccountRecord> visibleAccounts;
        for (const AccountRecord &account : accounts)
            if (statusFilter == 1 ||
                (statusFilter == 2 && account.active) ||
                (statusFilter == 3 && !account.active))
                visibleAccounts.push_back(account);
        if (visibleAccounts.empty())
        {
            cout << "No accounts match that status.\n";
            ps();
            return;
        }
        cout << left << setw(14) << "ACCOUNT" << setw(14) << "CUSTOMER SN"
             << setw(24) << "CUSTOMER NAME" << setw(14) << "TYPE"
             << setw(14) << "BALANCE" << "STATUS\n";
        line();
        cout << fixed << setprecision(2);
        for (const AccountRecord &account : visibleAccounts)
        {
            const auto customerName = customerNames.find(account.customerSerial);
            cout << left << setw(14) << account.accountNumber << setw(14) << account.customerSerial
                 << setw(24) << (customerName == customerNames.end() ? "Unknown customer" : customerName->second)
                 << setw(14) << account.accountType << setw(14) << account.balance
                 << (account.active ? "Active" : "Closed") << '\n';
        }
    }
    ps();
}

static void searchAccount()
{
    int number;
    if (!readint("Account number: ", number, 1, 2147483647))
        return;
    AccountRecord account;
    if (!findAccount(number, account))
    {
        cout << "Account was not found.\n";
        ps();
        return;
    }

    const map<int, string> customerNames = customerNamesBySerial();
    const auto customerName = customerNames.find(account.customerSerial);
    cout << "Account number : " << account.accountNumber << '\n'
         << "Customer SN    : " << account.customerSerial << '\n'
         << "Customer name  : "
         << (customerName == customerNames.end() ? "Unknown customer" : customerName->second) << '\n'
         << "Type           : " << account.accountType << '\n'
         << fixed << setprecision(2) << "Balance        : " << account.balance << '\n'
         << "Status         : " << (account.active ? "Active" : "Closed") << '\n';
    ps();
}

static void closeAccount()
{
    int number;
    if (!readint("Account number to close: ", number, 1, 2147483647))
        return;

    vector<AccountRecord> accounts = readAccounts();
    auto found = accounts.end();
    for (auto it = accounts.begin(); it != accounts.end(); ++it)
        if (it->accountNumber == number && it->active)
        {
            found = it;
            break;
        }

    if (found == accounts.end())
    {
        cout << "Active account was not found.\n";
        ps();
        return;
    }
    if (found->balance > 0.005)
    {
        cout << "An account must have a zero balance before it can be closed.\n";
        ps();
        return;
    }

    const map<int, string> customerNames = customerNamesBySerial();
    const auto customerName = customerNames.find(found->customerSerial);
    cout << "Account " << found->accountNumber << " | Customer " << found->customerSerial
         << " (" << (customerName == customerNames.end() ? "Unknown customer" : customerName->second)
         << ") | " << found->accountType << " | Balance: " << fixed << setprecision(2)
         << found->balance << '\n';

    bool confirmed;
    if (!readconfirmation("Close account " + to_string(number) + "? (Y/N): ", confirmed))
        return;
    if (!confirmed)
    {
        cout << "Account closure cancelled.\n";
        ps();
        return;
    }

    found->active = false;
    if (!saveAccounts(accounts))
        cout << "Unable to save account changes.\n";
    else
        cout << "Account closed successfully.\n";
    ps();
}

void accountmanagement()
{
    int choice;
    do
    {
        heading("|| ACCOUNT MANAGEMENT ||");
        cout << "1. Open account\n2. View all accounts\n3. Search account\n"
             << "4. Close account\n5. Back\n";
        if (!readint("Select an option: ", choice, 1, 5))
            return;
        if (choice == 1)
            openAccount();
        else if (choice == 2)
            listAccounts();
        else if (choice == 3)
            searchAccount();
        else if (choice == 4)
            closeAccount();
    } while (choice != 5);
}
