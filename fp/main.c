#include <stdio.h>

#include "defs.h"

/* A starting point: change this file however you like. */
int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

    Building building;

    int err = building_load(&building, config.building);
    if (err != C_OK){
        return 1;
    }

    err = load_hunters(&building, config.crew);
    if (err != C_OK){
        return 1;
    }

    Ghost ghost;
    err = ghost_place(&ghost, &building);
    if (err != C_OK){
        building_cleanup(&building);
        return 1;
    }
    
    while(ghost.room != NULL){
        ghost_turn(&ghost, &building);
    }
    // TODO: load the building, then the crew, then place the ghost.
    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.
    // TODO: clean up the building.

    
    building_cleanup(&building);   
    return 0;
}
