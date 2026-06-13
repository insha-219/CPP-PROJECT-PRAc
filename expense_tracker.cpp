/*
 * ============================================================
 *  Smart Expense Tracker
 *  Language : C++17
 *  File     : expense_tracker.cpp
 *  Features : Add expenses, categorise, monthly summary,
 *             file persistence, OOP design with classes/vectors
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <iomanip>
#include <algorithm>
#include <limits>
#include <string>

using namespace std;

// ─────────────────────────────────────────────
//  Helper: trim whitespace from both ends
// ─────────────────────────────────────────────
static string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end   = s.find_last_not_of(" \t\r\n");
    return (start == string::npos) ? "" : s.substr(start, end - start + 1);
}

// ─────────────────────────────────────────────
//  Class: Expense  –  represents one record
// ─────────────────────────────────────────────
class Expense {
public:
    int    id;
    string date;        // format: YYYY-MM-DD
    string category;
    string description;
    double amount;

    Expense() : id(0), amount(0.0) {}

    Expense(int id, const string& date, const string& category,
            const string& description, double amount)
        : id(id), date(date), category(category),
          description(description), amount(amount) {}

    // Serialise to CSV line
    string toCSV() const {
        return to_string(id) + "," + date + "," + category + ","
             + description + "," + to_string(amount);
    }

    // Deserialise from CSV line
    static Expense fromCSV(const string& line) {
        istringstream ss(line);
        string tok;
        Expense e;
        getline(ss, tok, ','); e.id          = stoi(tok);
        getline(ss, tok, ','); e.date        = trim(tok);
        getline(ss, tok, ','); e.category    = trim(tok);
        getline(ss, tok, ','); e.description = trim(tok);
        getline(ss, tok, ','); e.amount      = stod(tok);
        return e;
    }

    // Pretty-print one row
    void print() const {
        cout << left
             << setw(5)  << id
             << setw(13) << date
             << setw(16) << category
             << setw(25) << description
             << right << setw(10) << fixed << setprecision(2) << amount
             << "\n";
    }
};

// ─────────────────────────────────────────────
//  Class: ExpenseTracker  –  core application
// ─────────────────────────────────────────────
class ExpenseTracker {
private:
    vector<Expense> expenses;
    int             nextId;
    const string    filename = "expenses.csv";

    // ── Predefined categories ──
    const vector<string> categories = {
        "Food", "Transport", "Housing", "Utilities",
        "Health", "Entertainment", "Shopping", "Education", "Other"
    };

    // ── Load all records from file ──
    void loadFromFile() {
        ifstream file(filename);
        if (!file.is_open()) return;        // first run; no file yet

        string line;
        getline(file, line);                // skip header row
        while (getline(file, line)) {
            if (trim(line).empty()) continue;
            try {
                Expense e = Expense::fromCSV(line);
                expenses.push_back(e);
                if (e.id >= nextId) nextId = e.id + 1;
            } catch (...) { /* skip malformed lines */ }
        }
        file.close();
    }

    // ── Persist all records to file ──
    void saveToFile() const {
        ofstream file(filename);
        file << "ID,Date,Category,Description,Amount\n";
        for (const auto& e : expenses)
            file << e.toCSV() << "\n";
        file.close();
    }

    // ── Print table header ──
    void printHeader() const {
        cout << "\n" << string(69, '-') << "\n";
        cout << left
             << setw(5)  << "ID"
             << setw(13) << "Date"
             << setw(16) << "Category"
             << setw(25) << "Description"
             << right << setw(10) << "Amount"
             << "\n";
        cout << string(69, '-') << "\n";
    }

    // ── Validate date format YYYY-MM-DD ──
    bool validDate(const string& d) const {
        if (d.size() != 10) return false;
        if (d[4] != '-' || d[7] != '-') return false;
        return true;
    }

    // ── Pick a category from the list ──
    string pickCategory() const {
        cout << "\nCategories:\n";
        for (size_t i = 0; i < categories.size(); ++i)
            cout << "  " << i + 1 << ". " << categories[i] << "\n";
        int ch = 0;
        while (ch < 1 || ch > (int)categories.size()) {
            cout << "Select category (1-" << categories.size() << "): ";
            cin >> ch;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return categories[ch - 1];
    }

public:
    ExpenseTracker() : nextId(1) { loadFromFile(); }

    // ── Add a new expense ──
    void addExpense() {
        string date, desc;
        double amount = 0.0;

        cout << "\n--- Add New Expense ---\n";

        // Date
        do {
            cout << "Enter date (YYYY-MM-DD): ";
            getline(cin, date);
            date = trim(date);
        } while (!validDate(date));

        // Category
        string category = pickCategory();

        // Description
        cout << "Enter description: ";
        getline(cin, desc);
        desc = trim(desc);
        if (desc.empty()) desc = "N/A";

        // Amount
        cout << "Enter amount: ";
        while (!(cin >> amount) || amount <= 0) {
            cout << "Invalid amount. Enter a positive number: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        expenses.emplace_back(nextId++, date, category, desc, amount);
        saveToFile();
        cout << "✓ Expense added successfully!\n";
    }

    // ── View all expenses ──
    void viewAllExpenses() const {
        if (expenses.empty()) { cout << "\nNo expenses recorded.\n"; return; }
        printHeader();
        double total = 0.0;
        for (const auto& e : expenses) { e.print(); total += e.amount; }
        cout << string(69, '-') << "\n";
        cout << right << setw(59) << "Total: " << setw(10)
             << fixed << setprecision(2) << total << "\n\n";
    }

    // ── View by category ──
    void viewByCategory() const {
        string cat;
        cout << "\nEnter category to filter: ";
        getline(cin, cat);
        cat = trim(cat);

        bool found = false;
        double total = 0.0;
        printHeader();
        for (const auto& e : expenses) {
            if (e.category == cat) {
                e.print(); total += e.amount; found = true;
            }
        }
        if (!found) { cout << "No expenses found for category: " << cat << "\n"; return; }
        cout << string(69, '-') << "\n";
        cout << right << setw(59) << "Category Total: " << setw(10)
             << fixed << setprecision(2) << total << "\n\n";
    }

    // ── Monthly spending summary ──
    void monthlySummary() const {
        if (expenses.empty()) { cout << "\nNo expenses to summarise.\n"; return; }

        map<string, double> monthly;   // key: "YYYY-MM"
        for (const auto& e : expenses) {
            string key = e.date.substr(0, 7);  // "YYYY-MM"
            monthly[key] += e.amount;
        }

        cout << "\n--- Monthly Spending Summary ---\n";
        cout << left << setw(12) << "Month" << right << setw(12) << "Total Spent\n";
        cout << string(24, '-') << "\n";
        double grand = 0.0;
        for (const auto& [month, total] : monthly) {
            cout << left << setw(12) << month
                 << right << setw(12) << fixed << setprecision(2) << total << "\n";
            grand += total;
        }
        cout << string(24, '-') << "\n";
        cout << left << setw(12) << "Grand Total"
             << right << setw(12) << fixed << setprecision(2) << grand << "\n\n";
    }

    // ── Category breakdown ──
    void categoryBreakdown() const {
        if (expenses.empty()) { cout << "\nNo expenses to analyse.\n"; return; }

        map<string, double> catMap;
        double grand = 0.0;
        for (const auto& e : expenses) { catMap[e.category] += e.amount; grand += e.amount; }

        cout << "\n--- Category Breakdown ---\n";
        cout << left << setw(18) << "Category"
             << right << setw(12) << "Amount"
             << setw(10) << "% Share\n";
        cout << string(40, '-') << "\n";
        for (const auto& [cat, total] : catMap) {
            cout << left << setw(18) << cat
                 << right << setw(12) << fixed << setprecision(2) << total
                 << setw(9)  << fixed << setprecision(1) << (total / grand * 100) << "%\n";
        }
        cout << string(40, '-') << "\n";
        cout << left << setw(18) << "Total"
             << right << setw(12) << fixed << setprecision(2) << grand << "\n\n";
    }

    // ── Delete expense by ID ──
    void deleteExpense() {
        cout << "\nEnter expense ID to delete: ";
        int id; cin >> id;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        auto it = find_if(expenses.begin(), expenses.end(),
                          [id](const Expense& e){ return e.id == id; });
        if (it == expenses.end()) { cout << "Expense ID not found.\n"; return; }

        expenses.erase(it);
        saveToFile();
        cout << "✓ Expense #" << id << " deleted.\n";
    }

    // ── Search by description keyword ──
    void searchExpenses() const {
        cout << "\nEnter search keyword: ";
        string kw; getline(cin, kw);
        kw = trim(kw);
        transform(kw.begin(), kw.end(), kw.begin(), ::tolower);

        bool found = false;
        printHeader();
        for (const auto& e : expenses) {
            string desc = e.description;
            transform(desc.begin(), desc.end(), desc.begin(), ::tolower);
            if (desc.find(kw) != string::npos) {
                e.print(); found = true;
            }
        }
        if (!found) cout << "No matching expenses found.\n";
        cout << "\n";
    }

    // ── Main menu ──
    void run() {
        int choice = 0;
        do {
            cout << "\n╔══════════════════════════════╗\n";
            cout <<   "║   Smart Expense Tracker      ║\n";
            cout <<   "╠══════════════════════════════╣\n";
            cout <<   "║  1. Add Expense              ║\n";
            cout <<   "║  2. View All Expenses        ║\n";
            cout <<   "║  3. View by Category         ║\n";
            cout <<   "║  4. Monthly Summary          ║\n";
            cout <<   "║  5. Category Breakdown       ║\n";
            cout <<   "║  6. Search Expenses          ║\n";
            cout <<   "║  7. Delete Expense           ║\n";
            cout <<   "║  8. Exit                     ║\n";
            cout <<   "╚══════════════════════════════╝\n";
            cout << "Choose an option: ";

            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                choice = 0;
            } else {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            switch (choice) {
                case 1: addExpense();        break;
                case 2: viewAllExpenses();   break;
                case 3: viewByCategory();    break;
                case 4: monthlySummary();    break;
                case 5: categoryBreakdown(); break;
                case 6: searchExpenses();    break;
                case 7: deleteExpense();     break;
                case 8: cout << "Goodbye!\n"; break;
                default: cout << "Invalid option. Try again.\n";
            }
        } while (choice != 8);
    }
};

// ─────────────────────────────────────────────
//  Entry point
// ─────────────────────────────────────────────
int main() {
    ExpenseTracker tracker;
    tracker.run();
    return 0;
}
