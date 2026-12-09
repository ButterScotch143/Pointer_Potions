#include "host.h"
#include <string.h>

static Texture2D hostTextures[4];
static bool texturesLoaded = false;

static const char *texturePaths[4] = {
    "DrawnAssets/wizardMood/wizard_idle.png",
    "DrawnAssets/wizardMood/wizard_happy.png",
    "DrawnAssets/wizardMood/wizard_worried.png",
    "DrawnAssets/wizardMood/wizard_happy.png"
};

void init_host(HostActor *host, float x, float y) {
    if (!texturesLoaded) {
        for (int i = 0; i < 4; i++) {
            hostTextures[i] = LoadTexture(texturePaths[i]);
        }
        texturesLoaded = true;
    }

    host->mood = HOST_IDLE;
    host->position = (Vector2){x, y};
    host->slideInY = 100.0f;
    host->commentDisplayTimer = 0.0f;
    host->currentComment[0] = '\0';
}

void update_host(HostActor *host, float dt) {
    if (host->slideInY > 0.0f) {
        host->slideInY -= dt * 300.0f;
        if (host->slideInY < 0.0f) host->slideInY = 0.0f;
    }

    if (host->commentDisplayTimer > 0.0f) {
        host->commentDisplayTimer -= dt;
        if (host->commentDisplayTimer <= 0.0f) {
            host->mood = HOST_IDLE;
            host->currentComment[0] = '\0';
        }
    }
}

void draw_host(const HostActor *host) {
    if (!texturesLoaded) return;

    float drawX = host->position.x;
    float drawY = host->position.y + host->slideInY;

    Texture2D tex = hostTextures[host->mood];

    if (tex.id > 0) {
        DrawTexture(tex, (int)drawX, (int)drawY, WHITE);
    } else {
        Color badgeColor = (host->mood == HOST_WORRIED) ? (Color){235, 76, 91, 255}
                         : (host->mood == HOST_HAPPY)   ? (Color){80, 200, 120, 255}
                         :                                (Color){239, 190, 91, 255};

        DrawCircle((int)drawX + 60, (int)drawY + 70, 46, badgeColor);
        DrawCircleLines((int)drawX + 60, (int)drawY + 70, 46, WHITE);
        DrawText("WIZARD", (int)drawX + 26, (int)drawY + 62, 16, (Color){18, 16, 35, 255});
    }

    // Speech bubble drawn above the host, in front of all UI panels
    if (host->commentDisplayTimer > 0.0f && strlen(host->currentComment) > 0) {
        int fontSize = 18;
        int textW = MeasureText(host->currentComment, fontSize);
        float boxW = (float)textW + 28.0f;
        float boxH = 42.0f;

        float bubbleX = drawX + 12.0f;
        float bubbleY = drawY - 32.0f;

        // Keep bubble inside the 1280px screen width
        if (bubbleX + boxW > 1260.0f) {
            bubbleX = 1260.0f - boxW;
        }

        Rectangle bubbleRect = { bubbleX, bubbleY, boxW, boxH };
        DrawRectangleRounded(bubbleRect, 0.3f, 10, (Color){28, 22, 48, 245});
        DrawRectangleRoundedLines(bubbleRect, 0.3f, 10, (Color){239, 190, 91, 255});
        DrawText(host->currentComment, (int)bubbleX + 14, (int)bubbleY + 12, fontSize, WHITE);
    }
}

void set_host_reaction(HostActor *host, HostMood mood, const char *comment) {
    host->mood = mood;
    strncpy(host->currentComment, comment, sizeof(host->currentComment) - 1);
    host->currentComment[sizeof(host->currentComment) - 1] = '\0';
    host->commentDisplayTimer = 3.5f;
}
