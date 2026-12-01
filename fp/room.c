#include "defs.h"
#include <stdlib.h> 
#include <string.h> 

int room_enter(Room *room, struct Ghost *ghost, struct Hunter *hunter, bool trail){
    
    if(hunter == NULL && ghost == NULL ){
        return C_ERR_BAD_ARG;
    }
    if(hunter && ghost){
        return C_ERR_BAD_ARG;
    }

    if(room == NULL){
        return C_ERR_BAD_ARG;
    }

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = room;
        room->hunter_count = room->hunter_count + 1;
        record_event(rec, REC_ENTER, room->index, trail);

        return C_OK;
    }
    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = room;
        room->ghost_present = true;
        record_event(rec, REC_ENTER, room->index, 0);

        return C_OK;
    }
    return C_OK;
}

int room_leave(Room *room, struct Ghost *ghost, struct Hunter *hunter){

    if(hunter == NULL && ghost == NULL ){
        return C_ERR_BAD_ARG;
    }

    if(hunter && ghost){
        return C_ERR_BAD_ARG;
    }

    if(room == NULL){
        return C_ERR_BAD_ARG;
    }

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = NULL;
        room->hunter_count = room->hunter_count - 1;
        record_event(rec, REC_LEAVE, room->index, 0);

        return C_OK;
    }

    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = NULL;
        room->ghost_present = false;
        record_event(rec, REC_LEAVE, room->index, 0);

        return C_OK;
    }
    return C_OK;
}


int room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence){
    
    if(room == NULL || rec == NULL || evidence == EV_NONE){
        return C_ERR_BAD_INPUT;
    }

    room->evidence |= evidence;
    record_event(rec, REC_HAUNT, room->index, evidence);

    return C_OK;
}   

bool room_search(Room* room, Recorder* rec, enum EvidenceType device){
    if(room == NULL || rec == NULL || device == EV_NONE){
        return false;
    }

    record_event(rec, REC_READ, room->index, device);

    if(device & room->evidence){
        room->evidence &= ~device;
        record_event(rec, REC_FOUND, room->index, device);
        return true;
    }

    return false;
}

int room_exit(Room *room, struct Ghost *ghost, struct Hunter *hunter, int reason){

    if(hunter == NULL && ghost == NULL ){
        return C_ERR_BAD_ARG;
    }

    if(hunter && ghost){
        return C_ERR_BAD_ARG;
    }

    if(room == NULL){
        return C_ERR_BAD_ARG;
    }

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = NULL;
        room->hunter_count = room->hunter_count - 1;
        record_event(rec, REC_EXIT, room->index, reason);

        return C_OK;
    }

    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = NULL;
        room->ghost_present = false;
        record_event(rec, REC_EXIT, room->index, 0);

        return C_OK;
    }
    return C_OK;
}