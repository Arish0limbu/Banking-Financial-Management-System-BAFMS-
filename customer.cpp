#include <iostream>
#include <algorithm>
#include <vector>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <cstdio>
#include <windows.h>

#include "include/account.h"
#include "include/customer.h"
#include "include/design.h"
#include "include/loan.h"
#include "include/security.h"
#include "include/transaction.h"

using namespace std;

void readcustomerfile()
{
    string path;

    path += "data/customer.txt";

    ifstream file(path);

    if (file.is_open())
    {
        file.close();
    }
    else
    {
        ofstream newfile(path);
    }
}

bool validname(string name)
{
    if (name.empty() || name.size() > 29 || name[0] == ' ' || name.back() == ' ')
        return false;

    bool space = false;
    int words = 1;

    for (char ch : name)
    {
        if (isalpha(static_cast<unsigned char>(ch)))
        {
            space = false;
        }
        else if (ch == ' ')
        {
            if (space)
                return false;

            space = true;
            words++;
        }
        else
        {
            return false;
        }
    }

    return words >= 2;
}

string formatname(string name)
{
    bool first = true;

    for (char &ch : name)
    {
        if (ch == ' ')
        {
            first = true;
        }
        else
        {
            if (first)
                ch = toupper(static_cast<unsigned char>(ch));
            else
                ch = tolower(static_cast<unsigned char>(ch));

            first = false;
        }
    }

    return name;
}

string lowercase(string text)
{
    transform(text.begin(), text.end(), text.begin(),
              [](unsigned char ch)
              {
                  return tolower(ch);
              });

    return text;
}

bool validage(int age)
{
    if (age < 18 || age > 90)
    {
        return false;
    }

    return true;
}

bool validaddress(string address)
{

    if (address.empty() || address.size() > 37)
        return false;

    if (address.front() == ' ' || address.back() == ' ')
        return false;

    for (int i = 0; i < address.length(); i++)
    {
        if (address[i] == ' ' && address[i + 1] == ' ')
            return false;
    }

    int commaCount = 0;

    for (char ch : address)
    {
        if (ch == ',')
            commaCount++;
    }

    if (commaCount != 2)
        return false;

    int firstComma = address.find(',');
    int secondComma = address.find(',', firstComma + 1);

    string cityWard = address.substr(0, firstComma);
    string district = address.substr(firstComma + 1, secondComma - firstComma - 1);
    string country = address.substr(secondComma + 1);

    if (cityWard.empty() || district.empty() || country.empty())
        return false;

    auto trim = [](string &s)
    {
        while (!s.empty() && s.front() == ' ')
            s.erase(s.begin());

        while (!s.empty() && s.back() == ' ')
            s.pop_back();
    };

    trim(cityWard);
    trim(district);
    trim(country);

    if (cityWard.empty() || district.empty() || country.empty())
        return false;

    int hyphen = cityWard.find('-');

    if (hyphen == string::npos || hyphen == 0 || hyphen == cityWard.length() - 1)
        return false;

    string city = cityWard.substr(0, hyphen);
    string ward = cityWard.substr(hyphen + 1);
    if (city.empty() || city.front() == ' ' || city.back() == ' ')
        return false;

    bool previousSpace = false;

    for (char ch : city)
    {
        if (isalpha(static_cast<unsigned char>(ch)))
            previousSpace = false;
        else if (ch == ' ')
        {
            if (previousSpace)
                return false;

            previousSpace = true;
        }
        else
            return false;
    }

    if (ward.empty())
        return false;

    for (char ch : ward)
    {
        if (!isdigit(static_cast<unsigned char>(ch)))
            return false;
    }

    string parts[] = {district, country};

    for (string part : parts)
    {
        if (part.empty())
            return false;

        previousSpace = false;

        for (char ch : part)
        {
            if (isalpha(static_cast<unsigned char>(ch)))
                previousSpace = false;
            else if (ch == ' ')
            {
                if (previousSpace)
                    return false;

                previousSpace = true;
            }
            else
                return false;
        }
    }

    return true;
}

bool validgmail(string gmail)
{
    if (gmail.empty() || gmail.size() > 24 || gmail.find(' ') != string::npos)
        return false;

    if (gmail.find('@') == string::npos || gmail.find('@') != gmail.rfind('@'))
        return false;

    size_t at = gmail.find('@');

    if (at == 0 || gmail.substr(at) != "@gmail.com")
        return false;

    if (gmail[0] == '.' || gmail[at - 1] == '.')
        return false;

    if (gmail.find("..") != string::npos)
        return false;

    for (size_t i = 0; i < at; i++)
    {
        char ch = gmail[i];

        if (!isalnum(static_cast<unsigned char>(ch)) && ch != '.' &&
            ch != '_' && ch != '%' && ch != '+' && ch != '-')
            return false;
    }

    return true;
}

struct Customer
{
    int sn;
    string name;
    int age;
    string address;
    string phone;
    string gmail;
};

struct CustomerCredential
{
    int customerSerial;
    string password;
};

bool validphone(string phone);
bool readCustomerLine(const string &line, Customer &c);

static bool validCustomerPassword(const string &password)
{
    if (password.size() < 8 || password.find('|') != string::npos)
        return false;
    for (unsigned char ch : password)
        if (ch < 32 || ch > 126)
            return false;
    return true;
}

static bool readCustomerCredentials(vector<CustomerCredential> &credentials)
{
    credentials.clear();
    const string path = "data/customer_credentials.txt";
    ifstream file(path);
    if (!file.is_open())
    {
        errno = 0;
        FILE *probe = fopen(path.c_str(), "rb");
        if (probe)
        {
            fclose(probe);
            return false;
        }
        return errno == ENOENT;
    }

    string row;
    while (getline(file, row))
    {
        const size_t separator = row.find('|');
        if (separator == string::npos || row.find('|', separator + 1) != string::npos)
            return false;

        int customerSerial = 0;
        try
        {
            const string serialText = row.substr(0, separator);
            size_t consumed = 0;
            customerSerial = stoi(serialText, &consumed);
            if (consumed != serialText.size())
                return false;
        }
        catch (...)
        {
            return false;
        }

        const string password = row.substr(separator + 1);
        if (customerSerial <= 0 || !validCustomerPassword(password))
            return false;
        for (const CustomerCredential &credential : credentials)
            if (credential.customerSerial == customerSerial)
                return false;
        credentials.push_back({customerSerial, password});
    }
    return !file.bad();
}

