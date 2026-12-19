#include "common.h"
#include <unistd.h>
#include <string.h>

void print_text(const char *text){
    write(1, text, strlen(text));
}

int main(int argc, char *argv[]){
    if (argc != 2){
        print_text("Usage: ./scheduler config.yaml\n");
        return 1;
    }

    Graph graph = {0};
    if (!read_config(argv[1], &graph)){
        print_text("Error: invalid config\n");
        return 1;
    }
    if (has_cycle(&graph)){
        print_text("Error: graph contains a cycle\n");
        return 1;
    }
    if (!is_connected(&graph)){
        print_text("Error: graph is not connected\n");
        return 1;
    }
    if (!check_start_end(&graph)){
        print_text("Error: no start or end jobs\n");
        return 1;
    }

    apply_barriers(&graph);
    if (has_cycle(&graph)){
        print_text("Error: barriers create a cycle\n");
        return 1;
    }

    if (!run_scheduler(&graph)){
        print_text("DAG stopped\n");
        return 1;
    }
    print_text("DAG completed\n");
    return 0;
}
