/*
 * room.c is responsible for managing room operations and maintaining
 * room state within the simulation. It provides functions for entities
 * to enter, leave, and exit rooms, as well as for the ghost to leave
 * evidence and hunters to search for evidence.
 *
 * it also handles syncronization to protect against multiple entities
 * touching room state at the same time when running the simulation multi threadded.
 */


#include "defs.h"
#include <stdlib.h> 
#include <string.h> 

int room_enter(Room *room, struct Ghost *ghost, struct Hunter *hunter, bool heading_back){
    
    if(hunter == NULL && ghost == NULL ){
        return C_ERR_BAD_ARG;
    }
    if(hunter && ghost){
        return C_ERR_BAD_ARG;
    }

    if(room == NULL){
        return C_ERR_BAD_ARG;
    }

    pthread_mutex_lock(&room->lock);

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = room;
        room->hunter_count = room->hunter_count + 1;
        record_event(rec, REC_ENTER, room->index, heading_back);
    }
    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = room;
        room->ghost_present = true;
        record_event(rec, REC_ENTER, room->index, 0);
    }

    pthread_mutex_unlock(&room->lock);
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

    pthread_mutex_lock(&room->lock);

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = NULL;
        room->hunter_count = room->hunter_count - 1;
        record_event(rec, REC_LEAVE, room->index, 0);
    }

    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = NULL;
        room->ghost_present = false;
        record_event(rec, REC_LEAVE, room->index, 0);
    }

    pthread_mutex_unlock(&room->lock);
    return C_OK;

}


int room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence){
    
    if(room == NULL || rec == NULL || evidence == EV_NONE){
        return C_ERR_BAD_INPUT;
    }

    pthread_mutex_lock(&room->lock);

    room->evidence |= evidence;
    record_event(rec, REC_HAUNT, room->index, evidence);

    pthread_mutex_unlock(&room->lock);
    return C_OK;
}   

bool room_search(Room* room, Recorder* rec, enum EvidenceType device){
    if(room == NULL || rec == NULL || device == EV_NONE){
        return false;
    }
    pthread_mutex_lock(&room->lock);

    record_event(rec, REC_READ, room->index, device);

    if(device & room->evidence){
        record_event(rec, REC_FOUND, room->index, device);
        pthread_mutex_unlock(&room->lock);
        return true;
    }
    
    pthread_mutex_unlock(&room->lock);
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

    pthread_mutex_lock(&room->lock);

    if(ghost == NULL){
        Recorder* rec = &hunter->recorder;
        hunter->room = NULL;
        room->hunter_count = room->hunter_count - 1;
        record_event(rec, REC_EXIT, room->index, reason);
    }

    if(hunter == NULL){
        Recorder* rec = &ghost->recorder;
        ghost->room = NULL;
        room->ghost_present = false;
        record_event(rec, REC_EXIT, room->index, reason);
    }

    pthread_mutex_unlock(&room->lock);
    return C_OK;
}