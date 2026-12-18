#include "types.h"
#include "stat.h"
#include "user.h"

struct result {
  int pid;
  int priority;
  int start;
  int end;
};

void
work(int iterations)
{
  volatile int x = 0;
  for(int i = 0; i < iterations; i++){
    for(int j = 0; j < 10000; j++){
      x += i + j;
    }
  }
}

void
test_valid_and_invalid(void)
{
  int mypid = getpid();
  int passed = 1;

  printf(1, "=== TEST 1 & 2: Valid & Invalid Priority / PID ===\n");

  // 1. Valid priorities (assuming range 0 to 15)
  if(setpriority(mypid, 5) < 0 || getpriority(mypid) != 5){
    printf(1, "  [FAIL] Could not set/get valid priority 5\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Valid priority 5 set & retrieved\n");
  }

  if(setpriority(mypid, 0) < 0 || getpriority(mypid) != 0){
    printf(1, "  [FAIL] Could not set/get boundary priority 0\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Boundary priority 0 set & retrieved\n");
  }

  if(setpriority(mypid, 15) < 0 || getpriority(mypid) != 15){
    printf(1, "  [FAIL] Could not set/get boundary priority 15\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Boundary priority 15 set & retrieved\n");
  }

  // Set back to a known valid value before invalid tests
  setpriority(mypid, 7);

  // 2. Invalid priority values
  if(setpriority(mypid, -1) >= 0){
    printf(1, "  [FAIL] Accepted negative priority (-1)\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Rejected negative priority (-1)\n");
  }

  if(setpriority(mypid, 16) >= 0){
    printf(1, "  [FAIL] Accepted out-of-range priority (16)\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Rejected out-of-range priority (16)\n");
  }

  // Verify old priority wasn't corrupted by invalid calls
  if(getpriority(mypid) != 7){
    printf(1, "  [FAIL] Priority changed after invalid call (got %d, expected 7)\n", getpriority(mypid));
    passed = 0;
  } else {
    printf(1, "  [PASS] Existing priority (7) preserved after invalid calls\n");
  }

  // 3. Invalid PIDs
  if(setpriority(9999, 5) >= 0 || setpriority(-1, 5) >= 0){
    printf(1, "  [FAIL] Accepted invalid PID in setpriority\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Rejected invalid PIDs in setpriority\n");
  }

  if(getpriority(9999) >= 0 || getpriority(-1) >= 0){
    printf(1, "  [FAIL] Accepted invalid PID in getpriority\n");
    passed = 0;
  } else {
    printf(1, "  [PASS] Rejected invalid PIDs in getpriority\n");
  }

  if(passed)
    printf(1, "Result: ALL VALID/INVALID CHECKS PASSED\n\n");
  else
    printf(1, "Result: SOME VALID/INVALID CHECKS FAILED\n\n");
}

void
test_preemption_and_rr(void)
{
  printf(1, "=== TEST 3, 4 & 5: Priority, Preemption & Round-Robin ===\n");

  int priorities[] = {10, 5, 1, 5}; // Low, Medium, High, Medium
  int delays[]     = {0, 5, 10, 5}; // PID with prio 10 starts first, gets preempted
  int n = 4;
  int p[2];

  if(pipe(p) < 0){
    printf(1, "Error: pipe failed\n");
    exit();
  }

  for(int i = 0; i < n; i++){
    int pid = fork();
    if(pid < 0){
      printf(1, "Error: fork failed\n");
      exit();
    }

    if(pid == 0){
      close(p[0]);
      struct result r;
      r.pid = getpid();
      setpriority(r.pid, priorities[i]);
      r.priority = getpriority(r.pid);

      if(delays[i] > 0)
        sleep(delays[i]);

      r.start = uptime();
      work(5000);
      r.end = uptime();

      write(p[1], &r, sizeof(r));
      close(p[1]);
      exit();
    }
  }

  close(p[1]);

  struct result r[4];
  for(int i = 0; i < n; i++){
    read(p[0], &r[i], sizeof(r[i]));
    printf(1, "  PID %d | Prio: %d | Start: %d | End: %d | Took: %d ticks\n",
           r[i].pid, r[i].priority, r[i].start, r[i].end, r[i].end - r[i].start);
  }
  close(p[0]);

  for(int i = 0; i < n; i++){
    wait();
  }

  // Verify finish order:
  // First finished should be Prio 1, last finished should be Prio 10
  if(r[0].priority == 1)
    printf(1, "  [PASS] Preemption: Highest priority (1) finished first\n");
  else
    printf(1, "  [FAIL] Preemption: Expected Prio 1 first, got Prio %d\n", r[0].priority);

  if(r[3].priority == 10)
    printf(1, "  [PASS] Ordering: Lowest priority (10) finished last\n");
  else
    printf(1, "  [FAIL] Ordering: Expected Prio 10 last, got Prio %d\n", r[3].priority);

  if(r[1].priority == 5 && r[2].priority == 5)
    printf(1, "  [PASS] Round-Robin: Equal priority (5) processes ran in the middle together\n");
  else
    printf(1, "  [FAIL] Round-Robin: Equal priority ordering unexpected\n");

  printf(1, "\n");
}

int
main(void)
{
  printf(1, "Starting complete xv6 Priority Scheduler test suite...\n\n");

  test_valid_and_invalid();
  test_preemption_and_rr();

  printf(1, "All tests completed!\n");
  exit();
}