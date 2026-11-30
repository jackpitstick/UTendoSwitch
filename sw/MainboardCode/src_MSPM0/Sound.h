typedef struct{
    const uint8_t *notes;
    uint16_t len;
    uint16_t idx;
    uint32_t phase;
    uint32_t step;
    uint8_t enable;
} sound;

sound sounds[3];

void Sound_Init(void);