static bool writeCustomerCredentials(const vector<CustomerCredential> &credentials)
{
    for (size_t i = 0; i < credentials.size(); ++i)
    {
        if (credentials[i].customerSerial <= 0 || !validCustomerPassword(credentials[i].password))
            return false;
        for (size_t j = 0; j < i; ++j)
            if (credentials[j].customerSerial == credentials[i].customerSerial)
                return false;
    }

    vector<CustomerCredential> ordered = credentials;
    sort(ordered.begin(), ordered.end(),
         [](const CustomerCredential &left, const CustomerCredential &right)
         { return left.customerSerial < right.customerSerial; });

    ofstream file("data/customer_credentials.txt", ios::trunc);
    if (!file.is_open())
        return false;
    for (const CustomerCredential &credential : ordered)
        file << credential.customerSerial << '|' << credential.password << '\n';
    file.flush();
    if (!file.good())
        return false;
    file.close();
    return !file.fail();
}

static bool saveCustomerPassword(int customerSerial, const string &password)
{
    vector<CustomerCredential> credentials;
    if (!readCustomerCredentials(credentials))
        return false;

    for (CustomerCredential &credential : credentials)
        if (credential.customerSerial == customerSerial)
        {
            credential.password = password;
            return writeCustomerCredentials(credentials);
        }
    credentials.push_back({customerSerial, password});
    return writeCustomerCredentials(credentials);
}

static bool removeCustomerPassword(int customerSerial, string &removedPassword, bool &hadPassword)
{
    vector<CustomerCredential> credentials;
    if (!readCustomerCredentials(credentials))
        return false;
    auto credential = find_if(credentials.begin(), credentials.end(),
                               [customerSerial](const CustomerCredential &item)
                               { return item.customerSerial == customerSerial; });
    if (credential == credentials.end())
    {
        hadPassword = false;
        return true;
    }

    removedPassword = credential->password;
    hadPassword = true;
    credentials.erase(credential);
    return writeCustomerCredentials(credentials);
}

bool customerExists(int customerSerial)
{
    if (customerSerial <= 0)
        return false;
    ifstream file("data/customer.txt");
    string row;
    while (getline(file, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer) && customer.sn == customerSerial)
            return true;
    }
    return false;
}

map<int, string> customerNamesBySerial()
{
    map<int, string> names;
    ifstream file("data/customer.txt");
    string row;
    while (getline(file, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer))
            names.emplace(customer.sn, customer.name);
    }
    return names;
}

CustomerAuthentication authenticateCustomer(const string &id,
                                            const string &password,
                                            int &customerSerial)
{
    if (id.empty() || !all_of(id.begin(), id.end(),
                              [](unsigned char ch)
                              { return isdigit(ch); }))
        return CustomerAuthentication::InvalidCredentials;

    int enteredSerial = 0;
    try
    {
        size_t consumed = 0;
        enteredSerial = stoi(id, &consumed);
        if (consumed != id.size() || enteredSerial <= 0)
            return CustomerAuthentication::InvalidCredentials;
    }
    catch (...)
    {
        return CustomerAuthentication::InvalidCredentials;
    }

    vector<CustomerCredential> credentials;
    if (!readCustomerCredentials(credentials))
        return CustomerAuthentication::StorageError;

    if (!customerExists(enteredSerial))
        return CustomerAuthentication::InvalidCredentials;

    const auto credential = find_if(credentials.begin(), credentials.end(),
                                     [enteredSerial](const CustomerCredential &item)
                                     { return item.customerSerial == enteredSerial; });
    if (credential == credentials.end())
        return CustomerAuthentication::LoginNotConfigured;
    if (credential->password != password)
        return CustomerAuthentication::InvalidCredentials;

    customerSerial = enteredSerial;
    return CustomerAuthentication::Authenticated;
}

static string csvCell(const string &value)
{
    string escaped = "\"";
    for (char ch : value)
    {
        if (ch == '\"')
            escaped += '\"';
        escaped += ch;
    }
    escaped += '\"';
    return escaped;
}

static bool validYearMonth(const string &value);

bool exportCustomerStatement(int customerSerial)
{
    if (customerSerial <= 0 || !customerExists(customerSerial))
        return false;

    set<int> customerAccounts;
    map<int, string> accountTypes;
    map<int, double> runningBalances;
    for (const AccountRecord &account : readAccounts())
        if (account.customerSerial == customerSerial)
        {
            customerAccounts.insert(account.accountNumber);
            accountTypes[account.accountNumber] = account.accountType;
            runningBalances[account.accountNumber] = 0.0;
        }

    vector<TransactionRecord> transactions = readTransactions();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId < right.transactionId; });

    const string path = "data/customer_statement_" + to_string(customerSerial) + ".csv";
    ofstream file(path, ios::trunc);
    if (!file.is_open())
        return false;

    file << "transaction_id,timestamp,type,account_number,counterparty_account,account_type,direction,amount,balance_after\n";
    file << fixed << setprecision(2);
    size_t exportedRows = 0;
    for (const TransactionRecord &transaction : transactions)
    {
        auto writeRow = [&](int accountNumber, const string &direction, double balanceAfter)
        {
            const int counterparty = direction == "DEBIT"
                                         ? transaction.toAccount
                                         : transaction.fromAccount;
            file << transaction.transactionId << ',' << csvCell(transaction.timestamp) << ','
                 << csvCell(transaction.type) << ',' << accountNumber << ','
                 << (counterparty == 0 ? "-" : to_string(counterparty)) << ','
                 << csvCell(accountTypes.at(accountNumber)) << ',' << direction << ','
                 << transaction.amount << ',' << balanceAfter << '\n';
            ++exportedRows;
        };

        if (customerAccounts.count(transaction.fromAccount) != 0)
        {
            runningBalances[transaction.fromAccount] -= transaction.amount;
            writeRow(transaction.fromAccount, "DEBIT", runningBalances[transaction.fromAccount]);
        }
        if (customerAccounts.count(transaction.toAccount) != 0)
        {
            runningBalances[transaction.toAccount] += transaction.amount;
            writeRow(transaction.toAccount, "CREDIT", runningBalances[transaction.toAccount]);
        }
    }
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << exportedRows << " statement row(s) to " << path << ".\n";
    return true;
}

