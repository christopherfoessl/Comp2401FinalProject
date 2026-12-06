/*
* ghost.c is the file responsible for providing behavior and dealing with
* the state of the ghost (it's struct) in the simulation. It provides methods to
* place the ghost in the building, move the ghost, make the ghost haunt, along with
* helper methods for multi threading.
*/


#include "defs.h"
#include "tools.h"
#include <stdlib.h>

// threading
void *ghost_thread(void *arg) {
    Ghost *ghost = arg;

    while (ghost->room != NULL) {
        int err = ghost_turn(ghost);

        if (err != C_OK)
            break;
    }

    return NULL;
}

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
    if (ghost->room == NULL)
        return C_ERR_BAD_INPUT;

    // set turn budget
    ghost->turn_count = GHOST_TURNS;


    ghost->room->ghost_present = true;

    // open recorder
    int err = recorder_open(&ghost->recorder, ENTITY_GHOST, 0);
    if (err != C_OK) {
        ghost->room->ghost_present = false;
        ghost->room = NULL;
        return err;
    }
    // Record initialization (no room function for INIT, so this stays manual)
    record_event(&ghost->recorder, REC_INIT,
                 ghost->room->index, ghost->type);

    return C_OK;
}


int ghost_move(Ghost *ghost) {
    if (ghost == NULL || ghost->room == NULL)
        return C_ERR_BAD_ARG;

    Room *current_room = ghost->room;

    // case where no connected rooms to move to
    if (current_room->num_connections == 0)
        return C_OK;

    // choose random connected room
    int index = tools_rand_int(0, current_room->num_connections);
    Room *next_room = current_room->connections[index];

    pthread_mutex_lock(&current_room->lock);

    // check whether hunters are present
    if (current_room->hunter_count > 0) {
        pthread_mutex_unlock(&current_room->lock);
        return C_OK;
    }

    pthread_mutex_unlock(&current_room->lock);

    // leave current room
    room_leave(current_room, ghost, NULL);

    room_enter(next_room, ghost, NULL, false);

    return C_OK;
}




int ghost_haunt(Ghost *ghost) {
    if (ghost == NULL || ghost->room == NULL)
        return C_ERR_BAD_ARG;

    enum EvidenceType evidence[3];
    int count = 0;

    // Find the three evidence types belonging to this ghost
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        enum EvidenceType type = evidence_from_index(i);

        if (ghost->type & type) {
            evidence[count] = type;
            count++;
        }
    }

    // chooses one of the three evidence types
    int index = tools_rand_int(0, count);
    enum EvidenceType selected = evidence[index];

    room_haunt(ghost->room, &ghost->recorder, selected);

    return C_OK;
}





int ghost_turn(Ghost *ghost) {
    if (ghost == NULL || ghost->room == NULL)
        return C_ERR_BAD_ARG;


    if (ghost->turn_count == 0) {

        // remove ghost from its room and record the exit
        room_exit(ghost->room, ghost, NULL, 0);

        ghost->room = NULL;

        recorder_close(&ghost->recorder);

        return C_OK;
    }

    // random choose an action
    int action = tools_rand_int(0, 2);

    int err;

    if (action == 0) {
        // move
        err = ghost_move(ghost);
    } else {
        // leave evidence
        err = ghost_haunt(ghost);
    }

    if (err != C_OK)
        return err;


    ghost->turn_count--;

    // exit if turn count expired
    if (ghost->turn_count == 0) {

        // remove ghost from its room and record the exit
        room_exit(ghost->room, ghost, NULL, 0);

        ghost->room = NULL;

        recorder_close(&ghost->recorder);

        return C_OK;
    }

    // end the turn
    record_end_turn(&ghost->recorder);

    return C_OK;
}

bool room_ghost_here(Room* room){

    pthread_mutex_lock(&room->lock);
    bool here = room->ghost_present;
    pthread_mutex_unlock(&room->lock);
    return here;

}
