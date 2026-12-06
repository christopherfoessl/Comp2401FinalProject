#include <stdio.h>

#include "defs.h"

/*
this file is what builds the programming calling functions from all other c files
it loads the building through calling functions from the building.c file and info from the specified
input in config.building, it then does the same for the crew. then places the ghost and the crew using 
functions in ghost.c and hunters.c, then will print the result. if the program is run sequentially it will run, 
the second main block of code which processes the ghost turn first, then each hunter in the order within the hunters
array in building. This will run each turn until either all hunters exit, or it reaches dawn (200 turns),
if the program is run sequentially we place the hunters and ghost the same way, alocate a p_thread and create a thread 
for each hunter as well as the ghost and run the simulation once complete with rejoin the threads. in both cases
we print the results
*/

// used by hunter turns only used in main to see if any hunters left in building
bool any_hunter_active(Building* building){
    for (int i = 0; i < building->num_hunters; i++) {
        if (building->hunters[i]->room != NULL) {
            return true;
        }
    }
    return false;
}

// prints each hunter's exit reason, the ghost the case board names, and the actual ghost
static void print_results(Building* building, Ghost* ghost){
    printf("\n=== Results ===\n");

    for (int i = 0; i < building->num_hunters; i++) {
        Hunter* h = building->hunters[i];
        printf("%-24s %s\n", h->name, exit_reason_to_string(h->exit_reason));
    }

    enum GhostType guess;
    if (evidence_identifies_ghost(building->van->evidence, &guess)) {
        printf("Case board identifies: %s\n", ghost_to_string(guess));
    } else {
        printf("Case board identifies: no ghost (not enough evidence)\n");
    }
    printf("Actual ghost:          %s\n", ghost_to_string(ghost->type));
}

/* A starting point: change this file however you like. */
int main(int argc, char* argv[]){
    struct Config config;
    Building building;
    Ghost ghost;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;
    
    int err = building_load(&building, config.building);
    if (err != C_OK){
        printf("Simulation stopped: error %d\n", err);
        return 1;
    }

    err = load_hunters(&building, config.crew);
    if (err != C_OK){
        printf("Simulation stopped: error %d\n", err);
        building_cleanup(&building);
        return 1;
    }

    err = ghost_place(&ghost, &building);
    if (err != C_OK){
        printf("Simulation stopped: error %d\n", err);
        building_cleanup(&building);
        return 1;
    }

    //place hunters at start
    for(int i = 0; i < building.num_hunters; i++){
        err = hunter_place(building.hunters[i], &building, config.fear_max);
        if(err != C_OK){
            printf("Simulation stopped: error %d\n", err);
            building_cleanup(&building);
            return 1;
        }
    }
    //threaded
    if(config.threaded){

        // this is where the ghost_thread is stored
        pthread_t ghost_thread_id;
        //this is where the hunter_threads are stored
        pthread_t* hunter_threads = malloc(building.num_hunters * sizeof(pthread_t));

        //fail on malloc
        if(hunter_threads == NULL){
            return C_ERR_ALLOC;
        }

        //create the thread for ghost at id using the threaded method and taking the address of ghost as the arg
        pthread_create(&ghost_thread_id, NULL, ghost_thread, &ghost);
        for(int i = 0; i < building.num_hunters; i++){
            //create each thread for each hunter storing it in hunter threads and running the threadded system
            pthread_create(&hunter_threads[i], NULL, hunter_thread, building.hunters[i]);
        }

        //join the ghost thread
        pthread_join(ghost_thread_id, NULL);
        for(int i = 0; i < building.num_hunters; i++){
            //join the hunters
            pthread_join(hunter_threads[i], NULL);
        }
        free(hunter_threads); 
        print_results(&building, &ghost);
        building_cleanup(&building);
        return 0;
    }
    //non threaded
    else {

        //while loop for each turn, if there is no hunters in any rooms in the building or the ghost has exited then break print then clean 
        while(ghost.room != NULL || any_hunter_active(&building)){

            //check ghost still exists then run a ghost turn
            if(ghost.room != NULL){
                err = ghost_turn(&ghost);
                if(err != C_OK){
                    break;
                }
            }

            //loop over hunters and run their turn 
            for(int i = 0; i < building.num_hunters; i++){
                if(building.hunters[i]->room != NULL){
                    err = hunter_turn(building.hunters[i]);
                    if(err != C_OK){
                        //break the for loop on err
                        break;
                    }
                }
            }

            //break the while loop on err
            if(err != C_OK){
                break;
            }
        }

        //if there was an error from the loop then display error to screen
        if (err != C_OK) {  
            printf("Simulation stopped: error %d\n", err);
            return 1;
        }
        print_results(&building, &ghost);
        building_cleanup(&building);
    
        return 0;
    }
}
