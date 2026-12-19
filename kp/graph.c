#include "common.h"
#include <string.h>

int find_job(Graph *graph, int id){
    for (int i = 0; i < graph->job_count; i++){
        if (graph->jobs[i].id == id){
            return i;
        }
    }
    return -1;
}

int dfs_cycle(Graph *graph, int v, int color[]){
    color[v] = 1;
    for (int i = 0; i < graph->job_count; i++){
        if (graph->edges[v][i]){
            if (color[i] == 1){
                return 1;
            }
            if (color[i] == 0 && dfs_cycle(graph, i, color)){
                return 1;
            }
        }
    }
    color[v] = 2;
    return 0;
}

int has_cycle(Graph *graph){
    int color[MAX_JOBS] = {0};
    for (int i = 0; i < graph->job_count; i++){
        if (color[i] == 0 && dfs_cycle(graph, i, color)){
            return 1;
        }
    }
    return 0;
}

void dfs_connected(Graph *graph, int v, int visited[]){
    visited[v] = 1;
    for (int i = 0; i < graph->job_count; i++){
        if (!visited[i] && (graph->edges[v][i] || graph->edges[i][v])){
            dfs_connected(graph, i, visited);
        }
    }
}

int is_connected(Graph *graph){
    if (graph->job_count == 0){
        return 0;
    }
    int visited[MAX_JOBS] = {0};
    dfs_connected(graph, 0, visited);
    for (int i = 0; i < graph->job_count; i++){
        if (!visited[i]){
            return 0;
        }
    }
    return 1;
}

int check_start_end(Graph *graph){
    int start = 0, end = 0;
    for (int i = 0; i < graph->job_count; i++){
        int in = 0, out = 0;
        for (int j = 0; j < graph->job_count; j++){
            in += graph->edges[j][i];
            out += graph->edges[i][j];
        }
        if (in == 0){
            start++;
        }
        if (out == 0){
            end++;
        }
    }
    return start > 0 && end > 0;
}

void apply_barriers(Graph *graph){
    int original[MAX_JOBS][MAX_JOBS];
    memcpy(original, graph->edges, sizeof(original));

    for (int i = 0; i < graph->job_count; i++){
        if (graph->jobs[i].barrier[0] == '\0'){
            continue;
        }
        for (int j = 0; j < graph->job_count; j++){
            if (original[i][j]){
                for (int k = 0; k < graph->job_count; k++){
                    if (strcmp(graph->jobs[i].barrier, graph->jobs[k].barrier) == 0){
                        graph->edges[k][j] = 1;
                    }
                }
            }
        }
    }
}
