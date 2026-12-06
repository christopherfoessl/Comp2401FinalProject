/*
* building.c is the main file dealing with the initialization and logic behind the building.
* It provides the building with an initial state matching that of the building struct and loads from a file.
* The building is responsible for freeing memory as it also loads the hunters, rooms, connects the rooms, and adds the hunters.
*/


#include "defs.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int load_header(FILE *fp, unsigned char *entry_room, unsigned short *room_count, int *record_size, Van **van_out){
    char magic[4];
    char version;
    char EMF_devices;
    char radio_devices;
    char temperature_devices;
    char fingerprint_devices;
    char writing_devices;
    
    fseek(fp, 0, SEEK_SET);

    if (fread(magic, 4, 1, fp) != 1 ||
        fread(&version, 1, 1, fp) != 1 ||
        fread(entry_room, 1, 1, fp) != 1 ||
        fread(room_count, 2, 1, fp) != 1 ||
        fread(&EMF_devices, 1, 1, fp) != 1 ||
        fread(&radio_devices, 1, 1, fp) != 1 ||
        fread(&temperature_devices, 1, 1, fp) != 1 ||
        fread(&fingerprint_devices, 1, 1, fp) != 1 ||
        fread(&writing_devices, 1, 1, fp) != 1) {
        return C_ERR_IO;
    }

    if (memcmp(magic, "BLDG", 4) != 0) return C_ERR_BAD_INPUT;
    if (*room_count == 0 || *room_count > 32) return C_ERR_BAD_INPUT;
    if (*entry_room >= *room_count) return C_ERR_BAD_INPUT;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    *record_size = (size - 16) / *room_count;
    if (*record_size <= 4) return C_ERR_BAD_INPUT;
    
    fseek(fp, 16, SEEK_SET);

    Van* van = malloc(sizeof(Van));
    if(van == NULL){
        return C_ERR_ALLOC;
    }
    
    //declaring the semiphores 
    sem_init(&van->devices[evidence_index(EV_EMF)], 0, (unsigned char)EMF_devices);
    sem_init(&van->devices[evidence_index(EV_RADIO)], 0, (unsigned char)radio_devices);
    sem_init(&van->devices[evidence_index(EV_TEMPERATURE)], 0, (unsigned char)temperature_devices);
    sem_init(&van->devices[evidence_index(EV_FINGERPRINTS)], 0, (unsigned char)fingerprint_devices);
    sem_init(&van->devices[evidence_index(EV_WRITING)], 0, (unsigned char)writing_devices);
    //setting the mutex to null
    pthread_mutex_init(&van->lock, NULL);

    van->evidence = EV_NONE;

    *van_out = van;
    
    return C_OK;
}

static int load_rooms(struct Building* building, FILE *fp, unsigned char entry_room, unsigned short room_count, int record_size, Van *van){
    for(int i = 0; i < room_count; i++){
        Room *room = calloc(1, sizeof(Room));
        if (room == NULL) {
            return C_ERR_ALLOC;
        }

        // init mutex
        if (pthread_mutex_init(&room->lock, NULL) != 0) {
            free(room);
            return C_ERR_BAD_INPUT;
        }

        room->lock_initialized = true;

        // store so building cleanup can clean if fails
        building->rooms[i] = room;
        // 3 because the 4 tailing bytes and the added one for null pointer
        char* ptr_room_name = malloc(record_size - 3);

        if (ptr_room_name == NULL) {
            return C_ERR_ALLOC;
        }

        if (fread(ptr_room_name, record_size - 4, 1, fp) != 1) {
            free(ptr_room_name);
            return C_ERR_IO;
        }
        
        ptr_room_name[record_size - 4] = '\0';

        fseek(fp, 4, SEEK_CUR); 

        room->index = i;
        room->name = ptr_room_name;

        if(i == entry_room){
            room->van = van;
        } else{
            room->van = NULL;
        }

        building->rooms[i] = room;
    }
    return C_OK;
}

int connect_rooms(struct Building* building, const char* path, int room_count, int record_size){
    FILE *fp = fopen(path, "rb");

    if(fp == NULL){
        return C_ERR_IO;
    }
    
    fseek(fp, 16, SEEK_SET);
    
    for(int i = 0; i < room_count; i++){
        fseek(fp, record_size - 4, SEEK_CUR);
        
        unsigned int connections;
        if (fread(&connections, 4, 1, fp) != 1) {
            fclose(fp);
            return C_ERR_IO;
        }

        for(int j = 0; j < room_count; j++){
            if((connections >> j) & 1){
                //add room j to room i's list of connections in the next empty slot
                building->rooms[i]->connections[building->rooms[i]->num_connections] = building->rooms[j];
                building->rooms[i]->num_connections++;
            }
        }
    }
    fclose(fp);
    return C_OK;
}

