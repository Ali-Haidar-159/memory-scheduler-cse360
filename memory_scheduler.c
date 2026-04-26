/*
 * ============================================================
 *   Memory Access Scheduler
 *   Optimizes memory bandwidth and access latency
 *   Algorithms: FCFS and Row-Locality Optimized Scheduler
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Configuration ───────────────────────────────────────── */
#define MAX_REQUESTS  100
#define MEMORY_SIZE   1024   /* total simulated memory (bytes) */
#define ROW_SIZE       64    /* DRAM row-buffer size (bytes)    */
#define NUM_ROWS      (MEMORY_SIZE / ROW_SIZE)

/* Latency model (cycles) */
#define LATENCY_ROW_HIT   10   /* row already open in buffer */
#define LATENCY_ROW_MISS 100   /* must open a new row        */

/* ── Types ───────────────────────────────────────────────── */
typedef enum { READ, WRITE } ReqType;

typedef struct {
    int      id;
    unsigned address;
    ReqType  type;
    int      arrival;
    int      finish;
    int      latency;
    int      data;    /* WRITE: value to store; READ: value received */
} Request;

typedef struct {
    Request  reqs[MAX_REQUESTS];
    int      count;
    int      next_id;
} Queue;

typedef struct {
    int    total;
    long   total_latency;
    int    row_hits;
    int    row_misses;
    double avg_latency;
    double bandwidth;   /* requests per 1 000 cycles */
} Stats;

/* ── Global simulated memory ─────────────────────────────── */
static int  g_memory[MEMORY_SIZE];
static int  g_cur_row      = -1;
static int  g_row_valid    =  0;

/* ── Helpers ─────────────────────────────────────────────── */
static void init_memory(void)
{
    for (int i = 0; i < MEMORY_SIZE; i++)
        g_memory[i] = i * 3;       /* arbitrary initial values */
    g_cur_row   = -1;
    g_row_valid =  0;
}

static void queue_init(Queue *q)
{
    q->count   = 0;
    q->next_id = 1;
}

static int queue_add(Queue *q, unsigned addr,
                     ReqType type, int arrival, int data)
{
    if (q->count >= MAX_REQUESTS) {
        fprintf(stderr, "[ERROR] Queue full\n");
        return -1;
    }
    Request *r  = &q->reqs[q->count++];
    r->id       = q->next_id++;
    r->address  = addr % MEMORY_SIZE;
    r->type     = type;
    r->arrival  = arrival;
    r->finish   = 0;
    r->latency  = 0;
    r->data     = data;
    return r->id;
}

static int get_row(unsigned addr) { return (addr % MEMORY_SIZE) / ROW_SIZE; }

/* Simulates one memory access; updates row-buffer state; returns latency. */
static int do_access(Request *r, Stats *s)
{
    int row = get_row(r->address);
    int lat;

    if (g_row_valid && row == g_cur_row) {
        lat = LATENCY_ROW_HIT;
        s->row_hits++;
    } else {
        lat = LATENCY_ROW_MISS;
        s->row_misses++;
        g_cur_row   = row;
        g_row_valid = 1;
    }

    if (r->type == WRITE)
        g_memory[r->address] = r->data;
    else
        r->data = g_memory[r->address];

    return lat;
}

static void print_header(void)
{
    printf("%-5s  %-8s  %-6s  %-8s  %-10s  %-8s\n",
           "ID", "Addr", "Type", "Arrival", "Finish", "Latency");
    printf("----------------------------------------------------\n");
}

static void print_row(const Request *r)
{
    printf("%-5d  %-8u  %-6s  %-8d  %-10d  %-8d\n",
           r->id, r->address,
           r->type == READ ? "READ" : "WRITE",
           r->arrival, r->finish, r->latency);
}

static void calc_stats(Stats *s, int total_time)
{
    s->avg_latency = (s->total > 0)
                     ? (double)s->total_latency / s->total
                     : 0.0;
    s->bandwidth   = (total_time > 0)
                     ? (double)s->total * 1000.0 / total_time
                     : 0.0;
}

static void print_stats(const Stats *s, const char *name)
{
    printf("\n-- %s Statistics -----------------\n", name);
    printf("  Total Requests  : %d\n",        s->total);
    printf("  Avg Latency     : %.2f cycles\n", s->avg_latency);
    printf("  Row Hits        : %d\n",          s->row_hits);
    printf("  Row Misses      : %d\n",          s->row_misses);
    printf("  Bandwidth       : %.2f req/Kcyc\n", s->bandwidth);
}

/* ── Algorithm 1 : FCFS ─────────────────────────────────── */
void sched_fcfs(Queue *q, Stats *s)
{
    printf("\n========================================\n");
    printf("  Scheduler: FCFS (First-Come-First-Served)\n");
    printf("========================================\n");
    print_header();

    memset(s, 0, sizeof(*s));
    s->total = q->count;
    g_cur_row = -1; g_row_valid = 0;

    int time = 0;
    for (int i = 0; i < q->count; i++) {
        Request *r = &q->reqs[i];
        if (time < r->arrival) time = r->arrival;

        int lat   = do_access(r, s);
        time      += lat;
        r->finish  = time;
        r->latency = lat;
        s->total_latency += lat;

        print_row(r);
    }
    calc_stats(s, time);
    print_stats(s, "FCFS");
}