bool exportFilteredCustomerStatement(int customerSerial)
{
    if (customerSerial <= 0 || !customerExists(customerSerial))
        return false;

    set<int> customerAccounts;
    map<int, string> accountTypes;
    map<int, double> runningBalances;
    for (const AccountRecord &account : readAccounts())
        if (account.customerSerial == customerSerial)
        {
            customerAccounts.insert(account.accountNumber);
            accountTypes[account.accountNumber] = account.accountType;
            runningBalances[account.accountNumber] = 0.0;
        }
    if (customerAccounts.empty())
    {
        cout << "No account is linked to your customer ID yet.\n";
        return false;
    }

    cout << "Your accounts (enter 0 for all): ";
    for (int accountNumber : customerAccounts)
        cout << accountNumber << ' ';
    cout << '\n';
    int selectedAccount;
    if (!readint("Account number: ", selectedAccount, 0, 2147483647))
        return false;
    if (selectedAccount != 0 && customerAccounts.count(selectedAccount) == 0)
    {
        cout << "That account is not linked to your customer ID.\n";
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
    cout << "End month (YYYY-MM, blank for any): ";
    string endMonth;
    if (!getline(cin, endMonth))
        return false;
    if ((!startMonth.empty() && !validYearMonth(startMonth)) ||
        (!endMonth.empty() && !validYearMonth(endMonth)) ||
        (!startMonth.empty() && !endMonth.empty() && endMonth < startMonth))
    {
        cout << "Enter valid YYYY-MM months and make sure the end is not before the start.\n";
        return false;
    }

    const string accountScope = selectedAccount == 0
                                    ? "all your accounts"
                                    : "account " + to_string(selectedAccount);
    const string typeNames[] = {"all activity", "deposits", "withdrawals", "transfers", "loan payments"};
    cout << "Exporting " << typeNames[typeFilter - 1] << " for " << accountScope
         << " from " << (startMonth.empty() ? "any month" : startMonth)
         << " through " << (endMonth.empty() ? "any month" : endMonth) << ".\n";

    vector<TransactionRecord> transactions = readTransactions();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId < right.transactionId; });
    const string path = "data/customer_statement_" + to_string(customerSerial) + "_filtered.csv";
    ofstream file(path, ios::trunc);
    if (!file.is_open())
        return false;
    file << "transaction_id,timestamp,type,account_number,counterparty_account,account_type,direction,amount,balance_after\n";
    file << fixed << setprecision(2);
    size_t exportedRows = 0;

    for (const TransactionRecord &transaction : transactions)
    {
        const bool typeMatches = typeFilter == 1 ||
                                 (typeFilter == 2 && transaction.type == "DEPOSIT") ||
                                 (typeFilter == 3 && transaction.type == "WITHDRAWAL") ||
                                 (typeFilter == 4 && transaction.type == "TRANSFER") ||
                                 (typeFilter == 5 && transaction.type == "LOAN_PAYMENT");
        const bool monthMatches =
            (startMonth.empty() || (transaction.timestamp != "unknown" &&
                                    transaction.timestamp.substr(0, 7) >= startMonth)) &&
            (endMonth.empty() || (transaction.timestamp != "unknown" &&
                                  transaction.timestamp.substr(0, 7) <= endMonth));
        const bool matchesFilters = typeMatches && monthMatches;

        auto writeRow = [&](int accountNumber, const string &direction)
        {
            const double amount = transaction.amount;
            runningBalances[accountNumber] += direction == "CREDIT" ? amount : -amount;
            if (selectedAccount != 0 && selectedAccount != accountNumber)
                return;
            if (!matchesFilters)
                return;
            const int counterparty = direction == "DEBIT"
                                         ? transaction.toAccount
                                         : transaction.fromAccount;
            file << transaction.transactionId << ',' << csvCell(transaction.timestamp) << ','
                 << csvCell(transaction.type) << ',' << accountNumber << ','
                 << (counterparty == 0 ? "-" : to_string(counterparty)) << ','
                 << csvCell(accountTypes.at(accountNumber)) << ',' << direction << ','
                 << amount << ',' << runningBalances[accountNumber] << '\n';
            ++exportedRows;
        };

        if (customerAccounts.count(transaction.fromAccount) != 0)
            writeRow(transaction.fromAccount, "DEBIT");
        if (customerAccounts.count(transaction.toAccount) != 0)
            writeRow(transaction.toAccount, "CREDIT");
    }

    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    if (exportedRows == 0)
        cout << "No transactions matched the selected account, type, and month filters.\n";
    cout << "Exported " << exportedRows << " statement row(s) to " << path << ".\n";
    return true;
}

bool exportCustomerRecordsCsv()
{
    ifstream source("data/customer.txt");
    if (!source.is_open())
        return false;

    vector<Customer> customers;
    string row;
    while (getline(source, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer))
            customers.push_back(customer);
    }
    if (source.bad())
        return false;

    const size_t rowCount = customers.size();
    sort(customers.begin(), customers.end(),
         [](const Customer &left, const Customer &right)
         { return left.sn < right.sn; });
    ofstream file("data/customer_records.csv", ios::trunc);
    if (!file.is_open())
        return false;

    file << "customer_id,name,age,address,phone,email\n";
    for (const Customer &customer : customers)
        file << customer.sn << ',' << csvCell(customer.name) << ',' << customer.age << ','
             << csvCell(customer.address) << ',' << csvCell(customer.phone) << ','
             << csvCell(customer.gmail) << '\n';
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << rowCount << " customer record(s) to data/customer_records.csv.\n";
    return true;
}

bool setupCustomerLogin(int customerSerial)
{
    if (!customerExists(customerSerial))
    {
        cout << "Customer ID was not found.\n";
        return false;
    }

    const string password = readPassword("Set customer password (at least 8 characters): ");
    if (!cin)
        return false;
    if (!validCustomerPassword(password))
    {
        cout << "Use at least 8 printable characters and do not include |.\n";
        return false;
    }
    const string confirmation = readPassword("Confirm customer password: ");
    if (!cin)
        return false;
    if (password != confirmation)
    {
        cout << "The passwords did not match.\n";
        return false;
    }
    if (!saveCustomerPassword(customerSerial, password))
    {
        cout << "Unable to save customer login details.\n";
        return false;
    }
    cout << "Customer login is ready. Share the customer ID and password with the customer.\n";
    return true;
}

bool configureCustomerLogin()
{
    int customerSerial;
    if (!readint("Customer ID (serial number): ", customerSerial, 1, 2147483647))
        return false;
    return setupCustomerLogin(customerSerial);
}

bool changeCustomerPassword(int customerSerial)
{
    vector<CustomerCredential> credentials;
    if (!readCustomerCredentials(credentials))
    {
        cout << "Customer login storage could not be read.\n";
        return false;
    }
    auto credential = find_if(credentials.begin(), credentials.end(),
                              [customerSerial](const CustomerCredential &item)
                              { return item.customerSerial == customerSerial; });
    if (credential == credentials.end())
    {
        cout << "Customer login was not found. Contact the administrator.\n";
        return false;
    }

    const string currentPassword = readPassword("Current password: ");
    if (!cin)
        return false;
    if (currentPassword != credential->password)
    {
        cout << "Current password did not match.\n";
        return false;
    }

    const string newPassword = readPassword("New password (at least 8 characters): ");
    if (!cin)
        return false;
    if (!validCustomerPassword(newPassword))
    {
        cout << "Use at least 8 printable characters and do not include |.\n";
        return false;
    }
    if (newPassword == currentPassword)
    {
        cout << "Choose a password different from the current one.\n";
        return false;
    }
    const string confirmation = readPassword("Confirm new password: ");
    if (!cin)
        return false;
    if (newPassword != confirmation)
    {
        cout << "The passwords did not match.\n";
        return false;
    }
    if (!saveCustomerPassword(customerSerial, newPassword))
    {
        cout << "Unable to save the new password.\n";
        return false;
    }
    cout << "Customer password changed successfully.\n";
    return true;
}

