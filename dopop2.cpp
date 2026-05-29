#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <climits>
#include <cctype>
#include <cstdlib>
#include <algorithm>

using namespace std;

struct Denomination {
    int value;
    int count;
};

vector<int> extractNumbers(const string& s) {
    vector<int> result;
    string numStr;
    for (size_t i = 0; i < s.length(); i++) {
        if (isdigit(s[i]) || s[i] == '-') {
            numStr += s[i];
        }
        else if (!numStr.empty()) {
            result.push_back(atoi(numStr.c_str()));
            numStr.clear();
        }
    }
    if (!numStr.empty()) {
        result.push_back(atoi(numStr.c_str()));
    }
    return result;
}

bool parseInput(const string& content, vector<Denomination>& wallet, int& amount, string& strategy) {
    size_t walletPos = content.find("\"wallet\"");
    if (walletPos == string::npos) return false;

    size_t arrStart = content.find('[', walletPos);
    if (arrStart == string::npos) return false;

    int bracketCount = 0;
    size_t arrEnd = arrStart;
    for (size_t i = arrStart; i < content.size(); i++) {
        if (content[i] == '[') bracketCount++;
        if (content[i] == ']') {
            bracketCount--;
            if (bracketCount == 0) {
                arrEnd = i;
                break;
            }
        }
    }

    string walletContent = content.substr(arrStart + 2, arrEnd - arrStart - 2);

    size_t pos = 0;
    while (pos < walletContent.size()) {
        size_t start = walletContent.find('[', pos);
        if (start == string::npos) break;

        size_t end = walletContent.find(']', start);
        if (end == string::npos) break;

        string pairStr = walletContent.substr(start + 1, end - start - 1);
        vector<int> nums = extractNumbers(pairStr);

        if (nums.size() >= 2) {
            wallet.push_back({ nums[0], nums[1] });
        }

        pos = end + 1;
    }

    size_t amountPos = content.find("\"amount\"");
    if (amountPos == string::npos) return false;

    size_t colonPos = content.find(':', amountPos);
    if (colonPos == string::npos) return false;

    size_t numStart = colonPos + 1;
    while (numStart < content.size() && (content[numStart] == ' ' || content[numStart] == '\t' || content[numStart] == '\n' || content[numStart] == '\r')) {
        numStart++;
    }

    string numStr;
    while (numStart < content.size() && (isdigit(content[numStart]) || content[numStart] == '-')) {
        numStr += content[numStart];
        numStart++;
    }

    if (numStr.empty()) return false;
    amount = atoi(numStr.c_str());

    size_t stratPos = content.find("\"strategy\"");
    if (stratPos == string::npos) return false;

    colonPos = content.find(':', stratPos);
    if (colonPos == string::npos) return false;

    size_t quote1 = content.find('"', colonPos + 1);
    if (quote1 == string::npos) return false;

    size_t quote2 = content.find('"', quote1 + 1);
    if (quote2 == string::npos) return false;

    strategy = content.substr(quote1 + 1, quote2 - quote1 - 1);

    return !wallet.empty() && amount > 0;
}

// глобальные переменные
vector<int> g_bestSolution;
int g_bestValue;
vector<Denomination> g_denoms;
int g_targetAmount;

// max
void dfsMax(int idx, int rem, vector<int>& current) {
    if (rem == 0) {
        int weight = 0;
        for (size_t i = 0; i < current.size(); i++) {
            weight += current[i] * g_denoms[i].value;
        }
        if (weight > g_bestValue) {
            g_bestValue = weight;
            g_bestSolution = current;
        }
        return;
    }

    if (idx >= (int)g_denoms.size()) return;

    int val = g_denoms[idx].value;
    int maxTake = min(g_denoms[idx].count, rem / val);

    for (int take = maxTake; take >= 0; take--) {
        current[idx] = take;
        dfsMax(idx + 1, rem - take * val, current);
    }
    current[idx] = 0;
}

bool solveMax(const vector<Denomination>& wallet, int amount, vector<pair<int, int> >& result) {
    g_denoms = wallet;
    for (size_t i = 0; i < g_denoms.size(); i++) {
        for (size_t j = i + 1; j < g_denoms.size(); j++) {
            if (g_denoms[i].value < g_denoms[j].value) {
                swap(g_denoms[i], g_denoms[j]);
            }
        }
    }

    g_targetAmount = amount;
    g_bestValue = -1;
    g_bestSolution.assign(g_denoms.size(), 0);

    vector<int> current(g_denoms.size(), 0);
    dfsMax(0, amount, current);

    if (g_bestValue == -1) return false;

    for (size_t i = 0; i < g_bestSolution.size(); i++) {
        if (g_bestSolution[i] > 0) {
            result.push_back(make_pair(g_denoms[i].value, g_bestSolution[i]));
        }
    }

    for (size_t i = 0; i < result.size(); i++) {
        for (size_t j = i + 1; j < result.size(); j++) {
            if (result[i].first > result[j].first) {
                swap(result[i], result[j]);
            }
        }
    }

    return true;
}

