#include <stdio.h>

#include "defs.h"

// used by hunter turns only used in main to see if any hunters left in building
bool any_hunter_active(Building* building){
    for (int i = 0; i < building->num_hunters; i++) {
        if (building->hunters[i]->room != NULL) {
            return true;
        }
    }
    return false;
}

/* A starting point: change this file however you like. */
int main(int argc, char* argv[]){
    struct Config config;
    Building building;
    Ghost ghost;
    if(config.threaded){

    }
        if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

        Building building;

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

        Ghost ghost;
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

        //while loop for each turn, if there is no hunters in any rooms in the building or the ghost has exited then break print then clean 
        while(ghost.room != NULL || any_hunter_active(&building)){

            //check ghost still exists then run a ghost turn
            if(ghost.room != NULL){
                err = ghost_turn(&ghost, &building);
                if(err != C_OK){
                    break;
                }
            }

            //loop over hunters and run their turn 
            for(int i = 0; i < building.num_hunters; i++){
                if(building.hunters[i]->room != NULL){
                    err = hunter_turn(&building, building.hunters[i]);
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

        building_print(&building);

        building_cleanup(&building);
    
        return 0;
}