static void showCustomerProfile(int customerSerial)
{
    ifstream file("data/customer.txt");
    string row;
    while (getline(file, row))
    {
        Customer customer{};
        if (!readCustomerLine(row, customer) || customer.sn != customerSerial)
            continue;
        cout << "Customer ID : " << customer.sn << '\n'
             << "Name        : " << customer.name << '\n'
             << "Age         : " << customer.age << '\n'
             << "Address     : " << customer.address << '\n'
             << "Phone       : " << customer.phone << '\n'
             << "Email       : " << customer.gmail << '\n';
        return;
    }
    cout << "Customer profile could not be found. Contact the administrator.\n";
}

static void showCustomerAccounts(int customerSerial)
{
    vector<AccountRecord> accounts;
    for (const AccountRecord &account : readAccounts())
        if (account.customerSerial == customerSerial)
            accounts.push_back(account);
    sort(accounts.begin(), accounts.end(),
         [](const AccountRecord &left, const AccountRecord &right)
         { return left.accountNumber < right.accountNumber; });

    if (accounts.empty())
    {
        cout << "No account has been opened for your customer ID yet.\n";
        return;
    }

    int activeCount = 0;
    double activeBalance = 0.0;
    cout << left << setw(14) << "ACCOUNT" << setw(14) << "TYPE"
         << setw(16) << "BALANCE" << "STATUS\n";
    line();
    cout << fixed << setprecision(2);
    for (const AccountRecord &account : accounts)
    {
        cout << left << setw(14) << account.accountNumber << setw(14) << account.accountType
             << setw(16) << account.balance << (account.active ? "Active" : "Closed") << '\n';
        if (account.active)
        {
            ++activeCount;
            activeBalance += account.balance;
        }
    }
    cout << "Active accounts: " << activeCount << " | Combined active balance: "
         << activeBalance << '\n';
}

static bool validYearMonth(const string &value)
{
    if (value.size() != 7 || value[4] != '-')
        return false;
    for (size_t i = 0; i < value.size(); ++i)
        if (i != 4 && !isdigit(static_cast<unsigned char>(value[i])))
            return false;
    const int year = stoi(value.substr(0, 4));
    const int month = stoi(value.substr(5, 2));
    return year > 0 && month >= 1 && month <= 12;
}

static void showCustomerTransactions(int customerSerial)
{
    set<int> customerAccounts;
    for (const AccountRecord &account : readAccounts())
        if (account.customerSerial == customerSerial)
            customerAccounts.insert(account.accountNumber);
    if (customerAccounts.empty())
    {
        cout << "No account is linked to your customer ID yet.\n";
        return;
    }

    int selectedAccount = 0;
    if (customerAccounts.size() > 1)
    {
        cout << "Your accounts (enter 0 to view all): ";
        for (int accountNumber : customerAccounts)
            cout << accountNumber << ' ';
        cout << '\n';
        if (!readint("Account number: ", selectedAccount, 0, 2147483647))
            return;
        if (selectedAccount != 0 && customerAccounts.count(selectedAccount) == 0)
        {
            cout << "That account is not linked to your customer ID.\n";
            return;
        }
    }

    int typeFilter;
    cout << "1. All activity\n2. Deposits\n3. Withdrawals\n4. Transfers\n5. Loan payments\n";
    if (!readint("Transaction type: ", typeFilter, 1, 5))
        return;
    const string typeNames[] = {"all activity", "deposits", "withdrawals", "transfers", "loan payments"};
    const string accountScope = selectedAccount == 0
                                    ? "all your accounts"
                                    : "account " + to_string(selectedAccount);
    cout << "Start month (YYYY-MM, blank for any): ";
    string startMonth;
    if (!getline(cin, startMonth))
        return;
    cout << "End month (YYYY-MM, blank for any): ";
    string endMonth;
    if (!getline(cin, endMonth))
        return;
    if ((!startMonth.empty() && !validYearMonth(startMonth)) ||
        (!endMonth.empty() && !validYearMonth(endMonth)) ||
        (!startMonth.empty() && !endMonth.empty() && endMonth < startMonth))
    {
        cout << "Enter valid YYYY-MM months and make sure the end is not before the start.\n";
        return;
    }
    cout << "Showing " << typeNames[typeFilter - 1] << " for " << accountScope;
    cout << " from " << (startMonth.empty() ? "any month" : startMonth)
         << " through " << (endMonth.empty() ? "any month" : endMonth);
    cout << ".\n";

    vector<TransactionRecord> transactions = readTransactions();
    sort(transactions.begin(), transactions.end(),
         [](const TransactionRecord &left, const TransactionRecord &right)
         { return left.transactionId > right.transactionId; });
    bool found = false;
    cout << left << setw(8) << "ID" << setw(18) << "TYPE" << setw(18) << "FROM"
         << setw(18) << "TO" << setw(14) << "AMOUNT" << "DATE / TIME\n";
    line();
    cout << fixed << setprecision(2);
    for (const TransactionRecord &transaction : transactions)
    {
        const bool fromCustomer = selectedAccount == 0
                                      ? customerAccounts.count(transaction.fromAccount) != 0
                                      : transaction.fromAccount == selectedAccount;
        const bool toCustomer = selectedAccount == 0
                                    ? customerAccounts.count(transaction.toAccount) != 0
                                    : transaction.toAccount == selectedAccount;
        if (!fromCustomer && !toCustomer)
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

        const string from = transaction.fromAccount == 0 ? "-" :
                            (fromCustomer ? to_string(transaction.fromAccount) : "Other account");
        const string to = transaction.toAccount == 0 ? "-" :
                          (toCustomer ? to_string(transaction.toAccount) : "Other account");
        cout << left << setw(8) << transaction.transactionId << setw(18) << transaction.type
             << setw(18) << from << setw(18) << to << setw(14) << transaction.amount
             << transaction.timestamp << '\n';
        found = true;
    }
    if (!found)
    {
        cout << "No " << typeNames[typeFilter - 1] << " were found for " << accountScope;
        if (!startMonth.empty() || !endMonth.empty())
            cout << " from " << (startMonth.empty() ? "any month" : startMonth)
                 << " through " << (endMonth.empty() ? "any month" : endMonth);
        cout << ".\n";
    }
}

