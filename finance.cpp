#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include "include/account.h"
#include "include/customer.h"
#include "include/design.h"
#include "include/employee.h"
#include "include/finance.h"
#include "include/loan.h"
#include "include/transaction.h"

using namespace std;

static int countCustomers()
{
    ifstream file("data/customer.txt");
    string row;
    int count = 0;
    set<int> customerSerials;
    while (getline(file, row))
    {
        size_t separator = row.find('|');
        if (separator == string::npos)
            continue;
        try
        {
            string serialText = row.substr(0, separator);
            size_t start = serialText.find_first_not_of(" \t");
            if (start == string::npos)
                continue;
            size_t end = serialText.find_last_not_of(" \t");
            serialText = serialText.substr(start, end - start + 1);
            size_t consumed = 0;
            int serial = stoi(serialText, &consumed);
            if (serial > 0 && consumed == serialText.size() && customerSerials.insert(serial).second)
                ++count;
        }
        catch (...)
        {
            continue;
        }
    }
    return count;
}

struct MonthlyVolumes
{
    int transactionCount = 0;
    double deposits = 0;
    double withdrawals = 0;
    double loanPayments = 0;
    double transfers = 0;
    double netCashFlow = 0;
};

static map<string, MonthlyVolumes> summarizeTransactionsByMonth(
    const vector<TransactionRecord> &transactions)
{
    map<string, MonthlyVolumes> monthlyVolumes;
    for (const TransactionRecord &transaction : transactions)
    {
        if (transaction.timestamp == "unknown" || transaction.timestamp.size() < 7)
            continue;
        MonthlyVolumes &month = monthlyVolumes[transaction.timestamp.substr(0, 7)];
        ++month.transactionCount;
        if (transaction.type == "DEPOSIT")
        {
            month.deposits += transaction.amount;
            month.netCashFlow += transaction.amount;
        }
        else if (transaction.type == "WITHDRAWAL")
        {
            month.withdrawals += transaction.amount;
            month.netCashFlow -= transaction.amount;
        }
        else if (transaction.type == "LOAN_PAYMENT")
        {
            month.loanPayments += transaction.amount;
            month.netCashFlow -= transaction.amount;
        }
        else if (transaction.type == "TRANSFER")
            month.transfers += transaction.amount;
    }
    return monthlyVolumes;
}

static map<string, pair<int, double>> summarizePayrollByRole(
    const vector<EmployeeRecord> &employees)
{
    map<string, pair<int, double>> payrollByRole;
    for (const EmployeeRecord &employee : employees)
        if (employee.active)
        {
            pair<int, double> &summary = payrollByRole[employee.role];
            ++summary.first;
            summary.second += employee.salary;
        }
    return payrollByRole;
}

