#ifndef SOUND_H
#define SOUND_H

void sound_init(void);
void sound_update(void);   /* call once per frame: steps note sequences */
void sfx_jump(void);
void sfx_milestone(void);
void sfx_death(void);
void sfx_title(void);

#endif
