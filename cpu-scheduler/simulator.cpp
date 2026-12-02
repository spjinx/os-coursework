// make   Run: ./scheduler <lambda> <avg_service> <base> <A> <B>
// Qformula: qi = max(MIN_QUANTUM, base + (P_LOW - Pi)/A - B*Ti)

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <random>
#include <string>
#include <vector>

static constexpr int      NUM_PROCESSES = 10000;
static constexpr int      P_LOW         = 10;
static constexpr double   MIN_QUANTUM   = 0.001;
static constexpr uint64_t RNG_SEED      = 42;

struct Process {
    int    pid;
    double arrival_time;
    double service_time;
    int    priority;
    double remaining_time;
    double total_exec_time;
    double finish_time;
    int    preemptions;
};

enum EventType { ARRIVAL, DEPARTURE, QUANTUM_EXPIRE };

struct Event {
    double    time;
    EventType type;
    int       pid;
    double    burst;
    bool operator>(const Event& o) const { return time > o.time; }
};

using EventQueue = std::priority_queue<Event, std::vector<Event>, std::greater<Event>>;

struct SimResult {
    double avg_turnaround;
    double avg_context_switches;
    double avg_ready_queue;
    std::map<int, double> tat_by_priority;
    int completed;
};

SimResult run_simulation(double lambda, double avg_svc, double base, double A, double B,
                         const std::string& csv_path = "", const std::string& burst_path = "")
{
    std::mt19937_64 rng(RNG_SEED);
    std::exponential_distribution<double> iat_dist(lambda);
    std::exponential_distribution<double> svc_dist(1.0 / avg_svc);
    std::uniform_int_distribution<int>    pri_dist(1, P_LOW);

    std::vector<Process> procs(NUM_PROCESSES);
    double t = 0.0;
    for (int i = 0; i < NUM_PROCESSES; ++i) {
        t += iat_dist(rng);
        double svc = svc_dist(rng);
        procs[i] = {i, t, svc, pri_dist(rng), svc, 0.0, -1.0, 0};
    }

    std::ofstream burst_log;
    bool log_bursts = !burst_path.empty();
    if (log_bursts) {
        burst_log.open(burst_path);
        if (!burst_log) {
            std::cerr << "[WARN] Cannot open burst log: " << burst_path << "\n";
            log_bursts = false;
        } else {
            burst_log << std::fixed << std::setprecision(9)
                      << "pid,priority,start_time,end_time\n";
        }
    }
    double cpu_burst_start = 0.0;

    EventQueue eq;
    for (auto& p : procs)
        eq.push({p.arrival_time, ARRIVAL, p.pid, 0.0});

    std::queue<int> ready;
    int    cpu_pid   = -1;
    double clock     = 0.0;
    double sim_end   = 0.0;
    double area_ready  = 0.0;
    double last_update = 0.0;
    int    ready_size  = 0;

    auto update_area = [&](double now) {
        area_ready += ready_size * (now - last_update);
        last_update = now;
    };

    auto compute_quantum = [&](const Process& p) {
        return std::max(base + (double)(P_LOW - p.priority) / A - B * p.total_exec_time,
                        MIN_QUANTUM);
    };

    auto dispatch = [&](double now) {
        if (cpu_pid != -1 || ready.empty()) return;
        int pid = ready.front(); ready.pop();
        update_area(now);
        ready_size--;
        cpu_pid = pid;
        cpu_burst_start = now;
        Process& p   = procs[pid];
        double burst = std::min(compute_quantum(p), p.remaining_time);
        double end_t = now + burst;
        eq.push({end_t, (p.remaining_time - burst < 1e-12) ? DEPARTURE : QUANTUM_EXPIRE, pid, burst});
    };

    int completed = 0;
    while (!eq.empty()) {
        Event ev = eq.top(); eq.pop();
        clock = sim_end = ev.time;

        switch (ev.type) {
        case ARRIVAL:
            update_area(clock);
            ready.push(ev.pid);
            ready_size++;
            if (cpu_pid == -1) dispatch(clock);
            break;

        case DEPARTURE:
            if (log_bursts)
                burst_log << ev.pid << ',' << procs[ev.pid].priority << ','
                          << cpu_burst_start << ',' << clock << '\n';
            procs[ev.pid].total_exec_time += ev.burst;
            procs[ev.pid].remaining_time   = 0.0;
            procs[ev.pid].finish_time      = clock;
            cpu_pid = -1;
            completed++;
            dispatch(clock);
            break;

        case QUANTUM_EXPIRE:
            if (log_bursts)
                burst_log << ev.pid << ',' << procs[ev.pid].priority << ','
                          << cpu_burst_start << ',' << clock << '\n';
            procs[ev.pid].total_exec_time += ev.burst;
            procs[ev.pid].remaining_time  -= ev.burst;
            procs[ev.pid].preemptions++;
            cpu_pid = -1;
            update_area(clock);
            ready.push(ev.pid);
            ready_size++;
            dispatch(clock);
            break;
        }
    }

    double sum_tat = 0.0, sum_cs = 0.0;
    std::map<int, std::pair<double,int>> pri_acc;
    for (auto& p : procs) {
        if (p.finish_time < 0.0) continue;
        double tat = p.finish_time - p.arrival_time;
        sum_tat += tat;
        sum_cs  += p.preemptions;
        pri_acc[p.priority].first  += tat;
        pri_acc[p.priority].second += 1;
    }

    SimResult res{};
    res.completed            = completed;
    res.avg_turnaround       = completed > 0 ? sum_tat / completed  : 0.0;
    res.avg_context_switches = completed > 0 ? sum_cs  / completed  : 0.0;
    res.avg_ready_queue      = sim_end   > 0 ? area_ready / sim_end : 0.0;
    for (auto& [pri, kv] : pri_acc)
        res.tat_by_priority[pri] = kv.first / kv.second;

    if (!csv_path.empty()) {
        std::ofstream f(csv_path);
        if (f) {
            f << "pid,arrival_time,service_time,priority,finish_time,turnaround_time,preemptions\n"
              << std::fixed << std::setprecision(9);
            for (auto& p : procs) {
                if (p.finish_time < 0.0) continue;
                f << p.pid << ',' << p.arrival_time << ',' << p.service_time << ','
                  << p.priority << ',' << p.finish_time << ','
                  << (p.finish_time - p.arrival_time) << ',' << p.preemptions << '\n';
            }
        }
    }

    return res;
}