void showReports()
{
    heading("|| REPORTS & ANALYTICS ||");
    vector<AccountRecord> accounts = readAccounts();
    vector<LoanRecord> loans = readLoans();
    vector<EmployeeRecord> employees = readEmployees();
    vector<TransactionRecord> transactions = readTransactions();

    int activeAccounts = 0;
    double totalDeposits = 0;
    for (const AccountRecord &account : accounts)
        if (account.active)
        {
            ++activeAccounts;
            totalDeposits += account.balance;
        }

    int pendingLoans = 0;
    int approvedLoans = 0;
    int rejectedLoans = 0;
    int paidLoans = 0;
    double outstandingLoans = 0;
    for (const LoanRecord &loan : loans)
    {
        if (loan.status == "Pending")
            ++pendingLoans;
        if (loan.status == "Approved")
        {
            ++approvedLoans;
            outstandingLoans += loanOutstandingBalance(loan);
        }
        else if (loan.status == "Rejected")
            ++rejectedLoans;
        else if (loan.status == "Paid")
            ++paidLoans;
    }

    const map<string, pair<int, double>> payrollByRole = summarizePayrollByRole(employees);
    int activeEmployees = 0;
    double monthlyPayroll = 0;
    for (const auto &entry : payrollByRole)
    {
        activeEmployees += entry.second.first;
        monthlyPayroll += entry.second.second;
    }

    double depositVolume = 0;
    double withdrawalVolume = 0;
    double loanPaymentVolume = 0;
    double transferVolume = 0;
    for (const TransactionRecord &transaction : transactions)
    {
        if (transaction.type == "DEPOSIT")
            depositVolume += transaction.amount;
        else if (transaction.type == "WITHDRAWAL")
            withdrawalVolume += transaction.amount;
        else if (transaction.type == "LOAN_PAYMENT")
            loanPaymentVolume += transaction.amount;
        else if (transaction.type == "TRANSFER")
            transferVolume += transaction.amount;
    }
    const map<string, MonthlyVolumes> monthlyVolumes = summarizeTransactionsByMonth(transactions);

    cout << fixed << setprecision(2);
    cout << "Customers                    : " << countCustomers() << '\n'
         << "Active accounts              : " << activeAccounts << " / " << accounts.size() << '\n'
         << "Total active account balance : " << totalDeposits << '\n'
         << "Deposit transaction volume   : " << depositVolume << '\n'
         << "Withdrawal transaction volume: " << withdrawalVolume << '\n'
         << "Loan payment volume          : " << loanPaymentVolume << '\n'
         << "Transfer transaction volume  : " << transferVolume << '\n'
         << "Approved loan applications  : " << approvedLoans << '\n'
         << "Approved loan outstanding   : " << outstandingLoans << '\n'
         << "Pending loan applications   : " << pendingLoans << '\n'
         << "Rejected loan applications  : " << rejectedLoans << '\n'
         << "Paid loan applications      : " << paidLoans << '\n'
         << "Transactions recorded        : " << transactions.size() << '\n'
         << "Active employees             : " << activeEmployees << " / " << employees.size() << '\n'
         << "Monthly payroll              : " << monthlyPayroll << '\n'
         << "Annualized payroll           : " << monthlyPayroll * 12.0 << '\n';
    line();
    cout << "Active payroll by role:\n";
    if (payrollByRole.empty())
        cout << "No active employees are registered.\n";
    else
    {
        cout << left << setw(28) << "ROLE" << setw(12) << "EMPLOYEES"
             << setw(20) << "MONTHLY PAYROLL" << "ANNUALIZED PAYROLL\n";
        line();
        for (const auto &entry : payrollByRole)
            cout << left << setw(28) << entry.first << setw(12) << entry.second.first
                 << setw(20) << entry.second.second << entry.second.second * 12.0 << '\n';
    }
    cout << "Loan amounts use simple interest over the selected term.\n";
    cout << "\nMonthly transaction volume (records with timestamps):\n";
    if (monthlyVolumes.empty())
        cout << "No dated transactions are available.\n";
    else
    {
        cout << left << setw(12) << "MONTH" << setw(10) << "COUNT" << setw(14) << "DEPOSITS"
             << setw(14) << "WITHDRAWALS" << setw(16) << "LOAN PAYMENTS"
             << setw(14) << "TRANSFERS" << "NET FLOW\n";
        line();
        for (const auto &entry : monthlyVolumes)
            cout << left << setw(12) << entry.first << setw(10) << entry.second.transactionCount
                 << setw(14) << entry.second.deposits
                 << setw(14) << entry.second.withdrawals << setw(16) << entry.second.loanPayments
                 << setw(14) << entry.second.transfers << entry.second.netCashFlow << '\n';
    }
    ps();
}

void showAccountReconciliation()
{
    heading("|| ACCOUNT BALANCE RECONCILIATION ||");
    const vector<AccountRecord> accounts = readAccounts();
    const map<int, string> customerNames = customerNamesBySerial();
    if (accounts.empty())
    {
        cout << "No account records are available to reconcile.\n";
        ps();
        return;
    }

    map<int, const AccountRecord *> accountByNumber;
    map<int, double> ledgerBalances;
    for (const AccountRecord &account : accounts)
    {
        accountByNumber[account.accountNumber] = &account;
        ledgerBalances[account.accountNumber] = 0.0;
    }

    int missingAccountReferences = 0;
    for (const TransactionRecord &transaction : readTransactions())
    {
        if (transaction.fromAccount > 0)
        {
            auto account = ledgerBalances.find(transaction.fromAccount);
            if (account == ledgerBalances.end())
                ++missingAccountReferences;
            else
                account->second -= transaction.amount;
        }
        if (transaction.toAccount > 0)
        {
            auto account = ledgerBalances.find(transaction.toAccount);
            if (account == ledgerBalances.end())
                ++missingAccountReferences;
            else
                account->second += transaction.amount;
        }
    }

    int matchedAccounts = 0;
    int mismatchedAccounts = 0;
    cout << left << setw(14) << "ACCOUNT" << setw(14) << "CUSTOMER SN"
         << setw(24) << "CUSTOMER NAME" << setw(16) << "LEDGER"
         << setw(16) << "STORED" << "DIFFERENCE\n";
    line();
    cout << fixed << setprecision(2);
    for (const auto &entry : accountByNumber)
    {
        const AccountRecord &account = *entry.second;
        const double ledgerBalance = round(ledgerBalances[entry.first] * 100.0) / 100.0;
        const double difference = round((account.balance - ledgerBalance) * 100.0) / 100.0;
        if (fabs(difference) <= 0.005)
        {
            ++matchedAccounts;
            continue;
        }
        ++mismatchedAccounts;
        const auto customerName = customerNames.find(account.customerSerial);
        cout << left << setw(14) << account.accountNumber << setw(14) << account.customerSerial
             << setw(24) << (customerName == customerNames.end() ? "Unknown customer" : customerName->second)
             << setw(16) << ledgerBalance << setw(16) << account.balance << difference << '\n';
    }
    if (mismatchedAccounts == 0)
        cout << "All account balances match the recorded transaction ledger.\n";
    cout << "Accounts checked: " << accounts.size() << " | Matching: " << matchedAccounts
         << " | Mismatched: " << mismatchedAccounts << '\n'
         << "Transaction references to missing accounts: " << missingAccountReferences << '\n';
    cout << "This comparison assumes each account started with a zero balance.\n";
    ps();
}