int building_load(struct Building* building, const char* path){
    if (building == NULL || path == NULL) return C_ERR_BAD_ARG;

    // start empty so cleanup is always safe
    for (int i = 0; i < 32; i++) {
        building->rooms[i] = NULL;
    }

    building->van = NULL;
    building->room_count = 0;
    building->entry = 0;
    building->hunters = NULL;
    building->num_hunters = 0;
    building->hunter_capacity = 0;

    FILE *fp = fopen(path, "rb");

    if(fp == NULL){
        return C_ERR_IO;
    }

    unsigned char entry_room;
    unsigned short room_count;
    int record_size;
    Van* van = NULL;

    int err = load_header(fp, &entry_room, &room_count, &record_size, &van);
    if (err == C_OK) {
        building->van = van;
        building->room_count = room_count;
        err = load_rooms(building, fp, entry_room, room_count, record_size, van);

        if (err == C_OK){

            if (entry_room >= building->room_count){
                err = C_ERR_BAD_INPUT;
            } else {
                building->entry = building->rooms[entry_room];
            }
        }
    }

    fclose(fp);

    if (err == C_OK) err = connect_rooms(building, path, room_count, record_size);

    if (err != C_OK) {
        building_cleanup(building);
        return err;
    }
    return C_OK;
}


Hunter *hunter_create(const char *name) {
    Hunter *hunter = malloc(sizeof(Hunter));
    if (hunter == NULL) return NULL;

    strncpy(hunter->name, name, 24);
    hunter->name[24] = '\0';

    hunter->room         = NULL;
    hunter->device       = EV_NONE;
    hunter->found        = EV_NONE;
    hunter->fear         = 0;
    hunter->fear_max     = 0;
    hunter->turn_count   = HUNTER_TURNS;
    hunter->heading_back = false;
    hunter->searches     = 0;
    hunter->id           = 0;
    hunter->exit_reason = EXIT_NONE;

    hunter->trail = malloc(sizeof(Trail));
    if (hunter->trail == NULL) {
        free(hunter);
        return NULL;
    }
    hunter->trail->head = NULL;

    return hunter;
}
int hunters_append(struct Building* building, struct Hunter* hunter){
    if(building->num_hunters == building->hunter_capacity){
        int new_capacity = (building->hunter_capacity == 0) ? 4 : building->hunter_capacity * 2;
        Hunter** new_arr = malloc(new_capacity * sizeof(Hunter*));
        if(new_arr == NULL){
            return C_ERR_ALLOC;
        }

        for(int i = 0; i < building->num_hunters; i++){
            new_arr[i] = building->hunters[i];
        }

        free(building->hunters);   
        building->hunters = new_arr;
        building->hunter_capacity = new_capacity;
    }
    hunter->id = building->num_hunters;
    building->hunters[building->num_hunters] = hunter;
    building->num_hunters++;
    return C_OK;
}

int load_hunters(struct Building* building, const char* path){
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) return C_ERR_IO;

    char buffer[25];
    while (fread(buffer, 24, 1, fp) == 1) {   
        buffer[24] = '\0';

        Hunter* hunter = hunter_create(buffer);
        // free to avoid memory leak
        if (hunter == NULL) {
            fclose(fp);

            for (int i = 0; i < building->num_hunters; i++) {
                free(building->hunters[i]);
            }

            free(building->hunters);
            building->hunters = NULL;
            building->num_hunters = 0;
            building->hunter_capacity = 0;

            return C_ERR_ALLOC;
    }

        if (hunters_append(building, hunter) != C_OK) {
            free(hunter);

            for (int i = 0; i < building->num_hunters; i++) {
                free(building->hunters[i]);
            }

            free(building->hunters);
            building->hunters = NULL;
            building->num_hunters = 0;
            building->hunter_capacity = 0;

            fclose(fp);
            return C_ERR_ALLOC;
        }
    }
    fclose(fp);
    return C_OK;
}

// potential code for building print, move to building file
void building_print(const Building* building) {
	printf("Building: %d rooms, entry: %s\n", building->room_count, building->entry->name);

	for (int i = 0; i < building->room_count; i++) {
		Room *room = building->rooms[i];

		printf("[%d] %s -> ", room->index, room->name);

		for (int j = 0; j < room->num_connections; j++) {
			printf("%s", room->connections[j]->name);
			if (j < room->num_connections - 1) {
				printf(", ");
			}	
		}
	
		printf("\n");
	}	
}

void building_cleanup(struct Building* building) {
    if (building == NULL) 
        return;

    // frees each room and its name
    for (int i = 0; i < building->room_count; i++) {
        if (building->rooms[i] != NULL) {

            if (building->rooms[i]->lock_initialized) {
                pthread_mutex_destroy(&building->rooms[i]->lock);
                building->rooms[i]->lock_initialized = false;
            }

            free(building->rooms[i]->name);
            free(building->rooms[i]);
            building->rooms[i] = NULL;
        }
    }

    // free van
    free(building->van);
    building->van = NULL;

    //free hunter
    for (int i = 0; i < building->num_hunters; i++) {
        Hunter* hunter = building->hunters[i];

        if (hunter->trail != NULL) {
            clear_trail(hunter);
            free(hunter->trail);
            hunter->trail = NULL;
        }
        recorder_close(&hunter->recorder);

        free(hunter);
    }

    
    free(building->hunters);
    building->hunters = NULL;

    // reset fields
    building->room_count = 0;
    building->entry = NULL;
    building->num_hunters = 0;
    building->hunter_capacity = 0;

}