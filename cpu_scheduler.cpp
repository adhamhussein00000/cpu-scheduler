// ===============================================
//  CPU Scheduling Simulator
//  Algorithms: FCFS, SJF, SRTF, Priority, Round Robin
//  Output: Gantt chart + Avg Waiting + Avg Turnaround
// ===============================================
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <queue>
#include <deque>
#include <stack>
#include <map>
#include <set>
#include <numeric>
#include <functional>
#include <climits>
#include <cmath>
using namespace std;

struct Process {
    int pid, arrival, burst, priority;
    int remaining = 0, completion = 0, waiting = 0, turnaround = 0;
};

struct Seg {            // one block in the Gantt chart
    int pid;            // -1 means CPU idle
    int start, end;
};

// ---------- helper: add block to Gantt (merges consecutive blocks of same process) ----------
void addSeg(vector<Seg>& g, int pid, int s, int e) {
    if (s >= e) return;
    if (!g.empty() && g.back().pid == pid && g.back().end == s)
        g.back().end = e;
    else
        g.push_back({pid, s, e});
}

// ---------- 1) FCFS ----------
vector<Seg> fcfs(vector<Process>& p) {
    vector<Seg> g;
    vector<int> order(p.size());
    iota(order.begin(), order.end(), 0);
    stable_sort(order.begin(), order.end(),
                [&](int a, int b) { return p[a].arrival < p[b].arrival; });
    int time = 0;
    for (int i : order) {
        if (time < p[i].arrival) {
            addSeg(g, -1, time, p[i].arrival);
            time = p[i].arrival;
        }
        addSeg(g, p[i].pid, time, time + p[i].burst);
        time += p[i].burst;
        p[i].completion = time;
    }
    return g;
}

// ---------- 2) SJF (non-preemptive)  &  Priority (non-preemptive) ----------
// byPriority = false -> SJF (smallest burst)   |  true -> Priority (smallest number = highest)
vector<Seg> nonPreemptive(vector<Process>& p, bool byPriority) {
    vector<Seg> g;
    int n = p.size(), done = 0, time = 0;
    vector<bool> finished(n, false);
    while (done < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (finished[i] || p[i].arrival > time) continue;
            if (best == -1) { best = i; continue; }
            int ki = byPriority ? p[i].priority : p[i].burst;
            int kb = byPriority ? p[best].priority : p[best].burst;
            if (ki < kb || (ki == kb && p[i].arrival < p[best].arrival)) best = i;
        }
        if (best == -1) {   // nobody arrived yet -> CPU idle until next arrival
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!finished[i]) next = min(next, p[i].arrival);
            addSeg(g, -1, time, next);
            time = next;
            continue;
        }
        addSeg(g, p[best].pid, time, time + p[best].burst);
        time += p[best].burst;
        p[best].completion = time;
        finished[best] = true;
        done++;
    }
    return g;
}

// ---------- 3) SRTF (preemptive SJF)  &  Preemptive Priority ----------
vector<Seg> preemptive(vector<Process>& p, bool byPriority) {
    vector<Seg> g;
    int n = p.size(), done = 0, time = 0;
    for (auto& x : p) x.remaining = x.burst;
    while (done < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (p[i].remaining == 0 || p[i].arrival > time) continue;
            if (best == -1) { best = i; continue; }
            int ki = byPriority ? p[i].priority : p[i].remaining;
            int kb = byPriority ? p[best].priority : p[best].remaining;
            if (ki < kb || (ki == kb && p[i].arrival < p[best].arrival)) best = i;
        }
        if (best == -1) {
            addSeg(g, -1, time, time + 1);
            time++;
            continue;
        }
        addSeg(g, p[best].pid, time, time + 1);   // run one time unit
        time++;
        p[best].remaining--;
        if (p[best].remaining == 0) {
            p[best].completion = time;
            done++;
        }
    }
    return g;
}

// ---------- 4) Round Robin ----------
vector<Seg> roundRobin(vector<Process>& p, int quantum) {
    vector<Seg> g;
    int n = p.size(), time = 0, next = 0, done = 0;
    for (auto& x : p) x.remaining = x.burst;

    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    stable_sort(order.begin(), order.end(),
                [&](int a, int b) { return p[a].arrival < p[b].arrival; });

    queue<int> q;
    while (done < n) {
        while (next < n && p[order[next]].arrival <= time) q.push(order[next++]);
        if (q.empty()) {                       // CPU idle until next arrival
            int t = p[order[next]].arrival;
            addSeg(g, -1, time, t);
            time = t;
            continue;
        }
        int i = q.front(); q.pop();
        int run = min(quantum, p[i].remaining);
        addSeg(g, p[i].pid, time, time + run);
        time += run;
        p[i].remaining -= run;
        // processes that arrived while this one was running enter the queue BEFORE it
        while (next < n && p[order[next]].arrival <= time) q.push(order[next++]);
        if (p[i].remaining > 0) q.push(i);
        else { p[i].completion = time; done++; }
    }
    return g;
}

