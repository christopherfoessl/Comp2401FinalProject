#include "defs.h"
#include <stdlib.h> 
#include <string.h> 

/*
This file is every fucnction that manipulates the van struct, it handles handing out new devices through van_take,
and recieving devices that hunters return through van return, van report handles any new evidence that has been found
and adds it to the case board. 
*/

bool van_report(Hunter* hunter, Van* van){

    pthread_mutex_lock(&van->lock);

    if(hunter->found != EV_NONE){
        van->evidence |= hunter->found;
        record_event(&hunter->recorder, REC_REPORT, hunter->room->index, hunter->found);
        hunter->found = EV_NONE;
    }

    hunter->heading_back = false;
    hunter->searches = 0;

    if (evidence_identifies_ghost(van->evidence, NULL)) {
        pthread_mutex_unlock(&van->lock);
        return true;
    }

    pthread_mutex_unlock(&van->lock);
    return false;

}

int van_return(Hunter* hunter, Van* van){

    if(hunter->device == EV_NONE) return C_OK;
    
    record_event(&hunter->recorder, REC_RETURN, hunter->room->index, hunter->device);
    //if it didnt work then return bad input since the input into the function must of been bad
    if(sem_post(&van->devices[evidence_index(hunter->device)]) != 0){
        return C_ERR_BAD_INPUT;
    }
    hunter->device = EV_NONE;
    return C_OK;
}

bool van_take(Hunter* hunter, Van* van){
    int start = tools_rand_int(0, EVIDENCE_TYPE_COUNT);
    for(int k = 0; k < EVIDENCE_TYPE_COUNT; k++){
        //use a wrap around to loop over every index similar to 2s complement
        int i = (start + k) % EVIDENCE_TYPE_COUNT;
        
        //checks if there is a device if there is none wait until next turn (use sem_trywait in order to take a device only if devices is free)
        if(sem_trywait(&van->devices[i]) == 0){
            hunter->device = evidence_from_index(i);
            record_event(&hunter->recorder, REC_CHECKOUT, hunter->room->index, hunter->device);
            return true;
        }
    }
    return false;
}