static void showCustomerLoans(int customerSerial)
{
    vector<LoanRecord> loans;
    for (const LoanRecord &loan : readLoans())
        if (loan.customerSerial == customerSerial)
            loans.push_back(loan);
    sort(loans.begin(), loans.end(),
         [](const LoanRecord &left, const LoanRecord &right)
         { return left.loanId < right.loanId; });

    if (loans.empty())
    {
        cout << "No loan applications are linked to your customer ID.\n";
        return;
    }
    cout << left << setw(8) << "ID" << setw(14) << "PRINCIPAL"
         << setw(10) << "RATE %" << setw(8) << "MONTHS" << setw(14) << "PAID"
         << setw(14) << "MONTHLY EST." << setw(16) << "OUTSTANDING" << "STATUS\n";
    line();
    cout << fixed << setprecision(2);
    double approvedMonthlyPaymentTotal = 0.0;
    for (const LoanRecord &loan : loans)
    {
        double monthlyPayment = 0.0;
        const bool hasEstimate = estimateLoanMonthlyPayment(loan, monthlyPayment);
        if (loan.status == "Approved" && hasEstimate)
            approvedMonthlyPaymentTotal += monthlyPayment;
        cout << left << setw(8) << loan.loanId << setw(14) << loan.principal
             << setw(10) << loan.annualRate << setw(8) << loan.termMonths
             << setw(14) << loan.amountPaid << setw(14) << monthlyPayment
             << setw(16) << loanOutstandingBalance(loan) << loan.status << '\n';
    }
    cout << "Approved loans' estimated monthly payment total: "
         << approvedMonthlyPaymentTotal << '\n';
}

void customerPortal(int customerSerial)
{
    int choice;
    do
    {
        heading("|| CUSTOMER PORTAL ||");
        cout << "1. View my profile\n2. View my accounts\n"
             << "3. View my transaction history\n4. View my loan applications\n"
             << "5. Apply for a loan\n6. Change my password\n"
             << "7. Estimate a loan payment\n8. Export my statement to CSV\n"
             << "9. Export a filtered statement\n10. Logout\n";
        if (!readint("Select an option: ", choice, 1, 10))
            return;
        if (choice == 1)
        {
            showCustomerProfile(customerSerial);
            ps();
        }
        else if (choice == 2)
        {
            showCustomerAccounts(customerSerial);
            ps();
        }
        else if (choice == 3)
        {
            showCustomerTransactions(customerSerial);
            ps();
        }
        else if (choice == 4)
        {
            showCustomerLoans(customerSerial);
            ps();
        }
        else if (choice == 5)
            applyForCustomerLoan(customerSerial);
        else if (choice == 6)
        {
            heading("|| CHANGE CUSTOMER PASSWORD ||");
            changeCustomerPassword(customerSerial);
            ps();
        }
        else if (choice == 7)
            estimateCustomerLoan();
        else if (choice == 8)
        {
            heading("|| EXPORT CUSTOMER STATEMENT ||");
            if (exportCustomerStatement(customerSerial))
                cout << "Statement saved to data/customer_statement_"
                     << customerSerial << ".csv\n";
            else
                cout << "Unable to save the statement. Check the data folder.\n";
            ps();
        }
        else if (choice == 9)
        {
            heading("|| EXPORT FILTERED STATEMENT ||");
            if (exportFilteredCustomerStatement(customerSerial))
                cout << "Filtered statement saved to data/customer_statement_"
                     << customerSerial << "_filtered.csv\n";
            else
                cout << "Unable to export the filtered statement. Check the selected filters and data folder.\n";
            ps();
        }
    } while (choice != 10);
    cout << "You have been logged out.\n";
}

static bool customerNameLess(const Customer &a, const Customer &b)
{
    const string leftName = lowercase(a.name);
    const string rightName = lowercase(b.name);
    if (leftName == rightName)
        return a.sn < b.sn;
    return leftName < rightName;
}

static bool writeCustomerFile(vector<Customer> customers)
{
    for (size_t i = 0; i < customers.size(); ++i)
    {
        const Customer &customer = customers[i];
        if (customer.sn <= 0 || !validname(customer.name) || !validage(customer.age) ||
            !validaddress(customer.address) || !validphone(customer.phone) ||
            !validgmail(customer.gmail))
            return false;

        for (size_t j = 0; j < i; ++j)
            if (customers[j].sn == customer.sn || customers[j].phone == customer.phone ||
                lowercase(customers[j].gmail) == lowercase(customer.gmail))
                return false;
    }

    sort(customers.begin(), customers.end(), customerNameLess);

    ofstream file("data/customer.txt", ios::trunc);
    if (!file.is_open())
        return false;

    fileheader(file, "|| CUSTOMER DETAILS ||");
    filesubheader(file, 1, "SN");
    filesubheader(file, 8, "CUSTOMER NAME");
    filesubheader(file, 1, "AGE");
    filesubheader(file, 1, "ADDRESS (City-Ward,District,Country)");
    filesubheader(file, 1, "PHONE NUMBER");
    filesubheader(file, 9, "GMAIL ");
    fileline(file);

    for (const Customer &customer : customers)
    {
        file << right << setw(3) << customer.sn << right << setw(2) << "|";
        file << left << setw(29) << customer.name << right << setw(1) << "|";
        file << right << setw(4) << customer.age << right << setw(2) << "|";
        file << left << setw(37) << customer.address << right << setw(2) << "|";
        file << left << setw(13) << customer.phone << right << setw(2) << "|";
        file << left << setw(24) << customer.gmail << right << setw(1) << "|" << '\n';
    }

    file.flush();
    if (!file.good())
        return false;
    file.close();
    return !file.fail();
}

static int nextCustomerSerial()
{
    ifstream file("data/customer.txt");
    string row;
    int highestSerial = 0;
    while (getline(file, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer))
            highestSerial = max(highestSerial, customer.sn);
    }
    if (highestSerial == numeric_limits<int>::max())
        return 0;
    return highestSerial + 1;
}

static string normalizeCustomerPhone(const string &input)
{
    size_t start = input.rfind("+977", 0) == 0 ? 4 : 0;
    string digits;
    for (size_t i = start; i < input.size(); ++i)
    {
        unsigned char ch = static_cast<unsigned char>(input[i]);
        if (isdigit(ch))
            digits.push_back(static_cast<char>(ch));
        else if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n' &&
                 ch != '-' && ch != '(' && ch != ')')
            return "";
    }

    if (start == 0 && digits.size() == 13 && digits.compare(0, 3, "977") == 0)
        digits.erase(0, 3);
    return digits;
}

