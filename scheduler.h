// ===============================================
//  scheduler.h  -  Scheduling algorithms (no input/output here)
//  FCFS, SJF, SRTF, Priority (pre / non-pre), Round Robin
// ===============================================
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <queue>
#include <string>
#include <vector>

struct Process {
    int pid = 0, arrival = 0, burst = 1, priority = 0;
    int remaining = 0, completion = 0, waiting = 0, turnaround = 0;
};

struct Seg {            // one block in the Gantt chart
    int pid;            // -1 means CPU idle
    int start, end;
};

struct Result {
    std::string name;
    std::vector<Seg> gantt;
    std::vector<Process> procs;
    double avgWaiting = 0, avgTurnaround = 0;
};

// add block to Gantt (merges consecutive blocks of the same process)
inline void addSeg(std::vector<Seg>& g, int pid, int s, int e) {
    if (s >= e) return;
    if (!g.empty() && g.back().pid == pid && g.back().end == s)
        g.back().end = e;
    else
        g.push_back({pid, s, e});
}

// ---------- 1) FCFS ----------
inline std::vector<Seg> fcfs(std::vector<Process>& p) {
    std::vector<Seg> g;
    std::vector<int> order(p.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(),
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

// ---------- 2) SJF / Priority (non-preemptive) ----------
inline std::vector<Seg> nonPreemptive(std::vector<Process>& p, bool byPriority) {
    std::vector<Seg> g;
    int n = (int)p.size(), done = 0, time = 0;
    std::vector<bool> finished(n, false);
    while (done < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (finished[i] || p[i].arrival > time) continue;
            if (best == -1) { best = i; continue; }
            int ki = byPriority ? p[i].priority : p[i].burst;
            int kb = byPriority ? p[best].priority : p[best].burst;
            if (ki < kb || (ki == kb && p[i].arrival < p[best].arrival)) best = i;
        }
        if (best == -1) {   // CPU idle until next arrival
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!finished[i]) next = std::min(next, p[i].arrival);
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

// ---------- 3) SRTF / Priority (preemptive) ----------
inline std::vector<Seg> preemptive(std::vector<Process>& p, bool byPriority) {
    std::vector<Seg> g;
    int n = (int)p.size(), done = 0, time = 0;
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
        if (best == -1) { addSeg(g, -1, time, time + 1); time++; continue; }
        addSeg(g, p[best].pid, time, time + 1);   // run one time unit
        time++;
        p[best].remaining--;
        if (p[best].remaining == 0) { p[best].completion = time; done++; }
    }
    return g;
}

// ---------- 4) Round Robin ----------
inline std::vector<Seg> roundRobin(std::vector<Process>& p, int quantum) {
    std::vector<Seg> g;
    int n = (int)p.size(), time = 0, next = 0, done = 0;
    for (auto& x : p) x.remaining = x.burst;
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(),
                     [&](int a, int b) { return p[a].arrival < p[b].arrival; });
    std::queue<int> q;
    while (done < n) {
        while (next < n && p[order[next]].arrival <= time) q.push(order[next++]);
        if (q.empty()) {
            int t = p[order[next]].arrival;
            addSeg(g, -1, time, t);
            time = t;
            continue;
        }
        int i = q.front(); q.pop();
        int run = std::min(quantum, p[i].remaining);
        addSeg(g, p[i].pid, time, time + run);
        time += run;
        p[i].remaining -= run;
        while (next < n && p[order[next]].arrival <= time) q.push(order[next++]);
        if (p[i].remaining > 0) q.push(i);
        else { p[i].completion = time; done++; }
    }
    return g;
}

// ---------- Run one algorithm on a COPY of the data ----------
// choice: 1 FCFS, 2 SJF, 3 SRTF, 4 Priority(non-pre), 5 Priority(pre), 6 Round Robin
inline Result runAlgorithm(std::vector<Process> p, int choice, int quantum) {
    Result r;
    switch (choice) {
        case 1: r.name = "FCFS";                      r.gantt = fcfs(p); break;
        case 2: r.name = "SJF (Non-Preemptive)";      r.gantt = nonPreemptive(p, false); break;
        case 3: r.name = "SRTF (Preemptive SJF)";     r.gantt = preemptive(p, false); break;
        case 4: r.name = "Priority (Non-Preemptive)"; r.gantt = nonPreemptive(p, true); break;
        case 5: r.name = "Priority (Preemptive)";     r.gantt = preemptive(p, true); break;
        default: r.name = "Round Robin (q=" + std::to_string(quantum) + ")";
                 r.gantt = roundRobin(p, quantum); break;
    }
    double sw = 0, st = 0;
    for (auto& x : p) {
        x.turnaround = x.completion - x.arrival;   // TAT = CT - AT
        x.waiting = x.turnaround - x.burst;        // WT  = TAT - BT
        sw += x.waiting;
        st += x.turnaround;
    }
    r.avgWaiting = sw / p.size();
    r.avgTurnaround = st / p.size();
    r.procs = p;
    return r;
}

// ---------- Recommendation: which algorithm solves THIS problem best? ----------
// "Best" = lowest average waiting time. Ties -> lower average turnaround.
// Still tied -> the simpler algorithm (the one listed first, less overhead).
struct Recommendation {
    std::vector<Result> all;   // results of the 6 algorithms (same order as runAlgorithm choice 1..6)
    int bestIndex = 0;         // index of the winner inside 'all'
    std::string reason;        // short human-readable explanation
};

inline std::string fmt2(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", v);
    return b;
}

inline Recommendation recommend(const std::vector<Process>& p, int quantum) {
    const double EPS = 1e-9;
    Recommendation rec;
    for (int a = 1; a <= 6; a++) {
        rec.all.push_back(runAlgorithm(p, a, quantum));
        const Result& r = rec.all.back();
        const Result& b = rec.all[rec.bestIndex];
        if (r.avgWaiting < b.avgWaiting - EPS ||
            (std::fabs(r.avgWaiting - b.avgWaiting) <= EPS && r.avgTurnaround < b.avgTurnaround - EPS))
            rec.bestIndex = (int)rec.all.size() - 1;
    }
    const Result& best = rec.all[rec.bestIndex];
    const Result& fcfsRes = rec.all[0];
    rec.reason = best.name + " gives the lowest average waiting time (" + fmt2(best.avgWaiting) +
                 ") and average turnaround time (" + fmt2(best.avgTurnaround) +
                 ") for this set of processes.";
    if (rec.bestIndex == 0)
        rec.reason += " FCFS is already optimal here, so nothing fancier is needed.";
    else if (fcfsRes.avgWaiting > EPS)
        rec.reason += " That is " + fmt2((fcfsRes.avgWaiting - best.avgWaiting) / fcfsRes.avgWaiting * 100) +
                      "% less waiting than FCFS.";
    std::string ties;
    for (int i = 0; i < (int)rec.all.size(); i++)
        if (i != rec.bestIndex && std::fabs(rec.all[i].avgWaiting - best.avgWaiting) <= EPS &&
            std::fabs(rec.all[i].avgTurnaround - best.avgTurnaround) <= EPS)
            ties += (ties.empty() ? "" : ", ") + rec.all[i].name;
    if (!ties.empty())
        rec.reason += " Same result with: " + ties + " (the simpler one was picked).";
    rec.reason += " Note: the Priority algorithms follow the priority numbers you entered, "
                  "so they are not designed to minimise waiting time.";
    return rec;
}
