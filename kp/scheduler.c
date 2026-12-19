#include "common.h"
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <stdio.h>
#include <errno.h>

extern char **environ;

int is_ready(Graph *graph, int index){
    if (graph->jobs[index].status != WAITING){
        return 0;
    }
    for (int i = 0; i < graph->job_count; i++){
        if (graph->edges[i][index] && graph->jobs[i].status != FINISHED){
            return 0;
        }
    }
    return 1;
}

pid_t start_job(Job *job){
    pid_t pid = fork();
    if (pid == 0){
        if (setpgid(0, 0) == -1){
            _exit(1);
        }
        char *args[] = {"/bin/sh", "-c", job->command, NULL};
        execve("/bin/sh", args, environ);
        _exit(1);
    }
    if (pid > 0){
        setpgid(pid, pid);
        job->pid = pid;
        job->status = RUNNING;
    }
    return pid;
}

void print_job(Job *job, const char *text){
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "Job %d (pid %ld): %s\n", job->id, (long)job->pid, text);
    print_text(buffer);
}

pid_t wait_job(pid_t pid, int *status, int options){
    pid_t result;
    do {
        result = waitpid(pid, status, options);
    } while (result == -1 && errno == EINTR);
    return result;
}

void stop_all_jobs(Graph *graph){
    for (int i = 0; i < graph->job_count; i++){
        if (graph->jobs[i].status == RUNNING){
            pid_t pid = graph->jobs[i].pid;
            kill(-pid, SIGKILL);
            kill(pid, SIGKILL);
        }
    }
    for (int i = 0; i < graph->job_count; i++){
        if (graph->jobs[i].status == RUNNING){
            wait_job(graph->jobs[i].pid, NULL, 0);
            graph->jobs[i].status = FAILED;
        }
    }
}

int find_pid(Graph *graph, pid_t pid){
    for (int i = 0; i < graph->job_count; i++){
        if (graph->jobs[i].pid == pid && graph->jobs[i].status == RUNNING){
            return i;
        }
    }
    return -1;
}

int finish_job(Graph *graph, pid_t pid, int status){
    int i = find_pid(graph, pid);
    if (i == -1){
        return 0;
    }
    Job *job = &graph->jobs[i];
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0){
        job->status = FAILED;
        print_job(job, "failed");
        kill(-pid, SIGKILL);
        return 0;
    }
    job->status = FINISHED;
    print_job(job, "finished");
    return 1;
}

int run_scheduler(Graph *graph){
    int running = 0, finished = 0;
    while (finished < graph->job_count){
        for (int i = 0; i < graph->job_count && running < graph->max_parallel; i++){
            if (is_ready(graph, i)){
                if (start_job(&graph->jobs[i]) == -1){
                    stop_all_jobs(graph);
                    return 0;
                }
                print_job(&graph->jobs[i], "started");
                running++;
            }
        }
        if (running == 0){
            return 0;
        }

        int options = 0;
        while (running > 0){
            int status;
            pid_t pid = wait_job(-1, &status, options);
            if (pid == 0){
                break;
            }
            if (pid == -1 || !finish_job(graph, pid, status)){
                stop_all_jobs(graph);
                return 0;
            }
            running--;
            finished++;
            options = WNOHANG;
        }
    }
    return 1;
}