static bool customerPhoneExists(const string &phone, int exceptSerial = 0)
{
    const string normalizedPhone = normalizeCustomerPhone(phone);
    if (normalizedPhone.empty())
        return false;
    ifstream file("data/customer.txt");
    string row;
    while (getline(file, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer) && customer.sn != exceptSerial &&
            customer.phone == normalizedPhone)
            return true;
    }
    return false;
}

static bool customerEmailExists(const string &gmail, int exceptSerial = 0)
{
    ifstream file("data/customer.txt");
    string row;
    while (getline(file, row))
    {
        Customer customer{};
        if (readCustomerLine(row, customer) && customer.sn != exceptSerial &&
            lowercase(customer.gmail) == lowercase(gmail))
            return true;
    }
    return false;
}

bool validphone(string phone)
{
    phone = normalizeCustomerPhone(phone);
    if (phone.length() != 10)
        return false;

    if (phone[0] != '9' || (phone[1] != '7' && phone[1] != '8'))
        return false;

    for (char ch : phone)
    {
        if (!isdigit(static_cast<unsigned char>(ch)))
            return false;
    }

    return true;
}

static bool filesave(string customername, string address, string gmail,
                     int age, const string &phone, int sn)
{
    vector<Customer> customers;
    string line;

    ifstream infile("data/customer.txt");
    if (!infile.is_open())
        return false;
    while (getline(infile, line))
    {
        Customer customer{};
        if (readCustomerLine(line, customer))
            customers.push_back(customer);
    }
    if (infile.bad())
        return false;
    customers.push_back({sn, customername, age, address, phone, gmail});
    return writeCustomerFile(customers);
}

void newcustomer()
{

    string customername, address, gmail, phoneText;
    char choice;
    int age, sn = 1;

    readcustomerfile();
    do
    {
        do
        {
            heading("|| Register Customer ||");
            cout << "Enter Information of customer." << endl;
            cout << "Full Name: ";
            if (!getline(cin >> ws, customername))
                return;
            customername = formatname(customername);

            if (validname(customername) == false)
            {
                footer("Invalid Name!. Re Enter the Name.");
                ps();
            }

        } while (validname(customername) == false);

        if (!readint("Age: ", age, 18, 90))
            return;

        do
        {

            cout << "Address (City-Ward no,District,Country): ";
            if (!getline(cin >> ws, address))
                return;
            if (validaddress(address) == false)
            {
                footer("Address is Invalid!. Re Enter as format.");
                ps();

                heading("|| Register Customer ||");
                cout << "Enter Information of customer." << endl;
                cout << "Full Name: " << customername << endl;
                cout << "Age: " << age << endl;
            }

        } while (validaddress(address) == false);

        do
        {
            cout << "Gmail: ";
            if (!getline(cin >> ws, gmail))
                return;
            if (validgmail(gmail) == false)
            {
                footer("Gmail is Invalid!. Re Enter.");
                ps();

                heading("|| Register Customer ||");
                cout << "Enter Information of customer." << endl;
                cout << "Full Name: " << customername << endl;
                cout << "Age: " << age << endl;
                cout << "Address (City-Ward no,District,Country): " << address << endl;
            }
            else if (customerEmailExists(gmail))
            {
                footer("That Gmail address already belongs to a customer.");
                ps();
            }
        } while (validgmail(gmail) == false || customerEmailExists(gmail));

        do
        {
            cout << "Phone Number: ";
            if (!getline(cin, phoneText))
                return;
            phoneText = normalizeCustomerPhone(phoneText);

            if (!validphone(phoneText))
            {
                footer("Use 10 local digits starting with 97 or 98; +977 and separators are accepted.");
                ps();

                heading("|| Register Customer ||");
                cout << "Enter Information of customer." << endl;
                cout << "Full Name: " << customername << endl;
                cout << "Age: " << age << endl;
                cout << "Address (City-Ward no, District, Country): " << address << endl;
                cout << "Gmail: " << gmail << endl;
            }
            else if (customerPhoneExists(phoneText))
            {
                footer("That phone number already belongs to a customer.");
                ps();
            }

        } while (!validphone(phoneText) || customerPhoneExists(phoneText));

        sn = nextCustomerSerial();
        if (sn == 0)
        {
            cout << "No more customer serial numbers are available.\n";
            ps();
            return;
        }
        if (!filesave(customername, address, gmail, age, phoneText, sn))
        {
            cout << "Unable to save customer details. Check the data folder.\n";
            ps();
            return;
        }

        bool configureLogin = false;
        if (readconfirmation("Set up a customer login now? (Y/N): ", configureLogin) && configureLogin)
        {
            setupCustomerLogin(sn);
            ps();
        }

        line();
        string choiceText;
        while (true)
        {
            cout << "Do you want add another customer? Enter Y for Yes or N for NO (Y/N): ";
            if (!getline(cin, choiceText))
                return;
            if (choiceText == "Y" || choiceText == "y" ||
                choiceText == "N" || choiceText == "n")
            {
                choice = choiceText[0];
                break;
            }
            cout << "Enter Y or N.\n";
        }
    } while (choice == 'Y' || choice == 'y');

}

void viewcustomer()
{
    ifstream file("data/customer.txt");
    heading("|| CUSTOMER DETAILS ||", 120);
    if (!file.is_open())
    {
        centertxt("Unable to open customer file.", 120);
    }
    else if (file.peek() == EOF)
    {
        centertxt("Customer file is empty.", 120);
    }
    else
    {

        string details;

        while (getline(file, details))
        {
            cout << details << endl;
        }

        if (file.bad())
            centertxt("Error reading customer file.", 120);
        else
            line(120);
    }
    ps();
}

