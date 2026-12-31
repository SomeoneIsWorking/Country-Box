// Country-Box: another second Kong in Returns HD 1.1.0. For the game he is Dixie; dkcr_second_kong.c keeps the choice between them
// and shows it in the menus, dkcr_dixie.h puts a body in place of hers, dkcr_cranky_model.c and dkcr_funky_model.c are the bodies
// with each one's moves.
#pragma once
#include <stdint.h>

#include "dkcr_dixie.h"

enum { KONG_DIDDY = 2, KONG_DIXIE = 6, KONG_CRANKY = 7 };   // ECharacterType
typedef enum { DIXIE_HERSELF, CRANKY, FUNKY, SECOND_KONGS } SecondKong;

SecondKong second_kong(void);   // DIXIE_HERSELF while the second Kong is Diddy too

// Where the KONGPlayer's second Kong keeps its ECharacterType: the player's own, or that of the Kong it carries. 0: none is Dixie.
uint64_t second_kong_with(Cpu *c, uint64_t player, int *himself);

void cranky_init(uint64_t main_base);
void cranky_meet(Cpu *c, uint64_t body);   // a model of a new scene
void cranky_frame(Cpu *c);
const KongBody *cranky_body(void);         // NULL: he is not chosen, or his shop was not seen yet

void funky_init(uint64_t main_base);
int funky_ready(void);                     // his data was read from Tropical Freeze
void funky_frame(Cpu *c);
const KongBody *funky_body(void);
uint64_t funky_face(Cpu *c);               // a Sprite
