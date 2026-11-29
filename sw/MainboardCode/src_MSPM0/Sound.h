typedef struct{
    uint16_t *noteTable;
    uint16_t currPos;
    
    uint8_t enable;

} sound;

void Sound1_Select(uint16_t soundIndexSelect);
void Sound2_Select(uint16_t soundIndexSelect);
void Sound3_Select(uint16_t soundIndexSelect);
void Sound1_Enable();
void Sound2_Enable();
void Sound3_Enable();
void Sound1_Disable();
void Sound2_Disable();
void Sound3_Disable();