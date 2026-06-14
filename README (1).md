# 🏦 Bank Management System
> A C++17 console-based banking application with file persistence, OOP design, and role-based access.

---

## 📁 Project Files

```
BankApp/
├── bank_management.cpp   ← Full C++ source code
├── run_bank.bat          ← Auto compile + run (Windows)
├── README.md             ← This file
│
│── (auto-created after first account)
├── accounts.dat          ← All customer records
├── 100001_tx.dat         ← Transaction log (per account)
└── bank.exe              ← Compiled binary
```

---

## ⚙️ Requirements

| Tool | Version | Download |
|------|---------|----------|
| g++ (MinGW-w64) | 8.0+ | https://www.mingw-w64.org/downloads/ |
| Windows OS | 7 / 10 / 11 | — |

### Install g++ (One-Time Setup)
1. Download **MinGW-w64** from the link above
2. Install it (e.g., to `C:\mingw64`)
3. Add `C:\mingw64\bin` to Windows PATH:
   - Press `Win + S` → search **"Environment Variables"**
   - Click **"Edit the system environment variables"**
   - Click **"Environment Variables"** → find **Path** → **Edit**
   - Click **New** → paste `C:\mingw64\bin` → OK
4. Open a new CMD and verify:
   ```
   g++ --version
   ```
   You should see something like: `g++ (MinGW-W64) 12.2.0`

---

## 🚀 How to Run

### Method 1 — Double Click (Easiest)
```
Double-click run_bank.bat
```
It will automatically compile and launch the app.

### Method 2 — Manual (CMD)
```cmd
cd C:\path\to\BankApp
g++ -std=c++17 -O2 -o bank.exe bank_management.cpp
bank.exe
```

---

## 🖥️ How to Use

### Main Menu
```
================================================
   BANK MANAGEMENT SYSTEM
================================================
  1. User Login
  2. Admin Panel
  0. Exit
```

---

## 👤 User Login (Customer)

### Step 1 — Get your Account Number
An Admin must first create your account. You'll receive an Account Number like `100001`.

### Step 2 — Login
```
Main Menu → 1 (User Login)
  Account Number : 100001
  PIN            : ****
```

### Step 3 — Account Menu
```
  ACCOUNT MENU
  1. Check Balance
  2. Deposit
  3. Withdraw
  4. Fund Transfer
  5. Mini Statement
  6. Close Account
  0. Logout
```

### Feature Details

| Feature | Description |
|---------|-------------|
| **Check Balance** | Shows account number, name, type, and current balance |
| **Deposit** | Add money to your account |
| **Withdraw** | Withdraw money (minimum balance enforced) |
| **Fund Transfer** | Send money to another account by account number |
| **Mini Statement** | Last 10 transactions with date, type, amount, balance |
| **Close Account** | Permanently deactivate your account |

### Minimum Balance Rules
| Account Type | Minimum Balance |
|-------------|-----------------|
| Savings     | ₹500            |
| Current     | ₹1000           |

---

## 🔐 Admin Panel

```
Main Menu → 2 (Admin Panel)
  Admin Password: admin@123
```

### Admin Menu
```
  ADMIN MENU
  1. Create Account
  2. View All Accounts
  0. Exit Admin
```

### Creating a New Account

```
  CREATE NEW ACCOUNT
  Full Name       : Rahul Sharma
  Account Type:
    1. Savings (min balance ₹500)
    2. Current (min balance ₹1000)
  Choice: 1
  Set 4-digit PIN : ****
  Initial Deposit : ₹1000
```

Output:
```
  ✔ Account created successfully!
  Account Number : 100001
  Holder         : Rahul Sharma
  Type           : Savings
  Balance        : ₹1000.00
```

> Share the **Account Number** and **PIN** with the customer for login.

---

## 📋 Sample Walkthrough

### 1. Create Account (Admin)
```
Run app → 2 → admin@123 → 1
Name: John Doe
Type: 1 (Savings)
PIN: 1234
Initial Deposit: 5000
→ Account Number: 100001 created ✔
```

### 2. Login as User
```
Run app → 1
Account Number: 100001
PIN: 1234
→ Welcome, John Doe!
```

### 3. Deposit Money
```
Account Menu → 2
Enter deposit amount: ₹2000
→ ✔ ₹2000.00 deposited. New balance: ₹7000.00
```

### 4. Withdraw Money
```
Account Menu → 3
Enter withdrawal amount: ₹1000
→ ✔ ₹1000.00 withdrawn. New balance: ₹6000.00
```

### 5. Transfer to Another Account
```
Account Menu → 4
Destination Account No: 100002
Enter transfer amount: ₹500
→ ✔ ₹500.00 transferred. Your balance: ₹5500.00
```

### 6. Mini Statement
```
Account Menu → 5

  MINI STATEMENT (last 10 transactions)
  Timestamp             Type           Amount     Balance
  2024-06-14 10:00:00  DEPOSIT        5000.00    5000.00
  2024-06-14 10:05:00  DEPOSIT        2000.00    7000.00
  2024-06-14 10:06:00  WITHDRAW       1000.00    6000.00
  2024-06-14 10:07:00  TRANSFER_OUT    500.00    5500.00
```

---

## 💾 Data Storage

All data is stored as plain text files in the same folder as `bank.exe`:

**accounts.dat** — one line per account:
```
100001|John Doe|1234|5500.00|0|1
```
Format: `AccNo | Name | PIN | Balance | Type(0=Savings,1=Current) | Active(1/0)`

**100001_tx.dat** — one line per transaction:
```
2024-06-14 10:00:00|DEPOSIT|5000.00|5000.00
2024-06-14 10:05:00|WITHDRAW|1000.00|4000.00
```
Format: `Timestamp | Type | Amount | BalanceAfter`

---

## 🛡️ Security Notes

| Feature | Detail |
|---------|--------|
| PIN Protection | 4-digit PIN required for every login |
| Minimum Balance | Prevents accounts from going below safe threshold |
| Admin Password | Separate password gates account creation |
| Account Status | Closed accounts cannot be logged into |

> **Note:** For production use, PIN and Admin password should be stored as hashed values (e.g., bcrypt). This version uses plain text for simplicity/learning purposes.

---

## 🧱 OOP Concepts Used

| Concept | Where Used |
|---------|-----------|
| Encapsulation | `Account` class — private data, public methods |
| Abstraction | `Storage` layer hides file I/O details |
| Exception Handling | `withdraw()`, `transfer()` throw on invalid ops |
| Templates | `Util::readNumber<T>()` works for any numeric type |
| Composition | `Account` contains `vector<Transaction>` |
| Namespaces | `Color::`, `Util::` for clean organization |

---

## ❓ Troubleshooting

| Problem | Fix |
|---------|-----|
| `g++ not found` | Install MinGW and add to PATH |
| `accounts.dat not created` | Create at least one account via Admin Panel first |
| Files created in wrong folder | The updated `run_bank.bat` has `cd /d "%~dp0"` to fix this |
| PIN rejected | PINs are exactly 4 digits (e.g., `1234`) |
| Can't withdraw | Check minimum balance rule (₹500 Savings / ₹1000 Current) |

---

## 📞 Admin Credentials

```
Password: admin@123
```
*(Change this in source code line ~558 for your own project)*
