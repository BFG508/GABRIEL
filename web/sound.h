// The sound of the page.
#ifndef WEB_SOUND_H
#define WEB_SOUND_H

// Mixes what will be heard next. A page has no second thread for the sound, so
// the game calls this in each image and between the pieces of a loading.
void FeedSound(void);

#endif
