// Kinds of things that a level gives to the player or takes from him. File name: ours.
#ifndef GAME_GIVE_TYPES_H
#define GAME_GIVE_TYPES_H

// What player_give_e gives and player_take_e takes. Constants and no enumeration: the lists of the two classes that hold the numbers as pointers are
// filled at run time (0xb10d0, 0xb1830). Names ours, after the texts of the lists.
static const int GIVE_HEALTH = 1;
static const int GIVE_AMMO = 2;
static const int GIVE_WEAPON = 3;
static const int GIVE_BERSERK = 4;
static const int GIVE_BOMB = 5;
static const int GIVE_NUKE = 6;
static const int GIVE_KEY = 7;
static const int GIVE_FORCEFIELD = 8;
static const int GIVE_JETPACK = 9;
static const int GIVE_POWERUP = 10;

#endif