// min
void dfsMin(int idx, int rem, vector<int>& current) {
    if (rem == 0) {
        int weight = 0;
        for (size_t i = 0; i < current.size(); i++) {
            weight += current[i] * (10000 - g_denoms[i].value);
        }
        if (weight > g_bestValue) {
            g_bestValue = weight;
            g_bestSolution = current;
        }
        return;
    }

    if (idx >= (int)g_denoms.size()) return;

    int val = g_denoms[idx].value;
    int maxTake = min(g_denoms[idx].count, rem / val);

    for (int take = maxTake; take >= 0; take--) {
        current[idx] = take;
        dfsMin(idx + 1, rem - take * val, current);
    }
    current[idx] = 0;
}

bool solveMin(const vector<Denomination>& wallet, int amount, vector<pair<int, int> >& result) {
    g_denoms = wallet;
    for (size_t i = 0; i < g_denoms.size(); i++) {
        for (size_t j = i + 1; j < g_denoms.size(); j++) {
            if (g_denoms[i].value < g_denoms[j].value) {
                swap(g_denoms[i], g_denoms[j]);
            }
        }
    }

    g_targetAmount = amount;
    g_bestValue = -1;
    g_bestSolution.assign(g_denoms.size(), 0);

    vector<int> current(g_denoms.size(), 0);
    dfsMin(0, amount, current);

    if (g_bestValue == -1) return false;

    for (size_t i = 0; i < g_bestSolution.size(); i++) {
        if (g_bestSolution[i] > 0) {
            result.push_back(make_pair(g_denoms[i].value, g_bestSolution[i]));
        }
    }

    for (size_t i = 0; i < result.size(); i++) {
        for (size_t j = i + 1; j < result.size(); j++) {
            if (result[i].first > result[j].first) {
                swap(result[i], result[j]);
            }
        }
    }

    return true;
}

// uniform
int g_bestDiff;

void dfsUniform(int idx, int rem, vector<int>& current) {
    if (rem == 0) {
        int maxCnt = 0, minCnt = INT_MAX;
        for (size_t i = 0; i < current.size(); i++) {
            int cnt = current[i];
            if (cnt > maxCnt) maxCnt = cnt;
            if (cnt < minCnt) minCnt = cnt;
        }
        int diff = maxCnt - minCnt;

        if (diff < g_bestDiff) {
            g_bestDiff = diff;
            g_bestSolution = current;
        }
        return;
    }

    if (idx >= (int)g_denoms.size()) return;

    int val = g_denoms[idx].value;
    int maxTake = min(g_denoms[idx].count, rem / val);

    for (int take = maxTake; take >= 0; take--) {
        current[idx] = take;
        dfsUniform(idx + 1, rem - take * val, current);
    }
    current[idx] = 0;
}

bool solveUniform(const vector<Denomination>& wallet, int amount, vector<pair<int, int> >& result) {
    g_denoms = wallet;
    for (size_t i = 0; i < g_denoms.size(); i++) {
        for (size_t j = i + 1; j < g_denoms.size(); j++) {
            if (g_denoms[i].value < g_denoms[j].value) {
                swap(g_denoms[i], g_denoms[j]);
            }
        }
    }

    g_targetAmount = amount;
    g_bestDiff = INT_MAX;
    g_bestSolution.assign(g_denoms.size(), 0);

    vector<int> current(g_denoms.size(), 0);
    dfsUniform(0, amount, current);

    if (g_bestDiff == INT_MAX) return false;

    for (size_t i = 0; i < g_bestSolution.size(); i++) {
        if (g_bestSolution[i] > 0) {
            result.push_back(make_pair(g_denoms[i].value, g_bestSolution[i]));
        }
    }

    for (size_t i = 0; i < result.size(); i++) {
        for (size_t j = i + 1; j < result.size(); j++) {
            if (result[i].first > result[j].first) {
                swap(result[i], result[j]);
            }
        }
    }

    return true;
}

int main() {
    ifstream in("input.json");
    ofstream out("output.json");

    if (!in.is_open()) {
        out << "[]" << endl;
        return 1;
    }

    string content((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();

    vector<Denomination> wallet;
    int amount = 0;
    string strategy;

    if (!parseInput(content, wallet, amount, strategy)) {
        out << "[]" << endl;
        return 0;
    }

    vector<pair<int, int> > result;
    bool solved = false;

    if (strategy == "MAX") {
        solved = solveMax(wallet, amount, result);
    }
    else if (strategy == "MIN") {
        solved = solveMin(wallet, amount, result);
    }
    else if (strategy == "UNIFORM") {
        solved = solveUniform(wallet, amount, result);
    }

    if (!solved || result.empty()) {
        out << "[]" << endl;
        return 0;
    }

    out << "[\n";
    out << "{\n";
    out << "\"dispense\": [";
    for (size_t i = 0; i < result.size(); i++) {
        out << "[" << result[i].first << ", " << result[i].second << "]";
        if (i != result.size() - 1) out << ", ";
    }
    out << "]\n";
    out << "}\n";
    out << "]" << endl;

    return 0;
}