#include "common.h"
#include <yaml.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

#define MAX_CONFIG 262144

int read_file(const char *path, unsigned char *buffer){
    int fd = open(path, O_RDONLY);
    if (fd == -1){
        return -1;
    }
    int size = 0;
    while (size < MAX_CONFIG){
        ssize_t n = read(fd, buffer + size, MAX_CONFIG - size);
        if (n == 0){
            close(fd);
            return size;
        }
        if (n == -1){
            close(fd);
            return -1;
        }
        size += n;
    }
    close(fd);
    return -1;
}

char *get_text(yaml_node_t *node){
    if (!node || node->type != YAML_SCALAR_NODE){
        return NULL;
    }
    char *text = (char *)node->data.scalar.value;
    if (strlen(text) != node->data.scalar.length){
        return NULL;
    }
    return text;
}

yaml_node_t *get_field(yaml_document_t *doc, yaml_node_t *node, const char *name){
    if (!node || node->type != YAML_MAPPING_NODE){
        return NULL;
    }
    for (yaml_node_pair_t *p = node->data.mapping.pairs.start; p < node->data.mapping.pairs.top; p++){
        char *key = get_text(yaml_document_get_node(doc, p->key));
        if (key && strcmp(key, name) == 0){
            return yaml_document_get_node(doc, p->value);
        }
    }
    return NULL;
}

int get_number(yaml_node_t *node){
    char *text = get_text(node);
    if (!text || !text[0]){
        return -1;
    }
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno || *end != '\0' || value <= 0 || value > INT_MAX){
        return -1;
    }
    return (int)value;
}

int has_barrier(Graph *graph, const char *name){
    for (int i = 0; i < graph->barrier_count; i++){
        if (strcmp(graph->barriers[i], name) == 0){
            return 1;
        }
    }
    return 0;
}

int read_barriers(yaml_document_t *doc, yaml_node_t *list, Graph *graph){
    if (!list){
        return 1;
    }
    if (list->type != YAML_SEQUENCE_NODE){
        return 0;
    }
    for (yaml_node_item_t *p = list->data.sequence.items.start; p < list->data.sequence.items.top; p++){
        char *name = get_text(yaml_document_get_node(doc, *p));
        if (!name || !name[0] || strlen(name) >= MAX_NAME || graph->barrier_count == MAX_JOBS || has_barrier(graph, name)){
            return 0;
        }
        strcpy(graph->barriers[graph->barrier_count], name);
        graph->barrier_count++;
    }
    return 1;
}

int read_job(yaml_document_t *doc, yaml_node_t *node, Graph *graph){
    if (graph->job_count == MAX_JOBS){
        return 0;
    }
    int id = get_number(get_field(doc, node, "id"));
    char *command = get_text(get_field(doc, node, "command"));
    if (id == -1 || find_job(graph, id) != -1 || !command || !command[0] || strlen(command) >= MAX_COMMAND){
        return 0;
    }
    Job *job = &graph->jobs[graph->job_count];
    job->id = id;
    strcpy(job->command, command);
    yaml_node_t *barrier = get_field(doc, node, "barrier");
    if (barrier){
        char *name = get_text(barrier);
        if (!name || !has_barrier(graph, name)){
            return 0;
        }
        strcpy(job->barrier, name);
    }
    job->status = WAITING;
    graph->job_count++;
    return 1;
}

int read_dependencies(yaml_document_t *doc, yaml_node_t *node, Graph *graph, int index){
    yaml_node_t *list = get_field(doc, node, "dependencies");
    if (!list || list->type != YAML_SEQUENCE_NODE){
        return 0;
    }
    for (yaml_node_item_t *p = list->data.sequence.items.start; p < list->data.sequence.items.top; p++){
        int id = get_number(yaml_document_get_node(doc, *p));
        int from = find_job(graph, id);
        if (from == -1){
            return 0;
        }
        graph->edges[from][index] = 1;
    }
    return 1;
}

int parse_config(yaml_document_t *doc, Graph *graph){
    yaml_node_t *root = yaml_document_get_root_node(doc);
    graph->max_parallel = get_number(get_field(doc, root, "max_jobs"));
    if (graph->max_parallel < 1 || graph->max_parallel > MAX_JOBS){
        return 0;
    }
    if (!read_barriers(doc, get_field(doc, root, "barriers"), graph)){
        return 0;
    }
    yaml_node_t *list = get_field(doc, root, "jobs");
    if (!list || list->type != YAML_SEQUENCE_NODE){
        return 0;
    }
    for (yaml_node_item_t *p = list->data.sequence.items.start; p < list->data.sequence.items.top; p++){
        if (!read_job(doc, yaml_document_get_node(doc, *p), graph)){
            return 0;
        }
    }
    int i = 0;
    for (yaml_node_item_t *p = list->data.sequence.items.start; p < list->data.sequence.items.top; p++, i++){
        if (!read_dependencies(doc, yaml_document_get_node(doc, *p), graph, i)){
            return 0;
        }
    }
    return graph->job_count > 0;
}

int read_config(const char *path, Graph *graph){
    unsigned char buffer[MAX_CONFIG];
    int size = read_file(path, buffer);
    if (size <= 0){
        return 0;
    }
    yaml_parser_t parser;
    yaml_document_t doc;
    if (!yaml_parser_initialize(&parser)){
        return 0;
    }
    yaml_parser_set_input_string(&parser, buffer, size);
    if (!yaml_parser_load(&parser, &doc)){
        yaml_parser_delete(&parser);
        return 0;
    }
    int result = parse_config(&doc, graph);
    yaml_document_delete(&doc);
    if (result){
        if (!yaml_parser_load(&parser, &doc)){
            result = 0;
        } else {
            result = yaml_document_get_root_node(&doc) == NULL;
            yaml_document_delete(&doc);
        }
    }
    yaml_parser_delete(&parser);
    return result;
}
