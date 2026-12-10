#ifndef HOST_H
#define HOST_H

#include "raylib.h"

/* HOST MOOD */
typedef enum {
    HOST_IDLE,
    HOST_HAPPY,
    HOST_WORRIED,
    HOST_VICTORY
} HostMood;

/* HOST STRUCTURE */
typedef struct {
    HostMood mood;
    char current_comment[96];
    float comment_display_timer;
    Vector2 position;
    float slide_in_y;
} HostActor;

/* HOST FUNCTIONS */
void init_host(HostActor *host, float x, float y);
void update_host(HostActor *host, float dt);
void draw_host(const HostActor *host);

void set_host_reaction(
    HostActor *host,
    HostMood mood,
    const char *comment
);

#endif