/* ── Algorithm 2 : Row-Locality Scheduler ───────────────── */
/*
 * At each scheduling step, among all arrived-but-unserved requests:
 *   1. Prefer any request that hits the current open row (row hit).
 *   2. If no hit is available, pick the earliest-arrived request.
 * This maximises row-buffer locality → more hits → lower avg latency.
 */
void sched_optimized(Queue *q, Stats *s)
{
    printf("\n========================================\n");
    printf("  Scheduler: Row-Locality Optimized\n");
    printf("========================================\n");
    print_header();

    /* Work on a private copy so the original queue is untouched */
    Request work[MAX_REQUESTS];
    int     done[MAX_REQUESTS];
    memcpy(work, q->reqs, q->count * sizeof(Request));
    memset(done, 0, sizeof(done));

    memset(s, 0, sizeof(*s));
    s->total = q->count;
    g_cur_row = -1; g_row_valid = 0;

    int time = 0, served = 0;

    while (served < q->count) {
        int best    = -1;
        int is_hit  =  0;
        int earliest_time = 0;

        for (int i = 0; i < q->count; i++) {
            if (done[i] || work[i].arrival > time) continue;

            int hit = (g_row_valid && get_row(work[i].address) == g_cur_row);

            if (best == -1) {
                best         = i;
                is_hit       = hit;
                earliest_time = work[i].arrival;
            } else if (hit && !is_hit) {
                /* row-hit always beats non-hit */
                best = i; is_hit = 1; earliest_time = work[i].arrival;
            } else if (!hit && !is_hit && work[i].arrival < earliest_time) {
                /* both misses: pick earlier arrival */
                best = i; earliest_time = work[i].arrival;
            }
        }

        if (best == -1) { time++; continue; }  /* advance clock */

        Request *r = &work[best];
        int lat    = do_access(r, s);
        time      += lat;
        r->finish  = time;
        r->latency = lat;
        s->total_latency += lat;

        print_row(r);
        done[best] = 1;
        served++;
    }
    calc_stats(s, time);
    print_stats(s, "Optimized");
}

/* ── Sample workload ─────────────────────────────────────── */
/*
 * 10 requests spread across 4 rows (row 0=addr 0-63, row 1=64-127,
 * row 3=192-255, row 4=256-319).  Several requests share a row to
 * demonstrate row-hit savings.
 */
static void load_demo(Queue *q)
{
    /*              addr  type   arrival  data */
    queue_add(q,   10, READ,    0,   0);
    queue_add(q,   20, READ,    2,   0);
    queue_add(q,   70, WRITE,   3,  42);
    queue_add(q,   80, READ,    5,   0);
    queue_add(q,  200, READ,    6,   0);
    queue_add(q,   15, READ,    8,   0);   /* same row as #1 */
    queue_add(q,  210, WRITE,   9,  99);   /* same row as #5 */
    queue_add(q,   85, READ,   10,   0);   /* same row as #3 */
    queue_add(q,  260, READ,   11,   0);
    queue_add(q,  265, READ,   12,   0);   /* same row as #9 */
}

/* ── main ────────────────────────────────────────────────── */
int main(void)
{
    printf("    Memory Access Scheduler Simulator   \n");
    printf(" Memory : %4d bytes  Row: %2d bytes      \n",MEMORY_SIZE, ROW_SIZE);
    printf("Rows   : %4d        Hit latency: %3d   \n", NUM_ROWS, LATENCY_ROW_HIT);
    printf("  Max Q  : %4d        Miss latency:%3d   \n",MAX_REQUESTS, LATENCY_ROW_MISS);

    init_memory();

    /* ── Build workload ── */
    Queue q;
    queue_init(&q);
    load_demo(&q);

    printf("\nIncoming Requests:\n");
    print_header();
    for (int i = 0; i < q.count; i++) print_row(&q.reqs[i]);

    /* ── Run both schedulers ── */
    Stats fcfs_s, opt_s;

    sched_fcfs(&q, &fcfs_s);

    queue_init(&q);
    load_demo(&q);
    sched_optimized(&q, &opt_s);

    /* ── Comparison table ── */
    printf("               Performance Comparison                \n");
    printf("  %-24s  %-10s  %-10s  \n", "Metric", "FCFS", "Optimized");
    printf("  %-24s  %-10.2f  %-10.2f  \n","Avg Latency (cycles)",fcfs_s.avg_latency, opt_s.avg_latency);
    printf("  %-24s  %-10d  %-10d  \n","Row Hits", fcfs_s.row_hits, opt_s.row_hits);
    printf("  %-24s  %-10d  %-10d  \n","Row Misses", fcfs_s.row_misses, opt_s.row_misses);
    printf("  %-24s  %-10.2f  %-10.2f  \n","Bandwidth (req/Kcyc)",fcfs_s.bandwidth, opt_s.bandwidth);

    double lat_imp = (1.0 - opt_s.avg_latency / fcfs_s.avg_latency) * 100.0;
    double bw_imp  = (opt_s.bandwidth / fcfs_s.bandwidth - 1.0) * 100.0;
    printf("\n  Latency  improvement : %.1f%%\n", lat_imp);
    printf("  Bandwidth improvement: %.1f%%\n\n", bw_imp);

    return 0;
}
