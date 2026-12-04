#include "defs.h"
#include <stdlib.h> 
#include <string.h> 

bool van_report(Hunter* hunter, Van* van){
    if(hunter->found != EV_NONE){
        van->evidence |= hunter->found;
        record_event(&hunter->recorder, REC_REPORT, hunter->room->index, hunter->found);
        hunter->found = EV_NONE;
    }
    hunter->heading_back = false;
    hunter->searches = 0;
    if (evidence_identifies_ghost(van->evidence, NULL)) {
        return true;
    }
    return false;
}

void van_return(Hunter* hunter, Van* van){
    if(hunter->device == EV_NONE) return;
    record_event(&hunter->recorder, REC_RETURN, hunter->room->index, hunter->device);
    van->devices[evidence_index(hunter->device)]++;
    hunter->device = EV_NONE;
}

bool van_take(Hunter* hunter, Van* van){
    bool available = false;
    for(int i = 0; i < EVIDENCE_TYPE_COUNT; i++){
        if(van->devices[i] > 0){
            available = true;
        }
    }

    if(!available){
        return false;
    }
    //try until you get a device
    hunter->device = evidence_from_index(tools_rand_int(0, EVIDENCE_TYPE_COUNT));
    while(van->devices[evidence_index(hunter->device)] == 0){
        hunter->device = evidence_from_index(tools_rand_int(0, EVIDENCE_TYPE_COUNT));
    }

    van->devices[evidence_index(hunter->device)]--;          
    record_event(&hunter->recorder, REC_CHECKOUT, hunter->room->index, hunter->device);
    return true;
}