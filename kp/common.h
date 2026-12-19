#ifndef COMMON_H
#define COMMON_H

#include <sys/types.h>

#define MAX_JOBS 100
#define MAX_COMMAND 256
#define MAX_NAME 64

typedef enum {
    WAITING,
    RUNNING,
    FINISHED,
    FAILED
} JobStatus;

typedef struct {
    int id;
    char command[MAX_COMMAND];
    char barrier[MAX_NAME];
    pid_t pid;
    JobStatus status;
} Job;

typedef struct {
    Job jobs[MAX_JOBS];
    int edges[MAX_JOBS][MAX_JOBS];
    int job_count;
    int max_parallel;
    char barriers[MAX_JOBS][MAX_NAME];
    int barrier_count;
} Graph;

void print_text(const char *text);
int read_config(const char *path, Graph *graph);
int find_job(Graph *graph, int id);
int has_cycle(Graph *graph);
int is_connected(Graph *graph);
int check_start_end(Graph *graph);
void apply_barriers(Graph *graph);
int run_scheduler(Graph *graph);

#endif
