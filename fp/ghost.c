#include "defs.h"
#include "tools.h"
#include <stdlib.h>

/**
 * initializes and places the ghost in the building
 *
 * @param[out] ghost   the ghost to initialize
 * @param[in]  building the building containing the rooms
 * @return C_OK on success, or an error code on failure
 */
int ghost_place(Ghost *ghost, Building *building) {
    if (ghost == NULL || building == NULL)
        return C_ERR_BAD_ARG;

    if (building->room_count < 2 || building->entry == NULL)
        return C_ERR_BAD_INPUT;

    // pick ghost type
    ghost->type = ghost_random();

    // pick random room other than entry
    int room_index = tools_rand_int(0, building->room_count - 1);

    if (room_index >= building->entry->index)
        room_index++;

    ghost->room = building->rooms[room_index];

    // set turn budget
    ghost->turn_count = 200;

    
    ghost->room->ghost_present = true;

    // open recorder
    int err = recorder_open(&ghost->recorder, ENTITY_GHOST, 0);
    if (err != C_OK) {
        ghost->room->ghost_present = false;
        ghost->room = NULL;
        return err;
    }    
    // Record initialization
    record_event(&ghost->recorder, REC_INIT,
                 ghost->room->index, ghost->type);

    return C_OK;
}

int ghost_move(Ghost *ghost, Building *building) {
    if (ghost == NULL || building == NULL || ghost->room == NULL)
        return C_ERR_BAD_ARG;

    Room *current_room = ghost->room;

    // case where no connected rooms to move to
    if (current_room->num_connections == 0)
        return C_OK;

    // choose random connected room
    int index = tools_rand_int(0, current_room->num_connections);
    Room *next_room = current_room->connections[index];

    pthread_mutex_lock(&building->occupancy_lock);

    // Check whether hunters are present
    if (current_room->hunter_count > 0) {
        pthread_mutex_unlock(&building->occupancy_lock);
        return C_OK;
    }

    // leave current room
    record_event(&ghost->recorder, REC_LEAVE, current_room->index, 0);
    current_room->ghost_present = false;

    // enter next room
    ghost->room = next_room;
    next_room->ghost_present = true;
    record_event(&ghost->recorder, REC_ENTER, next_room->index, 0);

    pthread_mutex_unlock(&building->occupancy_lock);

    return C_OK;
}
