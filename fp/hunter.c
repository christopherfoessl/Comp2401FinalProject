#include "defs.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
/*
hunter.c is all functions that maniuplate the hunter struct, it holds hunters place which places the hunters at the start,
and a function that runs each hunter turns, all other fuctions created are sub functions that do specific tasks at each condition
for example if the hunter has found evidence it calls hunter retrace it retraces its steps based on the trail or hunter wander
which will choose a random room for the hunter to go into at the end of the turn given the condition is met. for any interation with
the van hunters.c calls functions from van.c.
*/

// for hunter threading
void *hunter_thread(void *arg) {
    Hunter *hunter = arg;

    while (hunter->room != NULL) {
        int err = hunter_turn(hunter);

        if (err != C_OK)
            break;
    }

    return NULL;
}

int hunter_place(Hunter* hunter, Building* building, int max_fear){
    if(hunter == NULL || building == NULL){
        return C_ERR_BAD_ARG;
    }
    int err = recorder_open(&hunter->recorder, ENTITY_HUNTER, hunter->id);
    if(err != C_OK){
        return err;
    }
    hunter->room = building->entry;
    hunter->room->hunter_count++;
    record_event(&hunter->recorder, REC_INIT, building->entry->index, 0);
    hunter->fear_max = max_fear;
    return C_OK;
}
int hunter_turn(Hunter* hunter){
    int err;
    bool report_success;
    bool avalible_devices;
    bool ghost_present;

    ghost_present = room_ghost_here(hunter-> room); 
    

    //using a lock on the ghost variable in order to protect it from race conditions
    if(ghost_present){
        hunter->fear++;
    }
    
    if(hunter->fear >= hunter->fear_max){
        hunter->exit_reason = EXIT_EVIDENCE;
        err = room_exit(hunter->room, NULL, hunter, EXIT_AFRAID);
        if(err != C_OK) return err;
        clear_trail(hunter);
        recorder_close(&hunter->recorder);
        return C_OK;
    }

    if(hunter->turn_count <= 0){
        hunter->exit_reason = EXIT_DAWN;
        err = room_exit(hunter->room, NULL, hunter, EXIT_DAWN);
        if(err != C_OK) return err;
        clear_trail(hunter);
        recorder_close(&hunter->recorder);
        return C_OK;
    }

    //used a if else tree for design
    //if they dont have a device or theyre heading back and at the van
    if(hunter->room->van != NULL && (hunter->device == EV_NONE || hunter->heading_back)){
        report_success = van_report(hunter, hunter->room->van);
        if(report_success){
            hunter->exit_reason = EXIT_EVIDENCE;
            err = room_exit(hunter->room, NULL, hunter, EXIT_EVIDENCE);
            if(err != C_OK) return err;
            clear_trail(hunter);
            recorder_close(&hunter->recorder);
            return C_OK;
        }
        else {
            van_return(hunter, hunter->room->van);
            avalible_devices = van_take(hunter, hunter->room->van);
            if(!avalible_devices){
                hunter->turn_count--;
                record_end_turn(&hunter->recorder);
                return C_OK;
            }
            else{
                hunter_search(hunter);
                if(hunter->heading_back){
                    err = hunter_retrace(hunter);
                    if(err != C_OK) return err;
                }
                else{
                    err = hunter_wander(hunter);
                    if(err != C_OK) return err;
                }
                hunter->turn_count--;
                record_end_turn(&hunter->recorder);
                return C_OK;
            }
        }
    } else if(hunter->device != EV_NONE){
        hunter_search(hunter);
        if(hunter->heading_back){
            err = hunter_retrace(hunter);
            if(err != C_OK) return err;
        }
        else{
            err = hunter_wander(hunter);
            if(err != C_OK) return err;
        }
        if(hunter->room->van != NULL){
            clear_trail(hunter);
        }
        hunter->turn_count--;
        record_end_turn(&hunter->recorder);
        return C_OK;
    } else {
        hunter->turn_count--;
        record_end_turn(&hunter->recorder);
        return C_OK;
    }
}


int hunter_retrace(Hunter* hunter){
    Room* last_room = peek_trail(hunter);
    if (last_room == NULL) return C_OK; 

    int err = room_leave(hunter->room, NULL, hunter);
    if(err != C_OK) return err;

    err = room_enter(last_room, NULL, hunter, true);
    if(err != C_OK) return err;

    pop_trail(hunter);
    return C_OK;
}

int hunter_wander(Hunter* hunter){
    Room* room = hunter->room;

    if (room->num_connections == 0) {
        return C_OK;   
    }

    int i = tools_rand_int(0, room->num_connections);
    Room *next = room->connections[i];
    int err = push_trail(hunter, room);

    if(err != C_OK){
        return err;
    }
    
    err = room_leave(hunter->room, NULL, hunter);
    if(err != C_OK){
        return err;
    }
    
    err = room_enter(next, NULL, hunter, false);
    if(err != C_OK){
        return err;
    }

    return C_OK;
}

int push_trail(Hunter* hunter, Room* room){
    TrailNode *node = malloc(sizeof(TrailNode));
    if (node == NULL) return C_ERR_ALLOC;

    node->room = room;
    node->next = hunter->trail->head;
    hunter->trail->head = node;
    return C_OK;
}

Room* peek_trail(Hunter* hunter){
    if (hunter->trail->head == NULL) return NULL;
    return hunter->trail->head->room;
}

void pop_trail(Hunter* hunter){
    if (hunter->trail->head == NULL) return;
    TrailNode* trail_head = hunter->trail->head;
    hunter->trail->head = hunter->trail->head->next;
    free(trail_head);
}

void hunter_search(Hunter* hunter){
    if (hunter->device == EV_NONE) return;

    if (room_search(hunter->room, &hunter->recorder, hunter->device)) {
        hunter->found |= hunter->device;
        hunter->heading_back = true;
    } else {
        hunter->searches++;
        if (hunter->searches >= GIVE_UP_SEARCHES) {
            hunter->heading_back = true;
        }
    }
}

void clear_trail(Hunter* hunter){
    while (hunter->trail->head != NULL) {
        pop_trail(hunter);
    }
}

int hunter_leave(Hunter* hunter, enum ExitReason reason){
    int err = room_exit(hunter->room, NULL, hunter, reason);
    recorder_close(&hunter->recorder);
    clear_trail(hunter);
    return err;
}
