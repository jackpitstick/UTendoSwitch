/* art.c - palette, 5x7 font and 16x16 pixel-art sprites.
 *
 * Sprites are plain text so you can edit them in any editor: one character per pixel,
 * '.' is transparent, every other letter is a palette colour (see PAL below).
 * Run tools/preview_art.py to see them as an image after editing.
 */
#include "game_internal.h"

/* ---------------------------------------------------------------- palette */
#define P(ch) [(ch) - 'A']
static const uint16_t PAL['z' - 'A' + 1] = {
  P('k') = 0x0841,  /* black        */
  P('w') = 0xFFFF,  /* white        */
  P('W') = 0xC618,  /* light grey   */
  P('G') = 0x8410,  /* grey         */
  P('g') = 0x4208,  /* dark grey    */
  P('n') = 0x8A84,  /* imp brown    */
  P('N') = 0x5982,  /* dark brown   */
  P('y') = 0xFF08,  /* yellow       */
  P('r') = 0xE104,  /* red          */
  P('R') = 0x8082,  /* dark red     */
  P('o') = 0xBAA0,  /* burnt orange */
  P('O') = 0x8200,  /* dark orange  */
  P('u') = 0x339C,  /* blue         */
  P('U') = 0x19D0,  /* dark blue    */
  P('p') = 0xF474,  /* pink         */
  P('P') = 0xB28C,  /* dark pink    */
  P('e') = 0x4608,  /* green        */
  P('E') = 0x2304,  /* dark green   */
  P('s') = 0xE50E,  /* skin         */
  P('S') = 0xA38A,  /* skin shadow  */
  P('b') = 0x8AC5,  /* wood         */
  P('B') = 0xB3C8,  /* light wood   */
  P('f') = 0xFC00,  /* fire orange  */
  P('F') = 0xFF94,  /* fire yellow  */
};
#undef P

uint16_t pal_color(char c, uint8_t recolor) {
  if (recolor == 1) {                      /* player 2 wears blue */
    if (c == 'o') c = 'u';
    else if (c == 'O') c = 'U';
  }
  uint16_t col = (c >= 'A' && c <= 'z') ? PAL[c - 'A'] : 0xF81F;
  if (col == 0) col = 0xF81F;              /* magenta = unknown letter, easy to spot */
  if (recolor == 2) col = (uint16_t)(((col >> 1) & 0x7BEF) + 0x7BEF);   /* pain: halfway to white */
  return col;
}

/* ---------------------------------------------------------------- sprites */
/* Monsters and items stand on the floor: their bottom row touches the ground. */

static const SpriteRows IMP_A = {
  "...w........w...",
  "...nN......Nn...",
  "....nnNNNNnn....",
  "....NnnnnnnN....",
  "....nyyNNyyn....",
  "....nnnRRnnn....",
  ".....nrwwrn.....",
  "..w.NnnnnnnN.w..",
  "..nNnnNnnNnnNn..",
  ".nn..nnnnnn..nn.",
  ".w...nNnnNn...w.",
  ".....nnnnnn.....",
  ".....nnN.nnn....",
  "....nnn...nn....",
  "...nnN....nnn...",
  "...NNN....NNN...",
};

static const SpriteRows IMP_B = {
  "...w........w...",
  "...nN......Nn...",
  "....nnNNNNnn....",
  "....NnnnnnnN....",
  "....nyyNNyyn....",
  "....nnnRRnnn....",
  ".....nrwwrn.....",
  ".w..NnnnnnnN..w.",
  ".nnNnnNnnNnnNnn.",
  "..n..nnnnnn..n..",
  "..w..nNnnNn..w..",
  ".....nnnnnn.....",
  "......nnNnn.....",
  ".....nnn.nnn....",
  "....nnN...nnn...",
  "....NNN...NNN...",
};

static const SpriteRows IMP_ATK = {
  "..fFf......fFf..",
  "..nfn.w..w.nfn..",
  "..nn..nNNn..nn..",
  "...nn.nnnn.nn...",
  "....nyyNNyyn....",
  "....nnnRRnnn....",
  ".....nRRRRn.....",
  "....NnnnnnnN....",
  "....nnNnnNnn....",
  ".....nnnnnn.....",
  ".....nNnnNn.....",
  ".....nnnnnn.....",
  ".....nnN.nnn....",
  "....nnn...nn....",
  "...nnN....nnn...",
  "...NNN....NNN...",
};

