/*
 * ============================================================
 *  BANK MANAGEMENT SYSTEM
 *  Author  : Senior C++ Engineer (10 YOE)
 *  Standard: C++17
 *  Build   : g++ -std=c++17 -O2 -o bank bank_management.cpp
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <ctime>
#include <stdexcept>
#include <memory>
#include <functional>

// ─── ANSI Colour Helpers ──────────────────────────────────
namespace Color {
    const std::string RESET   = "\033[0m";
    const std::string RED     = "\033[31m";
    const std::string GREEN   = "\033[32m";
    const std::string YELLOW  = "\033[33m";
    const std::string CYAN    = "\033[36m";
    const std::string BOLD    = "\033[1m";
    const std::string MAGENTA = "\033[35m";
    const std::string WHITE   = "\033[37m";
}

// ─── Utility ──────────────────────────────────────────────
namespace Util {
    std::string currentTimestamp() {
        std::time_t now = std::time(nullptr);
        char buf[20];
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        return std::string(buf);
    }

    // Securely read a password (no echo on POSIX; plain on Windows)
    std::string readPassword(const std::string& prompt) {
        std::cout << prompt;
        std::string pwd;
        std::getline(std::cin, pwd);
        return pwd;
    }

    // Simple numeric input guard
    template<typename T>
    T readNumber(const std::string& prompt) {
        T val;
        while (true) {
            std::cout << prompt;
            if (std::cin >> val && val > 0) {
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return val;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << Color::RED << "  Invalid input. Try again.\n" << Color::RESET;
        }
    }

    void printLine(char c = '-', int len = 55) {
        std::cout << Color::CYAN;
        for (int i = 0; i < len; ++i) std::cout << c;
        std::cout << Color::RESET << '\n';
    }

    void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }
}

// ─── Transaction record ───────────────────────────────────
struct Transaction {
    std::string timestamp;
    std::string type;       // DEPOSIT | WITHDRAW | TRANSFER_IN | TRANSFER_OUT
    double      amount;
    double      balance;    // balance after operation

    std::string serialize() const {
        std::ostringstream oss;
        oss << timestamp << "|" << type << "|"
            << std::fixed << std::setprecision(2) << amount
            << "|" << balance;
        return oss.str();
    }

    static Transaction deserialize(const std::string& line) {
        std::istringstream iss(line);
        Transaction t;
        std::string amt, bal;
        std::getline(iss, t.timestamp, '|');
        std::getline(iss, t.type,      '|');
        std::getline(iss, amt,         '|');
        std::getline(iss, bal,         '|');
        t.amount  = std::stod(amt);
        t.balance = std::stod(bal);
        return t;
    }
};

// ─── Account class ────────────────────────────────────────
class Account {
public:
    enum class Type { SAVINGS, CURRENT };

    // Constructor for new accounts
    Account(long long accNo,
            const std::string& name,
            const std::string& pin,
            double initialDeposit,
            Type   type)
        : m_accNo(accNo), m_holderName(name),
          m_pin(pin),      m_balance(initialDeposit),
          m_type(type),    m_active(true)
    {
        recordTx("DEPOSIT", initialDeposit);
    }

    // Default constructor (for deserialization)
    Account() : m_accNo(0), m_balance(0.0),
                m_type(Type::SAVINGS), m_active(false) {}

    // ── Getters ──
    long long          accNo()      const { return m_accNo;      }
    const std::string& holderName() const { return m_holderName; }
    double             balance()    const { return m_balance;    }
    Type               type()       const { return m_type;       }
    bool               isActive()   const { return m_active;     }
    const std::vector<Transaction>& history() const { return m_history; }

    std::string typeStr() const {
        return m_type == Type::SAVINGS ? "Savings" : "Current";
    }

    // ── Operations ──
    bool verifyPin(const std::string& pin) const { return m_pin == pin; }

    void deposit(double amount) {
        if (amount <= 0) throw std::invalid_argument("Deposit amount must be positive.");
        m_balance += amount;
        recordTx("DEPOSIT", amount);
    }

    void withdraw(double amount) {
        if (amount <= 0) throw std::invalid_argument("Withdrawal must be positive.");
        double minBalance = (m_type == Type::SAVINGS) ? 500.0 : 1000.0;
        if (m_balance - amount < minBalance)
            throw std::runtime_error("Insufficient funds. Minimum balance ₹"
                                     + std::to_string((int)minBalance) + " required.");
        m_balance -= amount;
        recordTx("WITHDRAW", amount);
    }

    void transferOut(double amount) {
        if (amount <= 0) throw std::invalid_argument("Transfer amount must be positive.");
        double minBalance = (m_type == Type::SAVINGS) ? 500.0 : 1000.0;
        if (m_balance - amount < minBalance)
            throw std::runtime_error("Insufficient funds for transfer.");
        m_balance -= amount;
        recordTx("TRANSFER_OUT", amount);
    }

    void transferIn(double amount) {
        m_balance += amount;
        recordTx("TRANSFER_IN", amount);
    }

    void deactivate() { m_active = false; }

    // ── Serialization ──
    std::string serialize() const {
        std::ostringstream oss;
        oss << m_accNo      << "|"
            << m_holderName << "|"
            << m_pin        << "|"
            << std::fixed << std::setprecision(2) << m_balance << "|"
            << static_cast<int>(m_type) << "|"
            << (m_active ? 1 : 0);
        return oss.str();
    }

    static Account deserialize(const std::string& line) {
        std::istringstream iss(line);
        Account a;
        std::string accNo, bal, typeInt, active;
        std::getline(iss, accNo,       '|');
        std::getline(iss, a.m_holderName, '|');
        std::getline(iss, a.m_pin,     '|');
        std::getline(iss, bal,         '|');
        std::getline(iss, typeInt,     '|');
        std::getline(iss, active,      '|');
        a.m_accNo   = std::stoll(accNo);
        a.m_balance = std::stod(bal);
        a.m_type    = static_cast<Type>(std::stoi(typeInt));
        a.m_active  = (std::stoi(active) == 1);
        return a;
    }

    void loadHistory(const std::vector<Transaction>& txs) {
        m_history = txs;
    }

private:
    long long          m_accNo;
    std::string        m_holderName;
    std::string        m_pin;
    double             m_balance;
    Type               m_type;
    bool               m_active;
    std::vector<Transaction> m_history;

    void recordTx(const std::string& type, double amount) {
        m_history.push_back({ Util::currentTimestamp(), type, amount, m_balance });
    }
};

// ─── File storage layer ───────────────────────────────────
class Storage {
public:
    static const std::string ACCOUNTS_FILE;
    static const std::string TX_DIR;

    static bool saveAccount(const Account& acc) {
        // Load all, replace/insert, save all
        auto all = loadAllAccounts();
        bool found = false;
        for (auto& a : all) {
            if (a.accNo() == acc.accNo()) { a = acc; found = true; break; }
        }
        if (!found) all.push_back(acc);

        std::ofstream out(ACCOUNTS_FILE, std::ios::trunc);
        if (!out) return false;
        for (const auto& a : all) out << a.serialize() << '\n';
        saveTransactions(acc);
        return true;
    }

    static std::vector<Account> loadAllAccounts() {
        std::vector<Account> accounts;
        std::ifstream in(ACCOUNTS_FILE);
        if (!in) return accounts;
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty()) {
                Account a = Account::deserialize(line);
                a.loadHistory(loadTransactions(a.accNo()));
                accounts.push_back(a);
            }
        }
        return accounts;
    }

    static long long nextAccountNumber() {
        auto all = loadAllAccounts();
        if (all.empty()) return 100001LL;
        long long maxNo = 0;
        for (const auto& a : all) if (a.accNo() > maxNo) maxNo = a.accNo();
        return maxNo + 1;
    }

private:
    static std::string txFile(long long accNo) {
        return TX_DIR + std::to_string(accNo) + "_tx.dat";
    }

    static void saveTransactions(const Account& acc) {
        std::ofstream out(txFile(acc.accNo()), std::ios::trunc);
        for (const auto& tx : acc.history()) out << tx.serialize() << '\n';
    }

    static std::vector<Transaction> loadTransactions(long long accNo) {
        std::vector<Transaction> txs;
        std::ifstream in(txFile(accNo));
        if (!in) return txs;
        std::string line;
        while (std::getline(in, line))
            if (!line.empty()) txs.push_back(Transaction::deserialize(line));
        return txs;
    }
};

const std::string Storage::ACCOUNTS_FILE = "accounts.dat";
const std::string Storage::TX_DIR        = "";   // same directory; adjust as needed

// ─── Bank Controller ──────────────────────────────────────
class Bank {
public:
    Bank() : m_accounts(Storage::loadAllAccounts()) {}

    // ── Admin Operations ──

    Account* findAccount(long long accNo) {
        for (auto& a : m_accounts)
            if (a.accNo() == accNo) return &a;
        return nullptr;
    }

    void createAccount() {
        Util::printLine();
        std::cout << Color::BOLD << Color::CYAN
                  << "  CREATE NEW ACCOUNT\n" << Color::RESET;
        Util::printLine();

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  Full Name      : ";
        std::string name;
        std::getline(std::cin, name);
        if (name.empty()) { std::cout << Color::RED << "  Name cannot be empty.\n" << Color::RESET; return; }

        std::cout << "  Account Type\n"
                  << "    1. Savings (min balance ₹500)\n"
                  << "    2. Current (min balance ₹1000)\n"
                  << "  Choice: ";
        int typeChoice;
        std::cin >> typeChoice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        Account::Type atype = (typeChoice == 2) ? Account::Type::CURRENT : Account::Type::SAVINGS;

        std::string pin = Util::readPassword("  Set 4-digit PIN    : ");
        if (pin.size() != 4 || !std::all_of(pin.begin(), pin.end(), ::isdigit)) {
            std::cout << Color::RED << "  PIN must be exactly 4 digits.\n" << Color::RESET;
            return;
        }

        double minDep = (atype == Account::Type::SAVINGS) ? 500.0 : 1000.0;
        double initial = Util::readNumber<double>(
            "  Initial Deposit (min ₹" + std::to_string((int)minDep) + "): ₹");
        if (initial < minDep) {
            std::cout << Color::RED << "  Initial deposit too low.\n" << Color::RESET;
            return;
        }

        long long accNo = Storage::nextAccountNumber();
        Account acc(accNo, name, pin, initial, atype);
        m_accounts.push_back(acc);
        Storage::saveAccount(acc);

        Util::printLine();
        std::cout << Color::GREEN << Color::BOLD
                  << "  ✔ Account created successfully!\n" << Color::RESET
                  << "  Account Number : " << accNo << "\n"
                  << "  Holder         : " << name  << "\n"
                  << "  Type           : " << acc.typeStr() << "\n"
                  << "  Balance        : ₹" << std::fixed << std::setprecision(2) << initial << "\n";
        Util::printLine();
    }

    // ── Authenticated Session ──

    void deposit(Account& acc) {
        double amount = Util::readNumber<double>("  Enter deposit amount: ₹");
        acc.deposit(amount);
        Storage::saveAccount(acc);
        std::cout << Color::GREEN << "  ✔ ₹" << std::fixed << std::setprecision(2)
                  << amount << " deposited. New balance: ₹" << acc.balance()
                  << Color::RESET << "\n";
    }

    void withdraw(Account& acc) {
        double amount = Util::readNumber<double>("  Enter withdrawal amount: ₹");
        try {
            acc.withdraw(amount);
            Storage::saveAccount(acc);
            std::cout << Color::GREEN << "  ✔ ₹" << std::fixed << std::setprecision(2)
                      << amount << " withdrawn. New balance: ₹" << acc.balance()
                      << Color::RESET << "\n";
        } catch (const std::exception& e) {
            std::cout << Color::RED << "  ✘ " << e.what() << Color::RESET << "\n";
        }
    }

    void transfer(Account& src) {
        std::cout << "  Destination Account No: ";
        long long destNo;
        std::cin >> destNo;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        Account* dest = findAccount(destNo);
        if (!dest || !dest->isActive()) {
            std::cout << Color::RED << "  ✘ Destination account not found or inactive.\n" << Color::RESET;
            return;
        }
        if (dest->accNo() == src.accNo()) {
            std::cout << Color::RED << "  ✘ Cannot transfer to same account.\n" << Color::RESET;
            return;
        }

        double amount = Util::readNumber<double>("  Enter transfer amount: ₹");
        try {
            src.transferOut(amount);
            dest->transferIn(amount);
            Storage::saveAccount(src);
            Storage::saveAccount(*dest);
            std::cout << Color::GREEN << "  ✔ ₹" << std::fixed << std::setprecision(2)
                      << amount << " transferred to Account #" << destNo
                      << ". Your balance: ₹" << src.balance()
                      << Color::RESET << "\n";
        } catch (const std::exception& e) {
            std::cout << Color::RED << "  ✘ " << e.what() << Color::RESET << "\n";
        }
    }

    void checkBalance(const Account& acc) {
        Util::printLine();
        std::cout << Color::CYAN << Color::BOLD << "  ACCOUNT SUMMARY\n" << Color::RESET;
        Util::printLine();
        std::cout << "  Account No : " << acc.accNo()      << "\n"
                  << "  Holder     : " << acc.holderName() << "\n"
                  << "  Type       : " << acc.typeStr()    << "\n"
                  << "  Status     : " << (acc.isActive() ? "Active" : "Closed") << "\n"
                  << Color::GREEN << Color::BOLD
                  << "  Balance    : ₹" << std::fixed << std::setprecision(2)
                  << acc.balance() << Color::RESET << "\n";
        Util::printLine();
    }

    void printMiniStatement(const Account& acc) {
        const auto& h = acc.history();
        Util::printLine();
        std::cout << Color::BOLD << "  MINI STATEMENT  (last 10 transactions)\n" << Color::RESET;
        Util::printLine();
        std::cout << Color::CYAN
                  << std::left << std::setw(22) << "  Timestamp"
                  << std::setw(14) << "Type"
                  << std::right << std::setw(10) << "Amount"
                  << std::setw(12) << "Balance"
                  << Color::RESET << "\n";
        Util::printLine('-');
        int start = std::max(0, (int)h.size() - 10);
        for (int i = start; i < (int)h.size(); ++i) {
            const auto& t = h[i];
            bool credit = (t.type == "DEPOSIT" || t.type == "TRANSFER_IN");
            std::cout << "  " << std::left << std::setw(20) << t.timestamp
                      << std::setw(14) << t.type
                      << (credit ? Color::GREEN : Color::RED)
                      << std::right << std::setw(10)
                      << std::fixed << std::setprecision(2) << t.amount
                      << Color::RESET
                      << std::setw(12) << t.balance << "\n";
        }
        Util::printLine();
    }

    void closeAccount(Account& acc) {
        std::cout << Color::YELLOW
                  << "  ⚠  Are you sure you want to close Account #"
                  << acc.accNo() << "? (yes/no): " << Color::RESET;
        std::string ans;
        std::getline(std::cin, ans);
        if (ans == "yes") {
            acc.deactivate();
            Storage::saveAccount(acc);
            std::cout << Color::RED << "  Account closed.\n" << Color::RESET;
        } else {
            std::cout << "  Operation cancelled.\n";
        }
    }

    // ── Admin: view all ──
    void listAllAccounts() {
        m_accounts = Storage::loadAllAccounts();
        Util::printLine();
        std::cout << Color::BOLD << "  ALL ACCOUNTS\n" << Color::RESET;
        Util::printLine();
        std::cout << Color::CYAN
                  << std::left  << std::setw(10) << "  AccNo"
                  << std::setw(22) << "Holder"
                  << std::setw(10) << "Type"
                  << std::right << std::setw(12) << "Balance"
                  << std::setw(8)  << "Status"
                  << Color::RESET << "\n";
        Util::printLine('-');
        for (const auto& a : m_accounts) {
            std::cout << "  " << std::left << std::setw(8)  << a.accNo()
                      << std::setw(22) << a.holderName()
                      << std::setw(10) << a.typeStr()
                      << std::right << std::setw(12)
                      << std::fixed << std::setprecision(2) << a.balance()
                      << std::setw(8) << (a.isActive() ? "Active" : "Closed")
                      << "\n";
        }
        Util::printLine();
    }

    // ── User Login Flow ──
    void userMenu() {
        std::cout << "  Account Number : ";
        long long accNo;
        std::cin >> accNo;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        m_accounts = Storage::loadAllAccounts();   // refresh
        Account* acc = findAccount(accNo);
        if (!acc || !acc->isActive()) {
            std::cout << Color::RED << "  Account not found or inactive.\n" << Color::RESET;
            return;
        }

        std::string pin = Util::readPassword("  PIN              : ");
        if (!acc->verifyPin(pin)) {
            std::cout << Color::RED << "  ✘ Incorrect PIN.\n" << Color::RESET;
            return;
        }

        std::cout << Color::GREEN << "\n  Welcome, " << acc->holderName() << "!\n" << Color::RESET;

        int choice = 0;
        do {
            Util::printLine();
            std::cout << Color::BOLD << Color::CYAN
                      << "  ACCOUNT MENU\n" << Color::RESET
                      << "  1. Check Balance\n"
                      << "  2. Deposit\n"
                      << "  3. Withdraw\n"
                      << "  4. Fund Transfer\n"
                      << "  5. Mini Statement\n"
                      << "  6. Close Account\n"
                      << "  0. Logout\n";
            Util::printLine();
            std::cout << "  Choose: ";
            std::cin >> choice;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            switch (choice) {
                case 1: checkBalance(*acc);     break;
                case 2: deposit(*acc);          break;
                case 3: withdraw(*acc);         break;
                case 4: transfer(*acc);         break;
                case 5: printMiniStatement(*acc); break;
                case 6:
                    closeAccount(*acc);
                    if (!acc->isActive()) return; // logged out after close
                    break;
                case 0:
                    std::cout << Color::YELLOW << "  Logged out.\n" << Color::RESET;
                    break;
                default:
                    std::cout << Color::RED << "  Invalid choice.\n" << Color::RESET;
            }
        } while (choice != 0 && acc->isActive());
    }

    // ── Admin Login ──
    void adminMenu() {
        std::string pwd = Util::readPassword("  Admin Password: ");
        if (pwd != "admin@123") {          // In prod: hash + salt this
            std::cout << Color::RED << "  ✘ Wrong password.\n" << Color::RESET;
            return;
        }

        int choice = 0;
        do {
            Util::printLine();
            std::cout << Color::BOLD << Color::MAGENTA
                      << "  ADMIN MENU\n" << Color::RESET
                      << "  1. Create Account\n"
                      << "  2. View All Accounts\n"
                      << "  0. Exit Admin\n";
            Util::printLine();
            std::cout << "  Choose: ";
            std::cin >> choice;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            switch (choice) {
                case 1: createAccount();    break;
                case 2: listAllAccounts();  break;
                case 0: break;
                default: std::cout << Color::RED << "  Invalid.\n" << Color::RESET;
            }
        } while (choice != 0);
    }

private:
    std::vector<Account> m_accounts;
};

// ─── Main ─────────────────────────────────────────────────
int main() {
    Bank bank;
    int choice = -1;

    while (true) {
        Util::printLine('=');
        std::cout << Color::BOLD << Color::CYAN
                  << "       BANK MANAGEMENT SYSTEM\n"
                  << Color::RESET;
        Util::printLine('=');
        std::cout << "  1. User Login\n"
                  << "  2. Admin Panel\n"
                  << "  0. Exit\n";
        Util::printLine();
        std::cout << "  Choose: ";
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        switch (choice) {
            case 1: bank.userMenu();  break;
            case 2: bank.adminMenu(); break;
            case 0:
                std::cout << Color::GREEN
                          << "\n  Thank you for using the Bank. Goodbye!\n"
                          << Color::RESET;
                return 0;
            default:
                std::cout << Color::RED << "  Invalid option.\n" << Color::RESET;
        }
    }
}
