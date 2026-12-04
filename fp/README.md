# Final Project: Simulating the Hunt

Samuel Crighton 101374743

Partner Collaborator: Christopher Foessl 101372999

We worked on alot of code simultaneously scheduiling calls creating and merging branches in git as needed, however we did work on specific main parts of the assignemnt, for building.c I (samuel) worked on building_load, load_header, load_rooms, connect_rooms, hunter_create, hunter_append, load_hunters, chris worked on the building_cleanup and building_print and def.h. in room.c I (samuel) wrote all methods in that file. in ghost.c chris completed the file. In van.c I (samuel) wrote all methods same with hunter.c. For part b of the assignment me and chris worked on all files together merging conflicts updating function paramaters to fit threading adding mutexes, semaphores, etc where needed, I brought everything together in main.


of partner they are. For a group submission, say what each of you worked on. Write "None" if you
worked alone.

This program loads a building from a file then hunters from a crew, each building stores, hunters and a ghost
then the simulation runs placing all the hunters at the entry point, ghost at a random room, the simulation starts and each turn the hunter checks if theyre at the van if so then they try and dump evidence found if not then they get a new device, the ghost travels around and leaves evidence each hunters goal each turn is to search the room find evidence if not then they move rooms. if they hit a limiter like fear max then they exit after 10 turns the hunters turn back and give up.

## Building

From the project folder:

   make            # builds ./hunt
   make test_bldg  # builds the building loader test
   make tester     # builds the recording checker
   make clean      # removes object files, executables, and recordings

## Run the simulation

    ./hunt <building.bldg> <crew.crew> [--threaded] [--seed N] [--tick USEC] [--fear N] [--watch]

## Design

We decided to make a room file in room.c in order to make threading easier, that way we can just pass the args and then mutex on each call the room struct since room is accessed by many different entities

We decided to split many of the hunters methods into small helper methods as it made it easier to structure each turn as it w/o it becomes a large if else tree that gets complicated quick

We decided to let there also be a van file in order for threading to be easier as we can call semaphore on each add or remove to van devices and also it lets the code be clean quality as it becomes less coupled reducing duplicated code and the van structs functions are all in the same file.

There is alot of examples of this split functions as it reduces coupling by alot and makes threading easier

## Questions

1. About how long did the project take you (in hours)?
   20 hours around 
2. What did you find most difficult, frustrating, or confusing?
   Learning the project structure, this made building_load the hardest method to   create by far, everything else was not too difficult, its just designing together and coordinating in the beginning was difficult
3. What did you find most interesting?
   Multithreading, applying the changes did not take that long as we had planned for the design before hand understanding where to put the Mutexes and Semephores was genuinely interesting and running the program sequentially afterwards was a good feeling

## Design Questions

Pick at least three of the open questions from the specification, or of your own. For each one, copy the
question, then answer it in a few sentences: what you chose, and why.

1. Which device does a hunter take, and what does it do when the one it wants isn’t free? 
The hunter will never want a specific device it gets it by random from whatever is avalible by using a modulus operator on a random index within devices this garentees that the hunter will get some sort of device however it may be the same one which is not necessarily against the project spec and it allows the hunters to always get some sort of device unless there is none avalible.
2. How large is the turn budget? 
The turn budget is 200 for both ghost and hunters but will typically end before that due to fear and ghost being solved this allows the simulation to usually finish without running to Dawn and allows a clean exit or either a win or loss for the hunters or ghost
3. When does a hunter give up searching and head back to the van?: Either after they've found enough evidence, ran out of turns, or reached the fear threshold

## Bonus Tasks



## Credits

We used Claude AI and ChatGPT in order to understand specific concepts without taking direct examples from the assignment, how threading works in a different system, what the syntax looks like as a reminder (so we didnt have to go to the slides each time) ex: "what arguments does fopen take", "what are the different functions for mutexing and what does each do" etc. Both models were directly told not to share any code that links to anything within the assignment to avoid any plagirisim or to infulence design decisions. All code is written by hand.

## Certification

I/we did not use AI to generate any of the code for this project, and did not give any part of the
specification or provided code to an AI system or post it online (yes/no): no
