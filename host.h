#ifndef HOST_H
#define HOST_H

#include "raylib.h"

typedef enum {
    HOST_IDLE,
    HOST_HAPPY,
    HOST_WORRIED,
    HOST_VICTORY
} HostMood;

typedef struct {
    HostMood mood;
    char currentComment[96];
    float commentDisplayTimer;
    Vector2 position;
    float slideInY;
} HostActor;

void init_host(HostActor *host, float x, float y);
void update_host(HostActor *host, float dt);
void draw_host(const HostActor *host);
void set_host_reaction(HostActor *host, HostMood mood, const char *comment);

#endif