void searchcustomer()
{
    int searchType, customerSerial = 0;
    string searchValue, nline;
    cls();
    heading("|| CUSTOMER SEARCH RESULT ||", 120);
    cout << "1. Customer ID\n2. Full name\n3. Phone number\n4. Email address\n";
    if (!readint("Search by: ", searchType, 1, 4))
        return;

    if (searchType == 1)
    {
        if (!readint("Customer ID: ", customerSerial, 1, 2147483647))
            return;
    }
    else
    {
        const string prompts[] = {"", "", "Full name: ", "Phone number: ", "Email address: "};
        cout << prompts[searchType];
        if (!getline(cin >> ws, searchValue))
            return;
        if (searchType == 2 && !validname(searchValue))
        {
            cout << "Enter the customer's full name using letters and single spaces.\n";
            ps();
            return;
        }
        if (searchType == 3)
        {
            const string normalizedPhone = normalizeCustomerPhone(searchValue);
            if (!normalizedPhone.empty())
                searchValue = normalizedPhone;
            if (!validphone(searchValue))
            {
                cout << "Enter a valid 97/98 phone number.\n";
                ps();
                return;
            }
        }
        if (searchType == 4 && !validgmail(searchValue))
        {
            cout << "Enter a valid Gmail address.\n";
            ps();
            return;
        }
    }

    const string normalizedValue = lowercase(searchValue);
    ifstream file("data/customer.txt");
    if (!file.is_open())
    {
        centertxt("Unable to open customer file!", 120);
        ps();
        return;
    }
    if (file.peek() != EOF)
    {
        line(120);
        cout << " SN |        CUSTOMER NAME        | AGE | ADDRESS (City-Ward,District,Country) | PHONE NUMBER |         GMAIL          |" << endl;
        line(120);
    }
    size_t matchCount = 0;
    while (getline(file, nline))
    {
        Customer customer{};
        if (!readCustomerLine(nline, customer))
            continue;
        const bool matches =
            (searchType == 1 && customer.sn == customerSerial) ||
            (searchType == 2 && lowercase(customer.name) == normalizedValue) ||
            (searchType == 3 && customer.phone == searchValue) ||
            (searchType == 4 && lowercase(customer.gmail) == normalizedValue);
        if (matches)
        {
            cout << nline << '\n';
            ++matchCount;
        }
    }
    line(120);
    if (file.bad())
        cout << "Error reading customer file.\n";
    file.close();
    if (matchCount == 0)
    {
        centertxt("Customer Not Found.....!", 120);
    }
    else
        cout << "Matching customers: " << matchCount << '\n';
    ps();
}

bool readCustomerLine(const string &line, Customer &c)
{
    size_t first = line.find('|');
    size_t second = line.find('|', first == string::npos ? first : first + 1);
    size_t third = line.find('|', second == string::npos ? second : second + 1);
    size_t fourth = line.find('|', third == string::npos ? third : third + 1);
    size_t fifth = line.find('|', fourth == string::npos ? fourth : fourth + 1);
    size_t sixth = line.find('|', fifth == string::npos ? fifth : fifth + 1);

    if (first == string::npos || second == string::npos ||
        third == string::npos || fourth == string::npos ||
        fifth == string::npos || sixth == string::npos ||
        line.find('|', sixth + 1) != string::npos)
        return false;

    try
    {
        auto parseIntegerColumn = [](string text, int &value)
        {
            size_t start = text.find_first_not_of(" \t");
            if (start == string::npos)
                return false;
            size_t end = text.find_last_not_of(" \t");
            text = text.substr(start, end - start + 1);
            size_t consumed = 0;
            value = stoi(text, &consumed);
            return consumed == text.size();
        };

        if (!parseIntegerColumn(line.substr(0, first), c.sn) || c.sn <= 0 ||
            !parseIntegerColumn(line.substr(second + 1, third - second - 1), c.age) ||
            !validage(c.age))
            return false;

        c.name = line.substr(first + 1, second - first - 1);
        c.address = line.substr(third + 1, fourth - third - 1);
        c.phone = line.substr(fourth + 1, fifth - fourth - 1);
        c.gmail = line.substr(fifth + 1, sixth - fifth - 1);

        auto trim = [](string &s)
        {
            size_t start = s.find_first_not_of(" \t");
            if (start == string::npos)
            {
                s.clear();
                return;
            }

            size_t end = s.find_last_not_of(" \t");
            s = s.substr(start, end - start + 1);
        };

        trim(c.name);
        trim(c.address);
        trim(c.phone);
        trim(c.gmail);
        c.phone = normalizeCustomerPhone(c.phone);

        return validname(c.name) && validaddress(c.address) &&
               validphone(c.phone) && validgmail(c.gmail);
    }
    catch (...)
    {
        return false;
    }
}

