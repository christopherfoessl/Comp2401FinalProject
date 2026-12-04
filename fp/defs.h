#ifndef DEFS_H
#define DEFS_H

#include "common.h"
#include "tools.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>
#include <semaphore.h>
#define HUNTER_TURNS 200
#define GHOST_TURNS  200
#define GIVE_UP_SEARCHES 10 

/*
    Your definitions, structures and function declarations go in this file.

    test_bldg.c needs struct Building and the three declarations below, so keep
    them, with these names and parameters. Everything else is yours to design.
*/


typedef struct Room Room;
typedef struct Recorder Recorder;
typedef struct TrailNode TrailNode;



typedef struct Van {
	sem_t devices[EVIDENCE_TYPE_COUNT];
	EvidenceByte evidence;	
	pthread_mutex_t lock;	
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
	pthread_mutex_t lock;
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
	int searches;
} Hunter;

typedef struct Building {
    Room *rooms[32];
    int room_count;
    Room *entry;
    Van* van;
    Hunter **hunters;
    int num_hunters;
	int hunter_capacity;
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


// room methods

/**
 * @brief adds the ghost or a hunter to a room and records REC_ENTER
 *
 * Exactly one of ghost or hunter must be non-NULL.
 *
 * @param[in,out] room   the room being entered
 * @param[in,out] ghost  the ghost entering, or NULL
 * @param[in,out] hunter the hunter entering, or NULL
 * @param[in]     trail  true if a hunter is following its trail back (recorded as arg 1); ignored for the ghost
 *
 * @return C_OK if successful, or C_ERR_BAD_ARG if the arguments are invalid
 */
int  room_enter(Room *room, struct Ghost *ghost, struct Hunter *hunter, bool trail);

/**
 * @brief removes the ghost or a hunter from a room and records REC_LEAVE
 *
 * Exactly one of ghost or hunter must be non-NULL.
 *
 * @param[in,out] room   the room being left
 * @param[in,out] ghost  the ghost leaving, or NULL
 * @param[in,out] hunter the hunter leaving, or NULL
 *
 * @return C_OK if successful, or C_ERR_BAD_ARG if the arguments are invalid
 */
int  room_leave(Room *room, struct Ghost *ghost, struct Hunter *hunter);

/**
 * @brief adds one evidence type to a room and records REC_HAUNT
 *
 * @param[in,out] room     the room being haunted
 * @param[in,out] rec      the ghost's recorder
 * @param[in]     evidence the evidence bit to leave in the room
 *
 * @return C_OK if successful, or an error code if the arguments are invalid
 */
int  room_haunt(Room *room, struct Recorder *rec, EvidenceByte evidence);

/**
 * @brief uses a hunter's device on a room, recording REC_READ, and REC_FOUND
 *        if the room holds the evidence that device detects
 *
 * Evidence stays in the room after it is found.
 *
 * @param[in]     room   the room being searched
 * @param[in,out] rec    the hunter's recorder
 * @param[in]     device the device being used (an evidence bit)
 *
 * @return true if the room holds the evidence the device detects, otherwise false
 */
bool room_search(Room *room, Recorder *rec, enum EvidenceType device);

/**
 * @brief removes the ghost or a hunter from its room for the last time and records REC_EXIT
 *
 * Exactly one of ghost or hunter must be non-NULL. Used instead of room_leave().
 *
 * @param[in,out] room   the room being left
 * @param[in,out] ghost  the ghost exiting, or NULL
 * @param[in,out] hunter the hunter exiting, or NULL
 * @param[in]     reason the hunter's ExitReason; the ghost always records 0
 *
 * @return C_OK if successful, or C_ERR_BAD_ARG if the arguments are invalid
 */
int  room_exit(Room *room, struct Ghost *ghost, struct Hunter *hunter, int reason);

// crew methods

/**
 * @brief allocates a hunter with the given name and its starting state
 *
 * @param[in] name the hunter's name (at most 24 characters are kept)
 *
 * @return a pointer to the new hunter, or NULL if allocation fails
 */
Hunter *hunter_create(const char *name);

/**
 * @brief adds a hunter to the end of the building's growable hunter array,
 *        growing the array if it is full, and sets the hunter's id
 *
 * @param[in,out] building the building that owns the hunters
 * @param[in,out] hunter   the hunter to add
 *
 * @return C_OK if successful, or C_ERR_ALLOC if the array could not grow
 */
int     hunters_append(struct Building* building, struct Hunter* hunter);

/**
 * @brief loads every hunter from a .crew file, reading until the end of the file
 *
 * @param[in,out] building the building that will own the hunters
 * @param[in]     path     the path to the .crew file
 *
 * @return C_OK if successful, C_ERR_IO if the file can't be opened,
 *         or C_ERR_ALLOC if allocation fails
 */
int     load_hunters(struct Building* building, const char* path);

// van methods

/**
 * @brief gives a hunter a random device that the van still has, and records REC_CHECKOUT
 *
 * @param[in,out] hunter the hunter taking a device
 * @param[in,out] van    the van holding the devices
 *
 * @return true if the hunter took a device, or false if none were free
 */
bool van_take(Hunter* hunter, Van* van);

/**
 * @brief returns a hunter's device to the van, recording REC_RETURN first
 *
 * Does nothing if the hunter isn't holding a device.
 *
 * @param[in,out] hunter the hunter returning its device
 * @param[in,out] van    the van receiving the device
 */
void van_return(Hunter* hunter, Van* van);

/**
 * @brief reports a hunter's found evidence to the case board, recording REC_REPORT,
 *        and checks whether the board now identifies the ghost
 *
 * Also resets the hunter's heading_back flag and search count.
 *
 * @param[in,out] hunter the hunter at the van
 * @param[in,out] van    the van holding the case board
 *
 * @return true if the case board names a ghost, otherwise false
 */
bool van_report(Hunter* hunter, Van* van);

// hunter methods

/**
 * @brief places a hunter at the entry, opens its recorder, and records REC_INIT
 *
 * @param[in,out] hunter   the hunter to place
 * @param[in]     building the building containing the entry
 * @param[in]     max_fear the fear limit from --fear
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int   hunter_place(Hunter* hunter, Building* building, int max_fear);

/**
 * @brief executes one turn of a hunter's simulation: fear, leaving, the van,
 *        searching, and moving
 *
 * @param[in]     building the building containing the hunter
 * @param[in,out] hunter   the hunter taking its turn
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int   hunter_turn(Building* building, Hunter* hunter);

/**
 * @brief moves a hunter one room back along its trail, recording REC_ENTER with arg 1
 *
 * Does nothing if the trail is empty.
 *
 * @param[in,out] hunter the hunter following its trail back
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int   hunter_retrace(Hunter* hunter);

/**
 * @brief moves a hunter to a random connected room, pushing the room it leaves onto its trail
 *
 * Does nothing if the room has no connections.
 *
 * @param[in,out] hunter the hunter moving
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int   hunter_wander(Hunter* hunter);

/**
 * @brief uses a hunter's device on its room; on a find, remembers the evidence and
 *        starts heading back, otherwise counts the search and gives up after
 *        GIVE_UP_SEARCHES searches
 *
 * @param[in,out] hunter the hunter searching
 */
void  hunter_search(Hunter* hunter);

/**
 * @brief removes a hunter from the simulation: records REC_EXIT, closes its recorder,
 *        and clears its trail
 *
 * @param[in,out] hunter the hunter leaving
 * @param[in]     reason why it left
 *
 * @return C_OK if successful, or an error code if an error occurs
 */
int	hunter_leave(Hunter* hunter, enum ExitReason reason);

// trail methods

/**
 * @brief pushes a room onto the top of a hunter's trail
 *
 * @param[in,out] hunter the hunter whose trail grows
 * @param[in]     room   the room to remember
 *
 * @return C_OK if successful, or C_ERR_ALLOC if allocation fails
 */
int push_trail(Hunter* hunter, Room* room);

/**
 * @brief returns the room on top of a hunter's trail without removing it
 *
 * @param[in] hunter the hunter whose trail is read
 *
 * @return the most recent room on the trail, or NULL if the trail is empty
 */
Room* peek_trail(Hunter* hunter);

/**
 * @brief removes and frees the top node of a hunter's trail
 *
 * Does nothing if the trail is empty.
 *
 * @param[in,out] hunter the hunter whose trail shrinks
 */
void  pop_trail(Hunter* hunter);

/**
 * @brief removes and frees every node on a hunter's trail
 *
 * @param[in,out] hunter the hunter whose trail is cleared
 */
void  clear_trail(Hunter* hunter);


bool any_hunter_active(Building* building);

#endif

