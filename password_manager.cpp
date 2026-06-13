/*
 * ============================================================
 *  Password Manager
 *  Language : C++17
 *  File     : password_manager.cpp
 *  Features : Store / search / update / delete credentials,
 *             XOR-based obfuscation, file persistence
 * ============================================================
 *
 *  NOTE ON SECURITY: This project uses a simple XOR cipher
 *  for demonstration of file-handling concepts. In production
 *  software, always use a vetted library (e.g. libsodium).
 *
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <string>
#include <ctime>

using namespace std;

// ─────────────────────────────────────────────
//  Simple XOR obfuscation key
// ─────────────────────────────────────────────
static const char XOR_KEY = 0x5A;

static string xorCipher(const string& s) {
    string out = s;
    for (char& c : out) c ^= XOR_KEY;
    return out;
}

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    return (a == string::npos) ? "" : s.substr(a, b - a + 1);
}

// ─────────────────────────────────────────────
//  Class: Credential
// ─────────────────────────────────────────────
class Credential {
public:
    int    id;
    string website;
    string username;
    string password;     // stored in memory in plaintext; obfuscated on disk
    string category;     // e.g. Social, Banking, Work
    string createdAt;

    Credential() : id(0) {}

    Credential(int id, const string& website, const string& username,
               const string& password, const string& category, const string& ts)
        : id(id), website(website), username(username),
          password(password), category(category), createdAt(ts) {}

    // Serialise: passwords are XOR-encoded before writing
    string toCSV() const {
        return to_string(id)    + "|" +
               website          + "|" +
               username         + "|" +
               xorCipher(password) + "|" +
               category         + "|" +
               createdAt;
    }

    // Deserialise: decode password after reading
    static Credential fromCSV(const string& line) {
        istringstream ss(line);
        string tok;
        Credential c;
        getline(ss, tok, '|'); c.id        = stoi(tok);
        getline(ss, tok, '|'); c.website   = trim(tok);
        getline(ss, tok, '|'); c.username  = trim(tok);
        getline(ss, tok, '|'); c.password  = xorCipher(trim(tok));  // decode
        getline(ss, tok, '|'); c.category  = trim(tok);
        getline(ss, tok, '|'); c.createdAt = trim(tok);
        return c;
    }

    void print(bool showPass = false) const {
        string displayPass = showPass ? password : string(password.size(), '*');
        cout << left
             << setw(5)  << id
             << setw(22) << website
             << setw(22) << username
             << setw(20) << displayPass
             << setw(14) << category
             << createdAt << "\n";
    }
};

// ─────────────────────────────────────────────
//  Class: PasswordManager  –  core app
// ─────────────────────────────────────────────
class PasswordManager {
private:
    vector<Credential> creds;
    int                nextId   = 1;
    bool               loggedIn = false;
    const string       dataFile = "vault.dat";
    const string       MASTER   = "admin123";   // master password (demo only)

    const vector<string> categories = {
        "Social", "Banking", "Work", "Shopping", "Email",
        "Gaming", "Streaming", "Other"
    };

    // ── Load from encrypted file ──
    void load() {
        ifstream f(dataFile);
        if (!f.is_open()) return;
        string line;
        getline(f, line);  // skip header
        while (getline(f, line)) {
            if (trim(line).empty()) continue;
            try {
                Credential c = Credential::fromCSV(line);
                creds.push_back(c);
                if (c.id >= nextId) nextId = c.id + 1;
            } catch (...) {}
        }
    }

    // ── Save (obfuscated) to file ──
    void save() const {
        ofstream f(dataFile);
        f << "ID|Website|Username|Password|Category|CreatedAt\n";
        for (const auto& c : creds)
            f << c.toCSV() << "\n";
    }

    // ── Timestamp string ──
    static string timestamp() {
        time_t now = time(nullptr);
        char buf[20];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&now));
        return buf;
    }

    // ── Print table header ──
    void printHeader(bool showPass) const {
        cout << "\n" << string(100, '-') << "\n";
        cout << left
             << setw(5)  << "ID"
             << setw(22) << "Website"
             << setw(22) << "Username"
             << setw(20) << (showPass ? "Password" : "Password (hidden)")
             << setw(14) << "Category"
             << "Created\n";
        cout << string(100, '-') << "\n";
    }

    // ── Pick category ──
    string pickCategory() const {
        cout << "\nCategories:\n";
        for (int i = 0; i < (int)categories.size(); ++i)
            cout << "  " << i + 1 << ". " << categories[i] << "\n";
        int ch = 0;
        while (ch < 1 || ch > (int)categories.size()) {
            cout << "Select (1-" << categories.size() << "): ";
            cin >> ch;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return categories[ch - 1];
    }

    // ── Password strength checker ──
    static void checkStrength(const string& pw) {
        int score = 0;
        bool hasUpper = false, hasLower = false, hasDigit = false, hasSpec = false;
        for (char c : pw) {
            if (isupper(c)) hasUpper = true;
            if (islower(c)) hasLower = true;
            if (isdigit(c)) hasDigit = true;
            if (ispunct(c)) hasSpec  = true;
        }
        score += (pw.size() >= 8)  ? 1 : 0;
        score += (pw.size() >= 12) ? 1 : 0;
        score += hasUpper ? 1 : 0;
        score += hasLower ? 1 : 0;
        score += hasDigit ? 1 : 0;
        score += hasSpec  ? 1 : 0;

        string rating;
        if      (score <= 2) rating = "Weak   ⚠";
        else if (score <= 4) rating = "Medium ▲";
        else                 rating = "Strong ✓";
        cout << "  Password strength: " << rating << "\n";
    }

public:
    // ── Master login ──
    bool login() {
        cout << "\n=== Password Manager Vault ===\n";
        cout << "Enter master password: ";
        string input;
        getline(cin, input);
        if (input == MASTER) {
            loggedIn = true;
            load();
            cout << "✓ Access granted.\n";
            return true;
        }
        cout << "✗ Wrong password.\n";
        return false;
    }

    // ── Add credential ──
    void addCredential() {
        cout << "\n--- Add New Credential ---\n";
        string website, username, password;

        cout << "Website/App name : "; getline(cin, website);  website  = trim(website);
        cout << "Username/Email   : "; getline(cin, username); username = trim(username);
        cout << "Password         : "; getline(cin, password); password = trim(password);
        checkStrength(password);

        string cat = pickCategory();
        creds.emplace_back(nextId++, website, username, password, cat, timestamp());
        save();
        cout << "✓ Credential saved.\n";
    }

    // ── View all ──
    void viewAll() {
        if (creds.empty()) { cout << "\nVault is empty.\n"; return; }
        int ch = 0;
        cout << "Show passwords? (1=Yes / 2=No): ";
        cin >> ch; cin.ignore(numeric_limits<streamsize>::max(), '\n');
        bool show = (ch == 1);

        printHeader(show);
        for (const auto& c : creds) c.print(show);
        cout << string(100, '-') << "\n";
    }

    // ── Search ──
    void searchCredential() {
        cout << "\nSearch by website/keyword: ";
        string kw; getline(cin, kw);
        transform(kw.begin(), kw.end(), kw.begin(), ::tolower);

        bool found = false;
        printHeader(true);
        for (const auto& c : creds) {
            string site = c.website;
            transform(site.begin(), site.end(), site.begin(), ::tolower);
            if (site.find(kw) != string::npos) {
                c.print(true); found = true;
            }
        }
        if (!found) cout << "No matching credentials found.\n";
        cout << string(100, '-') << "\n";
    }

    // ── Update credential ──
    void updateCredential() {
        cout << "\nEnter ID to update: ";
        int id; cin >> id;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        auto it = find_if(creds.begin(), creds.end(),
                          [id](const Credential& c){ return c.id == id; });
        if (it == creds.end()) { cout << "ID not found.\n"; return; }

        cout << "Current -> Website: " << it->website
             << "  Username: " << it->username << "\n";

        cout << "New Website  (Enter to keep [" << it->website << "]): ";
        string inp; getline(cin, inp);
        if (!trim(inp).empty()) it->website = trim(inp);

        cout << "New Username (Enter to keep [" << it->username << "]): ";
        getline(cin, inp);
        if (!trim(inp).empty()) it->username = trim(inp);

        cout << "New Password (Enter to keep): ";
        getline(cin, inp);
        if (!trim(inp).empty()) {
            it->password = trim(inp);
            checkStrength(it->password);
        }

        it->createdAt = timestamp();   // mark as updated
        save();
        cout << "✓ Credential updated.\n";
    }

    // ── Delete credential ──
    void deleteCredential() {
        cout << "\nEnter ID to delete: ";
        int id; cin >> id;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        auto it = find_if(creds.begin(), creds.end(),
                          [id](const Credential& c){ return c.id == id; });
        if (it == creds.end()) { cout << "ID not found.\n"; return; }

        cout << "Delete [" << it->website << " / " << it->username << "]? (y/n): ";
        char confirm; cin >> confirm;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (tolower(confirm) == 'y') {
            creds.erase(it);
            save();
            cout << "✓ Credential deleted.\n";
        } else {
            cout << "Cancelled.\n";
        }
    }

    // ── Category filter ──
    void viewByCategory() {
        string cat = pickCategory();
        bool found = false;
        printHeader(false);
        for (const auto& c : creds) {
            if (c.category == cat) { c.print(false); found = true; }
        }
        if (!found) cout << "No credentials in category: " << cat << "\n";
        cout << string(100, '-') << "\n";
    }

    // ── Vault statistics ──
    void showStats() const {
        cout << "\n--- Vault Statistics ---\n";
        cout << "Total entries: " << creds.size() << "\n";
        map<string, int> catCount;
        for (const auto& c : creds) catCount[c.category]++;
        for (const auto& [cat, cnt] : catCount)
            cout << "  " << left << setw(14) << cat << ": " << cnt << "\n";
    }

    // ── Main menu ──
    void run() {
        if (!login()) return;

        int choice;
        do {
            cout << "\n╔═════════════════════════════╗\n";
            cout <<   "║     Password Manager        ║\n";
            cout <<   "╠═════════════════════════════╣\n";
            cout <<   "║  1. Add Credential          ║\n";
            cout <<   "║  2. View All                ║\n";
            cout <<   "║  3. Search                  ║\n";
            cout <<   "║  4. Update Credential       ║\n";
            cout <<   "║  5. Delete Credential       ║\n";
            cout <<   "║  6. View by Category        ║\n";
            cout <<   "║  7. Vault Statistics        ║\n";
            cout <<   "║  8. Exit                    ║\n";
            cout <<   "╚═════════════════════════════╝\n";
            cout << "Choose: ";

            if (!(cin >> choice)) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                choice = 0;
            } else {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }

            switch (choice) {
                case 1: addCredential();    break;
                case 2: viewAll();          break;
                case 3: searchCredential(); break;
                case 4: updateCredential(); break;
                case 5: deleteCredential(); break;
                case 6: viewByCategory();   break;
                case 7: showStats();        break;
                case 8: cout << "Vault locked. Goodbye!\n"; break;
                default: cout << "Invalid choice.\n";
            }
        } while (choice != 8);
    }
};

// ─────────────────────────────────────────────
//  Entry point
// ─────────────────────────────────────────────
int main() {
    PasswordManager pm;
    pm.run();
    return 0;
}
