// opening_title.h  -  HANABI : opening title scene (torii gate + lantern street)
#ifndef OPENING_TITLE_H
#define OPENING_TITLE_H

const float OPENING_TITLE_DURATION = 6.0f;   // seconds the title is shown

void resetOpeningTitle();            // call when the title scene starts
void updateOpeningTitle(float dt);   // call every frame while the title is shown
void drawOpeningTitle();             // 1280 x 720 coordinates (same as the festival)

#endif