/* levels.c - the maps. Edit freely, then run tools/check_levels.py.
 *
 *   walls: # stone  B brick (burnt orange)  G marble  T tech      D door  X exit switch
 *   floor: .  P player 1 start  Q player 2 start  S deathmatch spawn
 *   things: i imp  d demon  b barrel  h health  a ammo
 *
 * Angles: 0 = east, 1024 = south, 2048 = west, 3072 = north.
 */
#include "game_internal.h"

static const char *const L1_MAIN_MALL[] = {
  "########################",
  "#......#.......#.......#",
  "#..P...#..i....#...h...#",
  "#......D.......D.......#",
  "#..a...#...b...#...i...#",
  "#......#.......#.......#",
  "###D####BBBDBBBB###D####",
  "#......B.......B.......#",
  "#..i...B...i...B...a...#",
  "#......D.......D.......#",
  "#...b..B...h...B...i...#",
  "#......B.......B.......#",
  "########BBBDBBBB########",
  "#.i......b..........i..#",
  "#....GG.....h.....GG...#",
  "#....GG..a........GG.h.#",
  "#..........d...........#",
  "####################X###",
};

static const char *const L2_TOWER_LOBBY[] = {
  "#####TTTTTTTTTTTTTT#######",
  "#..a.T............T......#",
  "#.P..D...i........T...d..#",
  "#....T......b.....D......#",
  "##D##T........i...T......#",
  "#....T............T.i..h.#",
  "#....TTTTTTDTTTTTTT......#",
  "#.i..T............BBBDBBBB",
  "#....T.....i......B......B",
  "#b...D..TT....TT..B..i...B",
  "#....T..TT....TT..D......B",
  "#..h.T......d...i.B....d.B",
  "#....T.a..........Bb.....B",
  "GGDGGGGGGGGDGGGGGGGGGGDGGG",
  "G........a.......b.......G",
  "G....GG.....GG.....GG.d..G",
  "G...i..........i.........G",
  "G.........i.............hG",
  "GGGGGGGGGGGGGGGGGGGGGGXGGG",
};

static const char *const L3_OBSERVATION_DECK[] = {
  "#########################TTT",
  "#P..a..##################T.T",
  "#.BBBBBBBBBBBBBBBBBBBBBBBT.T",
  "#.#......................TiT",
  "#hD...i.....i.....i....b.T.T",
  "#.B...........a..........T.T",
  "##B..GG..............GG..D.T",
  "##B......BBBBBBBBBB......T.T",
  "##B......BGGGGGGXGB......T.T",
  "##B.i....BG......GB...i..TaT",
  "##B...d..BG.i....GB......T.T",
  "##B......BG....d.GB..b...T.T",
  "##B.b....BG......GB....d.TdT",
  "##B......BGGGDGGGGB......T.T",
  "##B......BBBB.BBBBB......D.T",
  "##B..GG..............GG..T.T",
  "##B...........i..........TiT",
  "##B.a...i...h......d...b.T.T",
  "##B......................T.T",
  "TTTTTTTDTTTTTTTTTTTTDTTTTT.T",
  "T..a......i......i......h..T",
  "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
};

static const char *const DM_ARENA_ROWS[] = {
  "BBBBBBBBBBBBBBBBBBBBBB",
  "B.........a..........B",
  "B.P...b............S.B",
  "B....................B",
  "B...TT....S.....TT...B",
  "B...TT..........TT..hB",
  "B....................B",
  "B........G..G........B",
  "B##....b.GhGG......##B",
  "B##......GGaG.b....##B",
  "B........G..G........B",
  "B....................B",
  "Bh..TT..........TT...B",
  "B...TT.....S....TT...B",
  "B....................B",
  "B.S............b...Q.B",
  "B..........a.........B",
  "BBBBBBBBBBBBBBBBBBBBBB",
};

const Level LEVELS[] = {
  { "MAIN MALL", 24, 18, 0, 0, L1_MAIN_MALL },
  { "TOWER LOBBY", 26, 19, 0, 0, L2_TOWER_LOBBY },
  { "OBSERVATION DECK", 28, 22, 1024, 0, L3_OBSERVATION_DECK },
};
const uint8_t NUM_LEVELS = sizeof(LEVELS) / sizeof(LEVELS[0]);

const Level DM_ARENA = { "ARENA", 22, 18, 0, 2048, DM_ARENA_ROWS };
