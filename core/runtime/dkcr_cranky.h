// Country-Box: Cranky Kong as the second Kong of Returns HD 1.1.0. For the game he is Dixie; dkcr_cranky.c keeps the choice
// between the two and shows it in the menus, dkcr_cranky_model.c puts his model in place of hers and gives him the pogo cane.
#pragma once
#include <stdint.h>

enum { KONG_DIDDY = 2, KONG_DIXIE = 6, KONG_CRANKY = 7 };   // ECharacterType

int cranky_chosen(void);   // the second Kong is Cranky
void cranky_model_init(uint64_t main_base);
