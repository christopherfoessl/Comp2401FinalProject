#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include "building.c"

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/

typedef struct Room Room;

typedef struct CaseBoard {
	bool emf;
	bool radio;
	bool temperature;
	bool fingerprints;
	bool writing;
} CaseBoard;

typedef struct Van {
	int emf_devices;
	int radio_devices;
	int temperature_devices;
	int fingerprints_devices;
	int writing_devices;

	CaseBoard case_board;
				
} Van;

struct Room {
	char *name;
	int index;
	Room *connections[32];
	int num_connections;
	Van *van;
		
};

typedef struct Hunter {
	char *name;	
} Hunter;




typedef struct Building {
    Room *rooms[32];
    int num_rooms;
    int hunter_capacity;
    Room *entry;
    Van van;
    Hunter *hunters;
    int num_hunters;
    
} Building;

typedef struct Recorder {
		
} Recorder;


typedef struct Ghost {
	int type;
	unsigned char turn_count;
	
		
} Ghost;

// building methods
int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);





#endif
