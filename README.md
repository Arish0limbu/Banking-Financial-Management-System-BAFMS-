# Banking & Financial Management System

A C++17 console application for managing customers, accounts, transactions, loans, employees, and basic banking reports. Menus use numbered choices and keep operational records in the local `data/` directory.

## Run on Windows

Install a C++17 compiler such as MinGW g++, then run `run.bat` from File Explorer or a Command Prompt. The script compiles the application sources and starts the program. At the login page, enter one ID and password; the system detects whether the matching account is an administrator or customer. Type `exit` at the ID prompt to close the program. The default administrator login is ID `admin` and password `123`.

After administrator sign-in, the administrator menu provides:

1. Customer and account management
2. Deposits, withdrawals, transfers, and transaction history
3. Loan applications, review, and repayments
4. Employee register and salary maintenance
5. Reports and analytics
6. Administrator password and profile settings
7. Account balance reconciliation against the transaction ledger
8. Data exports
9. Logout

Customer management search can look up a record by customer ID, full name, phone number, or email address. Name and email matches ignore capitalization.

Reconciliation is read-only and assumes account balances started at zero. It lists stored balance differences and transaction references to missing accounts.

Before a transfer is posted, the administrator reviews both account owners and current balances, then confirms the transfer. The receipt shows the new balances for both accounts.

The administrator account and loan registers show owner names beside customer IDs. Reconciliation discrepancy rows also include the owner name so staff can identify the affected customer quickly.

The administrator account register can be limited to active accounts, closed accounts, or all accounts.

Administrators can inspect one account's transaction history and filter it by transaction type and an inclusive month range (`YYYY-MM`); leave either month blank for an open-ended range. Customers can view history for all their accounts or select one account. Exported statement files are ignored by Git to keep local financial records out of commits.

The analytics report also groups transaction counts and deposit, withdrawal, loan payment, and transfer volumes by month for transactions with valid timestamps. Monthly net flow adds deposits and subtracts withdrawals and loan payments; transfers do not change total cash held by the system.

Administrators can export those monthly metrics to `data/monthly_analytics.csv`; the application reports the number of month rows written. The generated report stays local and is ignored by Git.

The export menu can also save customer profile data to `data/customer_records.csv`; login passwords are not included. The application reports the number of exported records. Customer records contain personal information, so keep the generated file private. The file is ignored by Git.

Before an account is closed, the administrator sees its customer ID and name, account type, and zero balance for confirmation. Accounts with a nonzero balance cannot be closed.

The account register export is saved as `data/account_register.csv` and includes each account's customer ID and name, type, current balance, and status. If an account refers to a missing customer record, the export labels the name `Unknown customer`. This local file is also ignored by Git.

Administrators can filter that export to active or closed accounts at `data/filtered_account_register.csv`. The generated file is ignored by Git.

Administrators can export only one customer's accounts by ID; the customer ID is checked before the export is written. The file is saved as `data/customer_<id>_account_register.csv`, and the application reports the row count and path. These files are ignored by Git.

The transaction ledger can be exported to `data/transaction_ledger.csv`, sorted by transaction ID. Each ledger export reports its row count and output path. Exported ledger files are ignored by Git.

Administrators can export transactions involving one account to `data/account_<number>_transaction_ledger.csv`. The export can be filtered by transaction type and inclusive month range (`YYYY-MM`); leave either month blank for an open-ended range. Before writing, the console summarizes the selected account and filters. The file is sorted by transaction ID, reports how many rows were written, and produces a header-only CSV when no transactions match. A later export for the same account replaces that account's previous file. These files are ignored by Git to keep account activity local.

The export menu can create a filtered transaction ledger by type and inclusive month range at `data/filtered_transaction_ledger.csv`. Leave the start or end month blank to make that side of the range open. This generated file is ignored by Git.

Active employee counts and monthly payroll totals are grouped by job role in the analytics report, which also shows annualized payroll totals for each role and for the whole system.

Administrators can save that summary to `data/payroll_by_role.csv`, which contains active headcount, monthly payroll, and annualized payroll for each role. Generated exports are ignored by Git.

The loan portfolio export is saved to `data/loan_portfolio.csv` and contains each loan's customer ID and name, principal, rate, term, estimated monthly payment, paid amount, outstanding balance, and status. The estimated monthly amount divides the simple-interest total evenly across the term and rounds to cents; the final installment may differ slightly. A missing customer record is labeled `Unknown customer`. Generated exports are ignored by Git.

The administrator loan register can be filtered to pending, approved, rejected, or paid applications, or show every application.

Administrators can export loans belonging to one customer ID to `data/customer_<id>_loan_portfolio.csv`. Unknown customer IDs are rejected, while customers with no loans receive a header-only export. The application reports the row count and path; these files are ignored by Git.

Before a loan repayment, the administrator reviews the customer, outstanding loan amount, and payment account balance, then confirms. The receipt shows the payment, new account balance, remaining loan amount, and loan status.

The employee register export includes employee contact details, monthly salary, and annual salary calculated as twelve monthly payments. Administrators can filter it to active or inactive staff; the filtered file is saved as `data/filtered_employee_register.csv`. Each export reports its row count and output path. Keep these files private; generated exports are ignored by Git.

The employee register screen also lets administrators view all employees, active employees, or inactive employees.

Searching for an employee by ID shows both monthly and annual salary amounts.

Administrators can also export employees for one job role to `data/role_filtered_employee_register.csv`; this file is also ignored by Git.

Administrators can also export the loan portfolio for one status (pending, approved, rejected, or paid) to `data/filtered_loan_portfolio.csv`. The export is local and ignored by Git.

## Customer access

Customer IDs are the serial numbers shown in `data/customer.txt`. An administrator can set a customer's initial password during registration or choose **Customer management → Create or reset customer login** for an existing customer. Give the customer their serial number and the password they set. On the shared login page, administrator credentials are checked first; otherwise, the ID and password are checked against configured customer logins. A customer whose login has not been set up must ask the administrator to create it.

After signing in, customers can view their profile, account balances, transaction history for their own accounts, and loan applications with estimated monthly payments. History can be filtered by owned account, transaction type, and an inclusive start/end month range (`YYYY-MM`); either boundary can be left blank. Customers can estimate a loan payment using the current 10% annual simple-interest rate, submit an application, change their password, and export account statements from the customer menu. A filtered statement can be limited to an owned account, transaction type, and inclusive month range; its running balance still accounts for earlier ledger entries. Statements are saved as `data/customer_statement_<customer-id>.csv` or `data/customer_statement_<customer-id>_filtered.csv` and include only transactions involving that customer's accounts, the account type, the other account in transfers, and a balance reconstructed from the transaction ledger. Deposits and withdrawals have no counterparty account and show `-`. The application reports the number of rows written, and a filtered statement with no matches is saved with its headers and reports zero rows. Reconstructed balances assume a zero opening balance. Customer accounts do not have access to administrator actions such as transfers, withdrawals, customer records, or reports.

The customer loan list also shows a combined monthly payment estimate for loans in the approved status.

## Local data files

Customer details use the existing formatted table in `data/customer.txt`. Account, transaction, loan, employee, and customer login records are stored under `data/`. Keep the records in place between runs to retain the application data. Administrator and customer passwords are stored as local plain text in `data/admin.txt` and `data/customer_credentials.txt`; both files are ignored by Git.

This is a learning project, not production banking software. Its local text-file records and password storage are not encrypted and do not provide production-grade security, audit controls, concurrency protection, or recovery guarantees. Do not use real customer or financial data.
