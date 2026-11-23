#include "defs.h"

static int load_header(FILE *fp, char *entry_room, short *room_count, int *record_size, Van **van_out){
    int magic;
    char version;
    char EMF_devices;
    char radio_devices;
    char temperature_devices;
    char fingerprints_devices;
    char writing_devices;

    fread(&magic, 4, 1, fp);
    fread(&version, 1, 1, fp);
    fread(entry_room, 1, 1, fp);
    fread(room_count, 2, 1, fp);
    fread(&EMF_device, 1, 1, fp);
    fread(&radio_devices, 1, 1, fp);
    fread(&temperature_devices, 1, 1, fp);
    fread(&fingerprints_devices, 1, 1, fp);
    fread(&writing_devices, 1, 1, fp);

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    *record_size = (size - 16) / *room_count;

    Van* van = malloc(sizeof(Van));
    van->emf_devices = EMF_devices;
    van->radio_devices = radio_devices;
    van->temerature_devices = temperature_devices;
    van->fingerprint_devices = fingerprints_devices;
    van->writing_devices = writing_devices;

    *van_out = van;
    return C_OK;
}

static int load_rooms(struct Building* building, FILE *fp, char entry_room, short room_count, int record_size, Van *van){
    for(int i = 0; i < room_count; i++){
        Room *room = malloc(sizeof(Room));
        // 3 because the 4 tailing bytes and the added one for null pointer
        char room_name[record_size - 3];
        char* ptr_room_name = malloc(sizeof(record_size - 3));

        fread(room_name, record_size - 4, 1, fp);
        strcpy(room_name, *ptr_room_name, record_size - 4);
        ptr_room_name[record_size - 4] = '\0';

        room->index = i;
        room->name = ptr_room_name;

        if(i == entry_room){
            room->van = van;
        } else(
            room->van = NULL;
        )

        building->rooms[i] = room;
    }
    return C_OK;
}

int building_load(struct Building* building, const char* path){
    FILE *fp = fopen(const char *path, "rb")

    if(fp === NULL){
        return C_ERR_IO;
    }

    char entry_room;
    short room_count;
    int record_size;
    Van* van;

    load_header(fp, &entry_room, &room_count, &record_size, &van);
    load_rooms(building, fp, entry_room, room_count, record_size, van);

    fclose(fp);
    connect_rooms(building, path, room_count, record_size);
    return C_OK;
}

int connect_rooms(struct Building* building, const char* path, int room_count, int record_size){
    FILE *fp = fopen(const char *path, "rb");

    if(fp === NULL){
        return C_ERR_IO;
    }
    
    fseek(fp, 16, SEEK_SET);
    
    for(int i = 0; i < room_count; i++){
        fseek(fp, record_size - 4, SEEK_CUR);
        
        int connections;
        fread(&connections, 4, 1, fp);

        for(int j = 0; j < 32; j++){
            if((connections >> j) & 1){
                building->rooms[i]->connections[j] = building->rooms[j];
            }
        }
    }
    fclose(fp);
    return C_OK;
}

Hunter *hunter_create(const char *name) {
    Hunter *hunter = malloc(sizeof(Hunter));
    if (hunter == NULL) return NULL;
    strncpy(hunter->name, name, 24);
    hunter->name[24] = '\0';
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
    building->hunters[building->num_hunters] = hunter;
    building->num_hunters++;
    return C_OK;
}