void updatecustomer()
{
    string targetName, targetPhone;

    heading("|| UPDATE CUSTOMER ||");

    ifstream file("data/customer.txt");

    if (!file.is_open())
    {
        centertxt("Unable to open customer file!............");
        ps();
        return;
    }

    do
    {

        cout << "Enter Customer Name: ";
        if (!getline(cin >> ws, targetName))
            return;
        if (validname(targetName) == false)
        {
            footer("Invalid name!.Try full name!.RE-enter1.......... ");
            ps();
            heading("|| UPDATE CUSTOMER ||");
        }

    } while (!validname(targetName));

    do
    {
        cout << "Enter Customer Phone: ";
        if (!getline(cin >> ws, targetPhone))
            return;
        targetPhone = normalizeCustomerPhone(targetPhone);
        if (validphone(targetPhone) == false)
        {
            footer("Enter a valid 97/98 mobile number, optionally with the +977 prefix.");
            ps();
            heading("|| UPDATE CUSTOMER ||");
            cout << "Enter Customer Name:  " << targetName << endl;
        }

    } while (!validphone(targetPhone));

    vector<Customer> customers;
    string nline;

    while (getline(file, nline))
    {
        Customer c;
        if (readCustomerLine(nline, c))
        {
            customers.push_back(c);
        }
        else
            continue;
    }

    if (file.bad())
    {
        cout << "Error reading customer file; no changes were saved.\n";
        ps();
        return;
    }
    file.close();

    bool found = false;

    for (size_t i = 0; i < customers.size(); i++)
    {
        if (lowercase(customers[i].name) == lowercase(targetName) && customers[i].phone == targetPhone)
        {
            found = true;
            footer("Customer Found!");
            cout << "SN      : " << customers[i].sn << endl;
            cout << "Name    : " << customers[i].name << '\n';
            cout << "Age     : " << customers[i].age << '\n';
            cout << "Address : " << customers[i].address << '\n';
            cout << "Phone   : " << customers[i].phone << '\n';
            cout << "Gmail   : " << customers[i].gmail << endl;

            int choice;
            footer("Option to Update!.");
            cout << "1. Update Name\n";
            cout << "2. Update Age\n";
            cout << "3. Update Address\n";
            cout << "4. Update Phone\n";
            cout << "5. Update Gmail\n";
            cout << "6. Update All Details\n";
            cout << "7. Cancel\n";
            line();
            if (!readint("Enter update option (1-7): ", choice, 1, 7))
            {
                return;
            }

            string input;
            int ageInput;

            switch (choice)
            {
            case 1:
                do
                {
                    cout << "Enter New Name: ";
                    if (!getline(cin, input))
                        return;
                } while (!validname(input));

                customers[i].name = formatname(input);
                break;

            case 2:
                if (!readint("Enter New Age: ", ageInput, 18, 90))
                    return;
                customers[i].age = ageInput;
                break;

            case 3:
                do
                {
                    cout << "Enter New Address: ";
                    if (!getline(cin, input))
                        return;
                } while (!validaddress(input));

                customers[i].address = input;
                break;

            case 4:
                do
                {
                    cout << "Enter New Phone: ";
                    if (!getline(cin, input))
                        return;
                    input = normalizeCustomerPhone(input);
                } while (!validphone(input));

                customers[i].phone = input;
                break;

            case 5:
                do
                {
                    cout << "Enter New Gmail: ";
                    if (!getline(cin, input))
                        return;
                } while (!validgmail(input));

                customers[i].gmail = input;
                break;

            case 6:
                do
                {
                    cout << "Enter New Name: ";
                    if (!getline(cin, customers[i].name))
                        return;
                } while (!validname(customers[i].name));
                customers[i].name = formatname(customers[i].name);

                if (!readint("Enter New Age: ", customers[i].age, 18, 90))
                    return;

                do
                {
                    cout << "Enter New Address: ";
                    if (!getline(cin, customers[i].address))
                        return;
                } while (!validaddress(customers[i].address));

                do
                {
                    cout << "Enter New Phone: ";
                    if (!getline(cin, customers[i].phone))
                        return;
                    customers[i].phone = normalizeCustomerPhone(customers[i].phone);
                } while (!validphone(customers[i].phone));

                do
                {
                    cout << "Enter New Gmail: ";
                    if (!getline(cin, customers[i].gmail))
                        return;
                } while (!validgmail(customers[i].gmail));

                break;

            case 7:
                cout << "Update cancelled.\n";
                ps();
                return;

            default:
                cout << "Invalid choice.\n";
                ps();
                return;
            }

            while (customerPhoneExists(customers[i].phone, customers[i].sn))
            {
                cout << "That phone number already belongs to another customer.\n";
                cout << "Enter a different phone number: ";
                if (!getline(cin, input))
                    return;
                input = normalizeCustomerPhone(input);
                if (!validphone(input))
                {
                    cout << "Enter a valid 97/98 phone number, optionally with the +977 prefix.\n";
                    continue;
                }
                customers[i].phone = input;
            }
            while (customerEmailExists(customers[i].gmail, customers[i].sn))
            {
                cout << "That Gmail address already belongs to another customer.\n";
                cout << "Enter a different Gmail address: ";
                if (!getline(cin, input))
                    return;
                if (!validgmail(input))
                {
                    cout << "Enter a valid Gmail address.\n";
                    continue;
                }
                customers[i].gmail = input;
            }

            if (!writeCustomerFile(customers))
            {
                cout << "Unable to save customer changes.\n";
                ps();
                return;
            }
            cout << "\nCustomer updated successfully.\n";
            ps();
            return;
        }
    }

    if (!found)
    {
        cout << "\nCustomer not found.\n";
        ps();
        return;
    }
}

void deletecustomer()
{
    string targetName, targetPhone, currentLine;
    vector<Customer> customers;

    heading("|| DELETE CUSTOMER ||");
    do
    {
        cout << "Enter Customer Name: ";
        if (!getline(cin >> ws, targetName))
            return;
        if (!validname(targetName))
            cout << "Enter the customer's full name.\n";
    } while (!validname(targetName));

    do
    {
        cout << "Enter Customer Phone: ";
        if (!getline(cin, targetPhone))
            return;
        targetPhone = normalizeCustomerPhone(targetPhone);
        if (!validphone(targetPhone))
            cout << "Enter a valid 97/98 mobile number, optionally with the +977 prefix.\n";
    } while (!validphone(targetPhone));

    ifstream file("data/customer.txt");
    if (!file.is_open())
    {
        cout << "Unable to open customer file.\n";
        ps();
        return;
    }

    while (getline(file, currentLine))
    {
        Customer customer;
        if (readCustomerLine(currentLine, customer))
            customers.push_back(customer);
        else
            continue;
    }
    if (file.bad())
    {
        cout << "Error reading customer file; customer was not deleted.\n";
        ps();
        return;
    }
    file.close();

    auto match = customers.end();
    for (auto it = customers.begin(); it != customers.end(); ++it)
    {
        if (lowercase(it->name) == lowercase(targetName) && it->phone == targetPhone)
        {
            match = it;
            break;
        }
    }

    if (match == customers.end())
    {
        cout << "Customer not found.\n";
        ps();
        return;
    }

    for (const AccountRecord &account : readAccounts())
    {
        if (account.customerSerial == match->sn)
        {
            cout << "This customer has account records. Close or retain those records before deletion.\n";
            ps();
            return;
        }
    }

    for (const LoanRecord &loan : readLoans())
    {
        if (loan.customerSerial == match->sn)
        {
            cout << "This customer has loan history and cannot be deleted.\n";
            ps();
            return;
        }
    }

    cout << "Customer: " << match->name << " | Phone: " << match->phone << '\n';
    bool confirmed;
    if (!readconfirmation("Delete this customer? (Y/N): ", confirmed))
        return;
    if (!confirmed)
    {
        cout << "Deletion cancelled.\n";
        ps();
        return;
    }

    const int deletedSerial = match->sn;
    string removedPassword;
    bool hadPassword = false;
    if (!removeCustomerPassword(deletedSerial, removedPassword, hadPassword))
    {
        cout << "Unable to remove customer login details; customer was not deleted.\n";
        ps();
        return;
    }

    customers.erase(match);
    if (!writeCustomerFile(customers))
    {
        const bool credentialsRestored = !hadPassword ||
                                         saveCustomerPassword(deletedSerial, removedPassword);
        cout << (credentialsRestored
                     ? "Unable to save customer file; no customer changes were kept.\n"
                     : "Unable to save customer file, and customer login restoration failed. Contact the administrator.\n");
        ps();
        return;
    }

    cout << "Customer deleted successfully.\n";
    ps();
}

void customermanagement()
{
    int choice;
    while (true)
    {
        heading("|| Customer Management ||");
        cout << "1. Register new customer\n"
             << "2. View all customers\n"
             << "3. Search customer\n"
             << "4. Update customer details\n"
             << "5. Delete customer\n"
             << "6. Create or reset customer login\n"
             << "7. Back\n";
        if (!readint("Select an option: ", choice, 1, 7))
            return;
        switch (choice)
        {
        case 1:
            newcustomer();
            break;
        case 2:
            viewcustomer();
            break;
        case 3:
            searchcustomer();
            break;
        case 4:
            updatecustomer();
            break;
        case 5:
            deletecustomer();
            break;
        case 6:
            configureCustomerLogin();
            ps();
            break;
        case 7:
            return;
        }
    }
}