// ---------- Print Gantt chart ----------
string center(const string& s, int w) {
    int left = (w - (int)s.size()) / 2;
    int right = w - (int)s.size() - left;
    return string(left, ' ') + s + string(right, ' ');
}

void printGantt(const vector<Seg>& g) {
    const int W = 6;
    string top = "|", bottom = to_string(g.front().start);
    string line = "+";
    for (auto& s : g) {
        string label = (s.pid == -1) ? "Idle" : "P" + to_string(s.pid);
        top += center(label, W) + "|";
        line += string(W, '-') + "+";
        size_t pos = top.size() - 1;
        while (bottom.size() < pos) bottom += ' ';
        bottom += to_string(s.end);
    }
    cout << "\nGantt Chart:\n" << line << "\n" << top << "\n" << line << "\n" << bottom << "\n";
}

// ---------- Metrics ----------
// returns {avgWaiting, avgTurnaround}
pair<double, double> calcMetrics(vector<Process>& p) {
    double sw = 0, st = 0;
    for (auto& x : p) {
        x.turnaround = x.completion - x.arrival;     // TAT = CT - AT
        x.waiting = x.turnaround - x.burst;          // WT  = TAT - BT
        sw += x.waiting;
        st += x.turnaround;
    }
    return {sw / p.size(), st / p.size()};
}

void printTable(const vector<Process>& p) {
    cout << "\n" << left << setw(6) << "PID" << setw(9) << "Arrival" << setw(8) << "Burst"
         << setw(10) << "Priority" << setw(12) << "Completion" << setw(12) << "Turnaround"
         << setw(8) << "Waiting" << "\n";
    cout << string(65, '-') << "\n";
    for (auto& x : p)
        cout << left << setw(6) << x.pid << setw(9) << x.arrival << setw(8) << x.burst
             << setw(10) << x.priority << setw(12) << x.completion << setw(12) << x.turnaround
             << setw(8) << x.waiting << "\n";
}

// ---------- Run one algorithm on a COPY of the data ----------
// choice: 1 FCFS, 2 SJF, 3 SRTF, 4 Priority(non-pre), 5 Priority(pre), 6 RR
pair<double, double> runAlgorithm(const vector<Process>& original, int choice,
                                  int quantum, bool show, string& name) {
    vector<Process> p = original;
    vector<Seg> g;
    switch (choice) {
        case 1: name = "FCFS";                    g = fcfs(p); break;
        case 2: name = "SJF (Non-Preemptive)";    g = nonPreemptive(p, false); break;
        case 3: name = "SRTF (Preemptive SJF)";   g = preemptive(p, false); break;
        case 4: name = "Priority (Non-Preemptive)"; g = nonPreemptive(p, true); break;
        case 5: name = "Priority (Preemptive)";   g = preemptive(p, true); break;
        case 6: name = "Round Robin (q=" + to_string(quantum) + ")";
                g = roundRobin(p, quantum); break;
    }
    auto m = calcMetrics(p);
    if (show) {
        cout << "\n========== " << name << " ==========";
        printGantt(g);
        printTable(p);
        cout << fixed << setprecision(2);
        cout << "\nAverage Waiting Time    = " << m.first;
        cout << "\nAverage Turnaround Time = " << m.second << "\n";
    }
    return m;
}

