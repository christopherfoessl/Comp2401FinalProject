#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define HUNTER_TURNS 200
#define GHOST_TURNS  200

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/


typedef struct Room Room;
typedef struct Recorder Recorder;
typedef struct TrailNode TrailNode;



typedef struct Van {
	int devices[EVIDENCE_TYPE_COUNT];
	EvidenceByte evidence;		
} Van;

struct Room {
	char *name;
	int index;
	Room *connections[32];
	int num_connections;
	Van *van;

	bool ghost_present;
	int hunter_count;

	EvidenceByte evidence;
};
typedef struct TrailNode {
	Room *room;
	TrailNode *next;
} TrailNode;

typedef struct Trail {
	TrailNode* head;
} Trail;

typedef struct Hunter {
	char name[25];	
	struct Recorder recorder;
	Room *room;
	enum EvidenceType device;
	enum EvidenceType found;
	int fear;
	int fear_max;
	int id;
	int turn_count;
	Trail* trail;
	bool heading_back;
	
} Hunter;

typedef struct Building {
    Room *rooms[32];
    int room_count;
    int hunter_capacity;
    Room *entry;
    Van* van;
    Hunter **hunters;
    int num_hunters;

	pthread_mutex_t occupancy_lock;
	bool occupancy_lock_initialized;
    
} Building;


typedef struct Ghost {
	unsigned char turn_count;
	struct Recorder recorder;
	Room* room;
	enum GhostType type;
} Ghost;

// building methods
int  building_load(struct Building* building, const char* path);
void building_print(const struct Building* building);
void building_cleanup(struct Building* building);

// ghost methods

/**
 * initializes and places the ghost in the building
 *
 * @param[out] ghost   the ghost to initialize
 * @param[in]  building the building containing the rooms
 * @return C_OK on success, or an error code on failure
 */
int ghost_place(Ghost *ghost, Building *building);

/**
 * @brief moves the ghost to a randomly selected connected room, if
 *        there are no hunters in its current room
 *
 * @param[in,out] ghost   pointer to the ghost being moved.
 * @param[in,out] building Pointer to the building containing the ghost and rooms.
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int ghost_move(Ghost *ghost, Building *building);

/**
 * @brief leaves one of the ghosts evidence types in its current room
 *
 * @param[in,out] ghost pointer to the ghost leaving evidence
 *
 * @return C_OK if successful, or an error code if an error occurs.
 */
int ghost_haunt(Ghost *ghost, Building *building);


/**
 * @brief executes one turn of the ghost's simulation
 *
 * @param[in,out] ghost Pointer to the ghost
 * @param[in,out] building pointer to the building
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int ghost_turn(Ghost *ghost, Building *building);


int  room_enter(Room *room, struct Ghost *ghost, struct Hunter *hunter, bool trail);
int  room_leave(Room *room, struct Ghost *ghost, struct Hunter *hunter);
int  room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence);
bool room_search(Room *room, Recorder *rec, enum EvidenceType device);
int  room_exit(Room *room, struct Ghost *ghost, struct Hunter *hunter, int reason);
Hunter *hunter_create(const char *name);
int     hunters_append(struct Building* building, struct Hunter* hunter);
int     load_hunters(struct Building* building, const char* path);
bool van_take(Hunter* hunter, Van* van);
void van_return(Hunter* hunter, Van* van);
bool van_report(Hunter* hunter, Van* van);

// hunter methods
int   hunter_place(Hunter* hunter, Building* building, int max_fear);
int   hunter_turn(Building* building, Hunter* hunter);
int   hunter_retrace(Hunter* hunter);
int   hunter_wander(Hunter* hunter);
void  hunter_search(Hunter* hunter);
int   hunter_leave(Hunter* hunter, enum ExitReason reason);

// trail methods
int   push_trail(Hunter* hunter, Room* room);
Room* peek_trail(Hunter* hunter);
void  pop_trail(Hunter* hunter);
void  clear_trail(Hunter* hunter);
#endif