static const SpriteRows IMP_DEAD = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "......w...w.....",
  "....nnNnnnNn....",
  "...RnnyRnnnnR...",
  "..rnnNnnRNnnnr..",
  ".rRNnnnNnnnNnRr.",
  "rrRRNNNNNNNNRRrr",
};

static const SpriteRows DEMON_A = {
  "................",
  "................",
  "................",
  "....PppppppP....",
  "...PppppppppP...",
  "..PpyyPppPyypP..",
  "..pppppppppppp..",
  "..pRRRRRRRRRRp..",
  "..pwRwRwwRwRwp..",
  "..PRRRRRRRRRRP..",
  "..PwRwRwwRwRwP..",
  "..ppppppppppPP..",
  ".PpPppppppppPpP.",
  ".pp.pPp..pPp.pp.",
  ".pp.pp....pp.pp.",
  "PPP.PP....PP.PPP",
};

static const SpriteRows DEMON_B = {
  "................",
  "................",
  "................",
  "....PppppppP....",
  "...PppppppppP...",
  "..PpyyPppPyypP..",
  "..pppppppppppp..",
  "..pRRRRRRRRRRp..",
  "..pwRwRwwRwRwp..",
  "..PRRRRRRRRRRP..",
  "..PwRwRwwRwRwP..",
  "..ppppppppppPP..",
  ".PpPppppppppPpP.",
  "..ppPp....pPpp..",
  "..pp.pp..pp.pp..",
  "..PPP.PP.PP.PPP.",
};

static const SpriteRows DEMON_ATK = {
  "................",
  "................",
  "....PppppppP....",
  "...PpyyPPyypP...",
  "..PppppppppppP..",
  "..pRRRRRRRRRRp..",
  "..pwRwRwwRwRwp..",
  "..pRRRRRRRRRRp..",
  "..pRRRRRRRRRRp..",
  "..pRRRRRRRRRRp..",
  "..PwRwRwwRwRwP..",
  "..ppppppppppPP..",
  ".PpPppppppppPpP.",
  ".pp.pPp..pPp.pp.",
  ".pp.pp....pp.pp.",
  "PPP.PP....PP.PPP",
};

static const SpriteRows DEMON_DEAD = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  ".....PpppP......",
  "...PpRwRwRpP....",
  "..rPpRRRRRppPr..",
  ".rRPppPppPPppRr.",
  "rrRRPPPPPPPPRRrr",
};

static const SpriteRows FIREBALL = {
  "................",
  "................",
  "................",
  "......rffr......",
  ".....rfFFfr.....",
  "....rfFwwFfr....",
  "...rfFwwwwFfr...",
  "...ffwwwwwwff...",
  "...ffwwwwwwff...",
  "...rfFwwwwFfr...",
  "....rfFwwFfr....",
  ".....rfFFfr.....",
  "......rffr......",
  "................",
  "................",
  "................",
};

static const SpriteRows EXPLODE = {
  "......r..r......",
  "...r..fr.f..r...",
  "....rffffffr....",
  "..rfffFFFFfffr..",
  "...fFFFFFFFFf...",
  ".rfFFFwwwwFFFfr.",
  "..fFFwwwwwwFFf..",
  "rffFFwwwwwwFFffr",
  "..fFFwwwwwwFFf..",
  ".rfFFFwwwwFFFfr.",
  "...fFFFFFFFFf...",
  "..rfffFFFFfffr..",
  "....rffffffr....",
  "...r..fr.f..r...",
  "......r..r......",
  "................",
};

static const SpriteRows BARREL = {
  "................",
  "................",
  "................",
  "....gggggggg....",
  "...geeeeeeeeg...",
  "...gEeeeeeeEg...",
  "...gggggggggg...",
  "...gEEeEEEeEg...",
  "...gEEeEEEeEg...",
  "...gEEeEEEeEg...",
  "...gggggggggg...",
  "...gEEeEEEeEg...",
  "...gEEeEEEeEg...",
  "...gEEeEEEeEg...",
  "...gggggggggg...",
  "....gggggggg....",
};