// ---------- Recommend the best algorithm for the current processes ----------
// "Best" = lowest average waiting time. Ties -> lower average turnaround.
// Still tied -> the simpler algorithm (the one listed first).
void recommendBest(const vector<Process>& procs, int quantum) {
    const double EPS = 1e-9;
    vector<string> names;
    vector<pair<double, double>> m;
    int best = 0;
    for (int a = 1; a <= 6; a++) {
        string name;
        auto r = runAlgorithm(procs, a, quantum, false, name);
        names.push_back(name);
        m.push_back(r);
        if (r.first < m[best].first - EPS ||
            (fabs(r.first - m[best].first) <= EPS && r.second < m[best].second - EPS))
            best = a - 1;
    }
    cout << "\n" << left << setw(30) << "Algorithm" << setw(18) << "Avg Waiting"
         << setw(16) << "Avg Turnaround" << "\n" << string(70, '-') << "\n" << fixed << setprecision(2);
    for (int i = 0; i < 6; i++)
        cout << left << setw(30) << names[i] << setw(18) << m[i].first << setw(16) << m[i].second
             << (i == best ? "<== BEST" : "") << "\n";

    cout << "\nRecommended algorithm: " << names[best] << "\n"
         << "  It gives the lowest average waiting time (" << m[best].first
         << ") and average turnaround time (" << m[best].second << ").\n";
    if (best == 0)
        cout << "  FCFS is already optimal here, so nothing fancier is needed.\n";
    else if (m[0].first > EPS)
        cout << "  That is " << (m[0].first - m[best].first) / m[0].first * 100
             << "% less waiting than FCFS.\n";
    string ties;
    for (int i = 0; i < 6; i++)
        if (i != best && fabs(m[i].first - m[best].first) <= EPS && fabs(m[i].second - m[best].second) <= EPS)
            ties += (ties.empty() ? "" : ", ") + names[i];
    if (!ties.empty())
        cout << "  Same result with: " << ties << " (the simpler one was picked).\n";
    cout << "  Note: Priority algorithms follow the priority numbers you entered,\n"
         << "  so they are not designed to minimise waiting time.\n";

    string name;                                   // show the winner in detail
    runAlgorithm(procs, best + 1, quantum, true, name);
}

// ---------- Input ----------
int readInt(const string& msg, int minVal) {
    int x;
    while (true) {
        cout << msg;
        if (cin >> x && x >= minVal) return x;
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Invalid input, try again.\n";
    }
}

vector<Process> readProcesses() {
    int n = readInt("Number of processes: ", 1);
    vector<Process> p(n);
    for (int i = 0; i < n; i++) {
        cout << "--- Process " << i + 1 << " ---\n";
        p[i].pid = i + 1;
        p[i].arrival = readInt("  Arrival time: ", 0);
        p[i].burst = readInt("  Burst time  : ", 1);
        p[i].priority = readInt("  Priority (smaller = higher): ", 0);
    }
    return p;
}

vector<Process> sampleProcesses() {
    // pid, arrival, burst, priority
    int d[5][4] = {{1, 0, 8, 3}, {2, 1, 4, 1}, {3, 2, 9, 4}, {4, 3, 5, 2}, {5, 4, 2, 5}};
    vector<Process> p(5);
    for (int i = 0; i < 5; i++) {
        p[i].pid = d[i][0]; p[i].arrival = d[i][1];
        p[i].burst = d[i][2]; p[i].priority = d[i][3];
    }
    return p;
}

void printMenu() {
    cout << "\n=========== CPU Scheduling Simulator ===========\n"
         << " 1) FCFS\n"
         << " 2) SJF (Non-Preemptive)\n"
         << " 3) SRTF (Preemptive SJF)\n"
         << " 4) Priority (Non-Preemptive)\n"
         << " 5) Priority (Preemptive)\n"
         << " 6) Round Robin\n"
         << " 7) Compare ALL algorithms\n"
         << " 8) Enter new processes\n"
         << " 9) Use sample data\n"
         << "10) Recommend BEST algorithm\n"
         << " 0) Exit\n"
         << "================================================\n";
}

int main() {
    vector<Process> procs = readProcesses();
    while (true) {
        printMenu();
        int c = readInt("Your choice: ", 0);
        if (c == 0) break;
        string name;
        if (c >= 1 && c <= 5) {
            runAlgorithm(procs, c, 0, true, name);
        } else if (c == 6) {
            int q = readInt("Time quantum: ", 1);
            runAlgorithm(procs, 6, q, true, name);
        } else if (c == 7) {
            int q = readInt("Time quantum for Round Robin: ", 1);
            cout << "\n" << left << setw(30) << "Algorithm" << setw(18) << "Avg Waiting"
                 << "Avg Turnaround\n" << string(64, '-') << "\n" << fixed << setprecision(2);
            for (int a = 1; a <= 6; a++) {
                auto m = runAlgorithm(procs, a, q, false, name);
                cout << left << setw(30) << name << setw(18) << m.first << m.second << "\n";
            }
        } else if (c == 10) {
            int q = readInt("Time quantum for Round Robin: ", 1);
            recommendBest(procs, q);
        } else if (c == 8) {
            procs = readProcesses();
        } else if (c == 9) {
            procs = sampleProcesses();
            cout << "Sample data loaded (5 processes).\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
    cout << "Bye!\n";
    return 0;
}
