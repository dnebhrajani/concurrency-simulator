/*
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CAPACITY 25
#define SOFA_CAP 4
#define N_CHEFS 4
#define MAXN 2005 

// CUSTOMERS: enteroffice bakery (enters), sitOnSofa (sits), getcake (requests cake), pay (pays), (leaves)
// CHEFS: bakecake (bakes for _) , acceptPayment (accepts payment for _)

typedef struct {
  int a[4096];
  int head;
  int tail;
  int sz;
} IntQ;

void q_init(IntQ* q) {
  q->head = 0;
  q->tail = 0;
  q->sz = 0;
}

int q_empty(const IntQ* q) {
  return q->sz == 0;
}

void q_push(IntQ* q, int x) {
  q->a[q->tail & 4095] = x;
  q->tail++;
  q->sz++;
}

int q_pop(IntQ* q) { // assume non-empty
  int popped = q->a[q->head & 4095];
  q->head++;
  q->sz--;
  return popped;
}

int q_front(const IntQ* q) {
  return q->a[q->head & 4095];
}


// -------- deferred logger to keep timestamps non-decreasing --------
typedef struct {
  int t;
  char text[128];
} LogEvt;

static LogEvt _pend[20000];
static int _P = 0;
static int CURRENT_T = 0;

static void _emit_or_buffer(int when, const char* line) {
  if (when <= CURRENT_T) {
    printf("%s\n", line);
  }
  else {
    int i = _P++;
    _pend[i].t = when;
    strncpy(_pend[i].text, line, sizeof(_pend[i].text) - 1);
    _pend[i].text[sizeof(_pend[i].text) - 1] = '\0';
  }
}

static void _flush_logs_at(int when) {
  int w = 0;
  for (int r = 0; r < _P; ++r) {
    if (_pend[r].t == when) {
      printf("%s\n", _pend[r].text);
    }
    else {
      _pend[w++] = _pend[r];
    }
  }
  _P = w;
}

void log_customer(int t, int id, const char* s) {
  char buf[128];
  snprintf(buf, sizeof(buf), "%d Customer %d %s", t, id, s);
  _emit_or_buffer(t, buf);
}

void log_chef(int t, int chef_id, const char* s, int cust_id) {
  char buf[128];
  snprintf(buf, sizeof(buf), "%d Chef %d %s Customer %d", t, chef_id, s, cust_id);
  _emit_or_buffer(t, buf);
}

typedef struct {
  int busy;        // 0=free, 1=baking, 2=accepting payment
  int free_at;     // time when becomes free
  int cust_id;     // who they’re serving
} Chef;

typedef struct {
  int id;
  int entered, seated, requested, left;
  int bake_done_at, paid_done_at;
  int can_request_at; // time when the customer is allowed to request (sit time + 1)
} Cust;

typedef struct {
  int t;
  int id;
} Arrival;

Chef chefs[N_CHEFS];
int register_free_at = 0;

IntQ standingQ, sofaQ, paidQ;

int inside_count = 0;
int sofa_count = 0;

Arrival arrivals[MAXN];
int A = 0;

Cust custs[MAXN];
int C = 0;

int idx_of(int id){
  for (int i = 0; i < C; ++i) {
    if (custs[i].id == id) {
      return i;
    }
  }
  custs[C].id = id;
  custs[C].entered = 0;
  custs[C].seated = 0;
  custs[C].requested = 0;
  custs[C].left = 0;
  custs[C].bake_done_at = -1;
  custs[C].paid_done_at = -1;
  custs[C].can_request_at = -1;
  return C++;
}

int any_chef_free_at(int t){
  for (int k = 0; k < N_CHEFS; ++k) {
    if (chefs[k].busy == 0 && chefs[k].free_at <= t) {
      return 1;
    }
  }
  return 0;
}

int pick_free_chef_at(int t){
  for (int k = 0; k < N_CHEFS; ++k) {
    if (chefs[k].busy == 0 && chefs[k].free_at <= t) {
      return k; // 0-based
    }
  }
  return -1;
}

int any_chef_busy(){
  for (int k = 0; k < N_CHEFS; ++k) {
    if (chefs[k].busy) {
      return 1;
    }
  }
  return 0;
}

int main() {
  for (int i = 0; i < N_CHEFS; ++i) {
    chefs[i].busy = 0;
    chefs[i].free_at = 0;
    chefs[i].cust_id = -1;
  }
  q_init(&standingQ);
  q_init(&sofaQ);
  q_init(&paidQ);

  char line[256];
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0') continue;
    if (strcmp(line, "<EOF>") == 0) break;   // stop reading on EOF

    int ts = 0, id = 0;
    char word1[64], word2[64];
    if (sscanf(line, "%d %63s %d", &ts, word1, &id) == 3) {
      arrivals[A].t = ts;
      arrivals[A].id = id;
      A++;
      (void)idx_of(id); // ensure customer exists
    }
  }
  if (A == 0) return 0;

  int t = arrivals[0].t;
  int i = 0; // next arrival index

  while (i < A || !q_empty(&standingQ) || !q_empty(&sofaQ) || !q_empty(&paidQ) ||
          any_chef_busy() || sofa_count > 0 || inside_count > 0) {

    CURRENT_T = t;

    // (1) Finish chef work that ends at time t
    for (int k = 0; k < N_CHEFS; ++k) {
      if (chefs[k].busy && chefs[k].free_at == t) {
        int cid = chefs[k].cust_id;

        if (chefs[k].busy == 1) {
          // bake finished at t -> customer pays (1s)
          int ci = idx_of(cid);
          custs[ci].bake_done_at = t;
          log_customer(t, cid, "pays");
          custs[ci].paid_done_at = t + 1; // enqueue to PaidQ at t+1
        }
	else if (chefs[k].busy == 2) {
          // acceptance finished at t -> customer leaves now
          int ci = idx_of(cid);
          if (!custs[ci].left) {
            log_customer(t, cid, "leaves");
            custs[ci].left = 1;
            if (custs[ci].seated && sofa_count > 0) {
              sofa_count--;
            }
            if (inside_count > 0) {
              inside_count--;
            }
            // seat exactly one stander immediately if any
            if (!q_empty(&standingQ) && sofa_count < SOFA_CAP) {
              int nx = q_pop(&standingQ);
              int ni = idx_of(nx);
              log_customer(t, nx, "sits");         // sit begins now
              custs[ni].seated = 1;
              custs[ni].can_request_at = t + 1;     // can request next second
              sofa_count++;
              q_push(&sofaQ, nx);                   // not-yet-requested queue
            }
          }
          register_free_at = t;
        }
        chefs[k].busy = 0;
        chefs[k].cust_id = -1;
      }
    }

    // (1b) Move pay-finished customers into PaidQ
    for (int ci = 0; ci < C; ++ci) {
      if (custs[ci].paid_done_at == t) {
        q_push(&paidQ, custs[ci].id);
        custs[ci].paid_done_at = -1;
      }
    }

    // (2) Process arrival at t (at most one; input is 1s apart)
    if (i < A && arrivals[i].t == t) {
      int id = arrivals[i].id;
      int ci = idx_of(id);

      if (inside_count >= MAX_CAPACITY) {
        // full -> they do not enter; log leave immediately
        log_customer(t, id, "leaves");
        custs[ci].left = 1;
      }
      else {
        log_customer(t, id, "enters");
        inside_count++;
        custs[ci].entered = 1;

        if (sofa_count < SOFA_CAP) {
          // reserve seat now; sit logs at t+1; request allowed at t+2
          log_customer(t + 1, id, "sits");
          custs[ci].seated = 1;
          custs[ci].can_request_at = (t + 1) + 1; // sit takes 1s
          sofa_count++;
          q_push(&sofaQ, id);
        }
	else {
          q_push(&standingQ, id);
        }
      }
      i++;
    }

    // (3) Start acceptances (priority)
    if (register_free_at <= t && any_chef_free_at(t) && !q_empty(&paidQ)) {
      int cid = q_pop(&paidQ);
      int k = pick_free_chef_at(t);
      if (k >= 0) {
        chefs[k].busy = 2;               // accepting payment
        chefs[k].cust_id = cid;
        chefs[k].free_at = t + 2;        // 2 seconds
        log_chef(t, k + 1, "accepts payment for", cid);
        register_free_at = t + 2;
      }
    }

    // (4) Start requests & schedule bakes (for remaining free chefs)
    // Only customers whose can_request_at <= t may request now (sit must have completed)
    while (!q_empty(&sofaQ)) {
      int k = pick_free_chef_at(t);
      if (k < 0) break;

      int cid = q_front(&sofaQ);          // peek to preserve FIFO eligibility
      int ci  = idx_of(cid);
      if (custs[ci].can_request_at > t) {
        // head is not yet eligible to request; stop (keep FIFO)
        break;
      }

      (void)q_pop(&sofaQ);                // consume head
      if (!custs[ci].requested) {
        log_customer(t, cid, "requests cake");     // customer action at t (1s)
        custs[ci].requested = 1;

        // Chef action follows a customer action -> must start at t+1 and last 2s
        chefs[k].busy = 1;                // baking
        chefs[k].cust_id = cid;
        chefs[k].free_at = t + 3;         // (t+1) + 2

        log_chef(t + 1, k + 1, "bakes for", cid);  // start of chef action (buffered)
      }
    }

    // finally, flush only the logs scheduled exactly for time t (so no future time prints early)
    _flush_logs_at(t);

    t++;
  }

  return 0;
}
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define MAX_CAPACITY 25
#define SOFA_CAP 4
#define N_CHEFS 4
#define MAXN 2005

// CUSTOMERS: enteroffice bakery (enters), sitOnSofa (sits), getcake (requests cake), pay (pays), (leaves)
// CHEFS: bakecake (bakes for _) , acceptPayment (accepts payment for _)

typedef struct {
  int a[4096];
  int head;
  int tail;
  int sz;
} IntQ;

static void q_init(IntQ* q) { q->head = 0; q->tail = 0; q->sz = 0; }
static int  q_empty(const IntQ* q) { return q->sz == 0; }
static void q_push(IntQ* q, int x) { q->a[q->tail & 4095] = x; q->tail++; q->sz++; }
static int  q_pop (IntQ* q) { int v = q->a[q->head & 4095]; q->head++; q->sz--; return v; }
static int  q_front(const IntQ* q) { return q->a[q->head & 4095]; }

// -------- arrivals --------
typedef struct {
  int t;
  int id;
} Arrival;

static Arrival arrivals[MAXN];
static int A = 0;

// -------- logger (deferred; prints in non-decreasing timestamp order) --------
typedef struct { int t; char text[128]; } LogEvt;

static LogEvt _pend[20000];
static int _P = 0;

static pthread_mutex_t log_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  cv_log = PTHREAD_COND_INITIALIZER;
static int logging_done = 0;

static int SIM_T0 = 0;
static struct timespec wall_start;

static int now_sim_time(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  long sec = ts.tv_sec - wall_start.tv_sec;
  long nsec = ts.tv_nsec - wall_start.tv_nsec;
  if (nsec < 0) { sec--; nsec += 1000000000L; }
  return SIM_T0 + (int)sec;
}

static void sleep_until(int T) {
  while (1) {
    int now = now_sim_time();
    if (now >= T) break;
    int delta = T - now;
    struct timespec req = { .tv_sec = delta, .tv_nsec = 0 };
    nanosleep(&req, NULL);
  }
}

static void _emit_or_buffer(int when, const char* line) {
  pthread_mutex_lock(&log_m);
  if (_P < (int)(sizeof(_pend)/sizeof(_pend[0]))) {
    _pend[_P].t = when;
    strncpy(_pend[_P].text, line, sizeof(_pend[_P].text) - 1);
    _pend[_P].text[sizeof(_pend[_P].text) - 1] = '\0';
    _P++;
  }
  pthread_cond_signal(&cv_log);
  pthread_mutex_unlock(&log_m);
}

static void* logger_thread(void* _) {
  while (1) {
    pthread_mutex_lock(&log_m);
    int now = now_sim_time();
    int w = 0, printed = 0;
    for (int r = 0; r < _P; ++r) {
      if (_pend[r].t <= now) {
        printf("%s\n", _pend[r].text);
        printed = 1;
      } else {
        _pend[w++] = _pend[r];
      }
    }
    _P = w;
    if (!printed) {
      if (logging_done && _P == 0) { pthread_mutex_unlock(&log_m); break; }
      struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
      ts.tv_nsec += 10000000L; if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
      pthread_cond_timedwait(&cv_log, &log_m, &ts);
    }
    pthread_mutex_unlock(&log_m);
  }
  return NULL;
}

static void log_customer(int t, int id, const char* s) {
  char buf[128]; snprintf(buf, sizeof(buf), "%d Customer %d %s", t, id, s);
  _emit_or_buffer(t, buf);
}
static void log_chef(int t, int chef_id, const char* s, int cust_id) {
  char buf[128]; snprintf(buf, sizeof(buf), "%d Chef %d %s Customer %d", t, chef_id, s, cust_id);
  _emit_or_buffer(t, buf);
}

// -------- shared state --------
typedef struct {
  int id;
  int entered, seated, left;

  int can_request_at;              // time when allowed to start "requests cake" (sit+1)

  // handshake for request <-> bake
  int request_started;             // set by chef before signaling cv_request_start
  int request_done;                // set by customer after 1s request
  pthread_cond_t cv_request_start; // chef -> customer: start request now
  pthread_cond_t cv_request_done;  // customer -> chef: request 1s finished

  // bake/accept flags to avoid lost wakeups
  int bake_done;
  int accept_done;
  pthread_cond_t cv_bake_done;
  pthread_cond_t cv_accept_done;

  // seating promotion
  pthread_cond_t cv_can_sit;

} Cust;

static Cust custs[MAXN];
static int  C = 0;

static int idx_of(int id) {
  for (int i = 0; i < C; ++i) if (custs[i].id == id) return i;
  custs[C].id = id;
  custs[C].entered = 0;
  custs[C].seated = 0;
  custs[C].left = 0;
  custs[C].can_request_at = -1;

  custs[C].request_started = 0;
  custs[C].request_done = 0;
  pthread_cond_init(&custs[C].cv_request_start, NULL);
  pthread_cond_init(&custs[C].cv_request_done, NULL);

  custs[C].bake_done = 0;
  custs[C].accept_done = 0;
  pthread_cond_init(&custs[C].cv_bake_done, NULL);
  pthread_cond_init(&custs[C].cv_accept_done, NULL);

  pthread_cond_init(&custs[C].cv_can_sit, NULL);

  return C++;
}

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

static int inside_count = 0;
static int sofa_count = 0;

static IntQ standingQ;   // waiting to sit
static IntQ sofaQ;       // seated & not yet served (FIFO by sit order)
static IntQ paidQ;       // finished 1s pay → ready for acceptance

static int register_busy = 0;

static pthread_cond_t cv_work = PTHREAD_COND_INITIALIZER; // new work (paid, sofa eligible, register free)

static volatile int active_customers = 0;
static int shutdown_flag = 0;

// -------- chefs --------
typedef struct { int chef_id; } ChefArg;

static void* chef_main(void* argp) {
  ChefArg* arg = (ChefArg*)argp;
  int me = arg->chef_id;

  while (1) {
    pthread_mutex_lock(&m);

    // graceful shutdown
    if (shutdown_flag && q_empty(&paidQ) && q_empty(&sofaQ)) {   // slayyyyyy bbbbbgggggg
      pthread_mutex_unlock(&m);
      break;
    }

    // acceptance priority
    if (!register_busy && !q_empty(&paidQ)) {
      int cid = q_pop(&paidQ);
      register_busy = 1;
      pthread_mutex_unlock(&m);

      int t0 = now_sim_time();
      log_chef(t0, me, "accepts payment for", cid);
      sleep_until(t0 + 2);

      pthread_mutex_lock(&m);
      register_busy = 0;
      custs[idx_of(cid)].accept_done = 1;
      pthread_cond_signal(&custs[idx_of(cid)].cv_accept_done);
      pthread_cond_broadcast(&cv_work); // register freed
      pthread_mutex_unlock(&m);
      continue;
    }

    // bake using sofa FIFO with request<->bake handshake
    if (!q_empty(&sofaQ)) {
      int cid = q_front(&sofaQ);
      int ci  = idx_of(cid);
      int now = now_sim_time();

      // if head not yet eligible to request, wait until then or until other work arrives
      if (custs[ci].can_request_at > now) {
        struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += (custs[ci].can_request_at - now);
        pthread_cond_timedwait(&cv_work, &m, &ts);
        pthread_mutex_unlock(&m);
        continue;
      }

      // head is eligible: pop from sofaQ and start handshake
      (void)q_pop(&sofaQ);

      custs[ci].request_started = 1;
      custs[ci].request_done = 0;
      pthread_cond_signal(&custs[ci].cv_request_start);  // tell customer to request (1s)

      // wait for customer's 1s request to complete
      while (!custs[ci].request_done) {
        pthread_cond_wait(&custs[ci].cv_request_done, &m);
      }

      pthread_mutex_unlock(&m);

      // start baking immediately at the second request finished
      int t_bake = now_sim_time();
      log_chef(t_bake, me, "bakes for", cid);
      sleep_until(t_bake + 2);

      pthread_mutex_lock(&m);
      custs[ci].bake_done = 1;
      pthread_cond_signal(&custs[ci].cv_bake_done);
      pthread_mutex_unlock(&m);
      continue;
    }

    // nothing to do; wait for work
    pthread_cond_wait(&cv_work, &m);
    pthread_mutex_unlock(&m);
  }

  return NULL;
}

// -------- customers --------
typedef struct { int id; int arrival_t; } CustArg;

static void* customer_main(void* argp) {
  CustArg* ca = (CustArg*)argp;
  int id = ca->id;
  int t_arr = ca->arrival_t;
  int ci = idx_of(id);

  sleep_until(t_arr);

  pthread_mutex_lock(&m);
  if (inside_count >= MAX_CAPACITY) {
    log_customer(t_arr, id, "leaves");
    pthread_mutex_unlock(&m);
    return NULL;
  }

  inside_count++;
  custs[ci].entered = 1;
  log_customer(t_arr, id, "enters");

  if (sofa_count < SOFA_CAP) {
    sofa_count++;
    custs[ci].seated = 1;
    custs[ci].can_request_at = t_arr + 2; // sits at t+1, request from t+2
    log_customer(t_arr + 1, id, "sits");
    q_push(&sofaQ, id);                   // enqueue to sofa FIFO
    active_customers++;
    pthread_cond_broadcast(&cv_work);     // new potential work
    pthread_mutex_unlock(&m);
  } else {
    q_push(&standingQ, id);
    active_customers++;
    while (!custs[ci].seated) {           // wait to be seated
      pthread_cond_wait(&custs[ci].cv_can_sit, &m);
    }
    pthread_mutex_unlock(&m);
  }

  // ---- request handshake (wait for chef to start it) ----
  pthread_mutex_lock(&m);
  while (!custs[ci].request_started && !custs[ci].left) {
    pthread_cond_wait(&custs[ci].cv_request_start, &m);
  }
  if (!custs[ci].left) {
    int t_req = now_sim_time();
    if (t_req < custs[ci].can_request_at) {
      pthread_mutex_unlock(&m);
      sleep_until(custs[ci].can_request_at);
      pthread_mutex_lock(&m);
      t_req = custs[ci].can_request_at;
    }
    log_customer(t_req, id, "requests cake");
    pthread_mutex_unlock(&m);
    sleep_until(t_req + 1);               // 1s request duration
    pthread_mutex_lock(&m);
    custs[ci].request_done = 1;
    pthread_cond_signal(&custs[ci].cv_request_done);
  }
  pthread_mutex_unlock(&m);

  // ---- wait for bake done -> pay 1s -> join paidQ ----
  pthread_mutex_lock(&m);
  while (!custs[ci].bake_done && !custs[ci].left) {
    pthread_cond_wait(&custs[ci].cv_bake_done, &m);
  }
  if (!custs[ci].left) {
    int t_bdone = now_sim_time();
    log_customer(t_bdone, id, "pays");
    pthread_mutex_unlock(&m);
    sleep_until(t_bdone + 1);
    pthread_mutex_lock(&m);
    if (!custs[ci].left) {
      q_push(&paidQ, id);
      pthread_cond_broadcast(&cv_work);   // paid available
    }
  }

  // ---- wait for acceptance done -> leave ----
  while (!custs[ci].accept_done && !custs[ci].left) {
    pthread_cond_wait(&custs[ci].cv_accept_done, &m);
  }
  if (!custs[ci].left) {
    int t_leave = now_sim_time();
    log_customer(t_leave, id, "leaves");
    custs[ci].left = 1;
    if (custs[ci].seated && sofa_count > 0) sofa_count--;
    inside_count--;
    active_customers--;

    // promote exactly one stander
    if (!q_empty(&standingQ) && sofa_count < SOFA_CAP) {
      int nx = q_pop(&standingQ);
      int ni = idx_of(nx);
      custs[ni].seated = 1;
      sofa_count++;
      custs[ni].can_request_at = t_leave + 1; // can request next second
      log_customer(t_leave, nx, "sits");
      q_push(&sofaQ, nx);                      // into sofa FIFO
      pthread_cond_signal(&custs[ni].cv_can_sit);
      pthread_cond_broadcast(&cv_work);
    }
  }
  pthread_mutex_unlock(&m);

  return NULL;
}

// -------- main --------
int main(void) {
  // read input until <EOF>
  char line[256];
  while (fgets(line, sizeof(line), stdin)) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0') continue;
    if (strcmp(line, "<EOF>") == 0) break;
    int ts = 0, id = 0; char word1[64], word2[64];
    if (sscanf(line, "%d %63s %d", &ts, word1, &id) == 3) {
      arrivals[A].t = ts;
      arrivals[A].id = id;
      A++;
      (void)idx_of(id);
    }
  }
  if (A == 0) return 0;

  SIM_T0 = arrivals[0].t;
  clock_gettime(CLOCK_MONOTONIC, &wall_start);

  q_init(&standingQ);
  q_init(&sofaQ);
  q_init(&paidQ);
  inside_count = sofa_count = 0;
  register_busy = 0;
  active_customers = 0;
  shutdown_flag = 0;

  pthread_t th_logger; pthread_create(&th_logger, NULL, logger_thread, NULL);

  pthread_t th_chefs[N_CHEFS];
  ChefArg chef_args[N_CHEFS];
  for (int k = 0; k < N_CHEFS; ++k) {
    chef_args[k].chef_id = k + 1;
    pthread_create(&th_chefs[k], NULL, chef_main, &chef_args[k]);
  }

  pthread_t th_customers[MAXN];
  typedef struct { int id; int arrival_t; } CustArgLocal;
  CustArgLocal carg[MAXN];
  for (int i = 0; i < A; ++i) {
    carg[i].id = arrivals[i].id;
    carg[i].arrival_t = arrivals[i].t;
    pthread_create(&th_customers[i], NULL, customer_main, &carg[i]);
  }

  for (int i = 0; i < A; ++i) pthread_join(th_customers[i], NULL);

  // tell chefs to shut down once queues drain
  pthread_mutex_lock(&m);
  shutdown_flag = 1;
  pthread_cond_broadcast(&cv_work);
  pthread_mutex_unlock(&m);

  for (int k = 0; k < N_CHEFS; ++k) pthread_join(th_chefs[k], NULL);

  pthread_mutex_lock(&log_m);
  logging_done = 1;
  pthread_cond_signal(&cv_log);
  pthread_mutex_unlock(&log_m);
  pthread_join(th_logger, NULL);

  return 0;
}