static const SpriteRows HEALTH = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "..wwwwwwwwwwww..",
  "..wWWWWrrWWWWw..",
  "..wWWWWrrWWWWw..",
  "..wWWrrrrrrWWw..",
  "..wWWrrrrrrWWw..",
  "..wWWWWrrWWWWw..",
  "..wWWWWrrWWWWw..",
  "..wWWWWWWWWWWw..",
  "..GGGGGGGGGGGG..",
  "..gggggggggggg..",
};

static const SpriteRows AMMO = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "...y.y.y.y.y....",
  "...r.r.r.r.r....",
  "..RRRRRRRRRRRR..",
  "..RrrrrrrrrrrR..",
  "..RrwwwwwwwwrR..",
  "..RrwrrwwrrwrR..",
  "..RrwwwwwwwwrR..",
  "..RrrrrrrrrrrR..",
  "..RRRRRRRRRRRR..",
  "..kkkkkkkkkkkk..",
};

static const SpriteRows MARINE_A = {
  "......OOOO......",
  ".....OooooO.....",
  ".....OkkkkO.....",
  ".....OsssSO.....",
  "......OSSO......",
  "...OoooOOoooO...",
  "..OooooooooooO..",
  "..oo.OooooO.oo..",
  "..ss.oooooo.ss..",
  "..gGGGGGGGGGgg..",
  ".....OooooO.....",
  ".....oo..oo.....",
  ".....oo..oo.....",
  ".....OO..OO.....",
  ".....gg..gg.....",
  "....kkk..kkk....",
};

static const SpriteRows MARINE_B = {
  "......OOOO......",
  ".....OooooO.....",
  ".....OkkkkO.....",
  ".....OsssSO.....",
  "......OSSO......",
  "...OoooOOoooO...",
  "..OooooooooooO..",
  "..oo.OooooO.oo..",
  "..ss.oooooo.ss..",
  "..gGGGGGGGGGgg..",
  ".....OooooO.....",
  "....oo....oo....",
  "....oo....oo....",
  "...OO......OO...",
  "...gg......gg...",
  "..kkk......kkk..",
};

static const SpriteRows MARINE_DEAD = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "......OOOO......",
  "...rOokkkkoOr...",
  "..rRooooooooRr..",
  ".rRgGGGGGGGgRRr.",
  "rrRRoOOOOOOoRRrr",
};

/* first-person shotgun, seen from behind; drawn scaled up at the bottom of the view */
static const SpriteRows GUN = {
  ".......kk.......",
  "......kGWk......",
  "......kGWk......",
  "......kGWk......",
  "......kGWk......",
  "......kgGk......",
  ".....kbBBbk.....",
  "....SkbBBbk.....",
  "...SsSbBBbk.....",
  "..SssSbBBbk.....",
  "..SsssbbbbkkS...",
  "...SsskggkSssS..",
  "....kkkggksssSS.",
  ".......kgksssssS",
  ".......kgkSssssS",
  "......kkkkSSSSS.",
};

static const SpriteRows FLASH = {
  "................",
  "................",
  "................",
  "................",
  "................",
  "................",
  "......F..F......",
  "...F..fFFf..F...",
  "....fFFwwFFf....",
  "..FfFwwwwwwFfF..",
  "...fFwwwwwwFf...",
  "....fFFwwFFf....",
  "...F.fFwwFf.F...",
  "......fFFf......",
  ".......ff.......",
  "................",
};

const SpriteRows *const SPRITES[SPR_COUNT] = {
  [SPR_IMP_A] = &IMP_A,       [SPR_IMP_B] = &IMP_B,       [SPR_IMP_ATK] = &IMP_ATK,
  [SPR_IMP_DEAD] = &IMP_DEAD, [SPR_DEMON_A] = &DEMON_A,   [SPR_DEMON_B] = &DEMON_B,
  [SPR_DEMON_ATK] = &DEMON_ATK, [SPR_DEMON_DEAD] = &DEMON_DEAD,
  [SPR_FIREBALL] = &FIREBALL, [SPR_EXPLODE] = &EXPLODE,   [SPR_BARREL] = &BARREL,
  [SPR_HEALTH] = &HEALTH,     [SPR_AMMO] = &AMMO,
  [SPR_MARINE_A] = &MARINE_A, [SPR_MARINE_B] = &MARINE_B, [SPR_MARINE_DEAD] = &MARINE_DEAD,
  [SPR_GUN] = &GUN,           [SPR_FLASH] = &FLASH,
};