bool exportMonthlyAnalyticsCsv()
{
    const map<string, MonthlyVolumes> monthlyVolumes =
        summarizeTransactionsByMonth(readTransactions());
    const size_t rowCount = monthlyVolumes.size();
    ofstream file("data/monthly_analytics.csv", ios::trunc);
    if (!file.is_open())
        return false;

    file << "month,transaction_count,deposits,withdrawals,loan_payments,transfers,net_flow\n";
    file << fixed << setprecision(2);
    for (const auto &entry : monthlyVolumes)
    {
        const MonthlyVolumes &month = entry.second;
        file << entry.first << ',' << month.transactionCount << ',' << month.deposits << ','
             << month.withdrawals << ',' << month.loanPayments << ',' << month.transfers << ','
             << month.netCashFlow << '\n';
    }
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << rowCount << " monthly analytics row(s) to data/monthly_analytics.csv.\n";
    return true;
}

bool exportPayrollByRoleCsv()
{
    const map<string, pair<int, double>> payrollByRole =
        summarizePayrollByRole(readEmployees());
    ofstream file("data/payroll_by_role.csv", ios::trunc);
    if (!file.is_open())
        return false;

    file << "job_title,active_employee_count,monthly_payroll,annualized_payroll\n";
    file << fixed << setprecision(2);
    for (const auto &entry : payrollByRole)
        file << '"' << entry.first << "\"," << entry.second.first << ','
             << entry.second.second << ',' << entry.second.second * 12.0 << '\n';
    file.flush();
    if (!file.good())
        return false;
    file.close();
    return !file.fail();
}

static bool writeLoanPortfolioCsv(vector<LoanRecord> loans, const string &path)
{
    const size_t rowCount = loans.size();
    const map<int, string> customerNames = customerNamesBySerial();
    sort(loans.begin(), loans.end(),
         [](const LoanRecord &left, const LoanRecord &right)
         { return left.loanId < right.loanId; });

    ofstream file(path, ios::trunc);
    if (!file.is_open())
        return false;

    file << "loan_id,customer_id,customer_name,principal,annual_rate,term_months,estimated_monthly_payment,amount_paid,outstanding,status\n";
    file << fixed << setprecision(2);
    for (const LoanRecord &loan : loans)
    {
        const auto customerName = customerNames.find(loan.customerSerial);
        double monthlyPayment = 0.0;
        estimateLoanMonthlyPayment(loan, monthlyPayment);
        file << loan.loanId << ',' << loan.customerSerial << ','
             << (customerName == customerNames.end() ? "Unknown customer" : customerName->second) << ','
             << loan.principal << ',' << loan.annualRate << ',' << loan.termMonths << ','
             << monthlyPayment << ','
             << loan.amountPaid << ',' << loanOutstandingBalance(loan) << ',' << loan.status << '\n';
    }
    file.flush();
    if (!file.good())
        return false;
    file.close();
    if (file.fail())
        return false;
    cout << "Exported " << rowCount << " loan(s) to " << path << ".\n";
    return true;
}

bool exportLoanPortfolioCsv()
{
    return writeLoanPortfolioCsv(readLoans(), "data/loan_portfolio.csv");
}

bool exportFilteredLoanPortfolioCsv()
{
    int statusFilter;
    cout << "1. All applications\n2. Pending\n3. Approved\n4. Rejected\n5. Paid\n";
    if (!readint("Loan status: ", statusFilter, 1, 5))
        return false;

    const string statuses[] = {"", "Pending", "Approved", "Rejected", "Paid"};
    vector<LoanRecord> filtered;
    for (const LoanRecord &loan : readLoans())
        if (statusFilter == 1 || loan.status == statuses[statusFilter - 1])
            filtered.push_back(loan);
    return writeLoanPortfolioCsv(filtered, "data/filtered_loan_portfolio.csv");
}

bool exportCustomerLoanPortfolioCsv()
{
    int customerSerial;
    if (!readint("Customer ID: ", customerSerial, 1, 2147483647))
        return false;
    if (!customerExists(customerSerial))
    {
        cout << "Customer ID was not found.\n";
        return false;
    }

    vector<LoanRecord> customerLoans;
    for (const LoanRecord &loan : readLoans())
        if (loan.customerSerial == customerSerial)
            customerLoans.push_back(loan);

    const string path = "data/customer_" + to_string(customerSerial) + "_loan_portfolio.csv";
    return writeLoanPortfolioCsv(customerLoans, path);
}