int main(int argc, char* argv[])
{
    if (argc < 6) {
        std::cerr << "Usage: " << argv[0] << " <lambda> <avg_service> <base> <A> <B>\n"
                  << "  Example: " << argv[0] << " 12 0.06 0.02 5 0.3\n";
        return EXIT_FAILURE;
    }

    double lambda  = std::stod(argv[1]);
    double avg_svc = std::stod(argv[2]);
    double base    = std::stod(argv[3]);
    double A       = std::stod(argv[4]);
    double B       = std::stod(argv[5]);

    if (A == 0.0)      { std::cerr << "Error: A cannot be 0.\n"; return EXIT_FAILURE; }
    if (lambda <= 0.0 || avg_svc <= 0.0) { std::cerr << "Error: lambda and avg_service must be positive.\n"; return EXIT_FAILURE; }

    double rho = lambda * avg_svc;
    std::cout << std::fixed << std::setprecision(6)
              << "CS4328 Dynamic Round-Robin Simulator\n"
              << "  lambda=" << lambda << "  E[S]=" << avg_svc
              << "  base=" << base << "  A=" << A << "  B=" << B
              << "  rho=" << rho << "\n";
    if (rho >= 1.0)
        std::cerr << "[WARNING] System load >= 1.0 -- queue may be unstable!\n";

    const char* csv_env   = std::getenv("SCHED_CSV");
    const char* burst_env = std::getenv("SCHED_BURSTS");
    std::string csv_path   = csv_env   ? csv_env   : "process_data.csv";
    std::string burst_path = burst_env ? burst_env : "bursts.csv";

    std::cout << "Running " << NUM_PROCESSES << " processes...\n";
    SimResult res = run_simulation(lambda, avg_svc, base, A, B, csv_path, burst_path);

    if (res.completed != NUM_PROCESSES)
        std::cerr << "[WARNING] Only " << res.completed << "/" << NUM_PROCESSES << " completed!\n";

    std::cout << "\nAvg Turnaround Time         : " << res.avg_turnaround       << " sec\n"
              << "Avg Context Switches / Proc : " << res.avg_context_switches << "\n"
              << "Avg Processes in Ready Queue: " << res.avg_ready_queue      << "\n\n"
              << "Turnaround by Priority:\n";
    for (auto& [pri, tat] : res.tat_by_priority)
        std::cout << "  Priority " << std::setw(2) << pri << " : " << tat << " sec\n";

    std::cout << "\nCSV: " << csv_path << "  |  Bursts: " << burst_path << "\n"
              << "METRICS: " << res.avg_turnaround << " "
              << res.avg_context_switches << " " << res.avg_ready_queue << "\n";

    return EXIT_SUCCESS;
}
