
#include "host.h"
#include <string.h>
#include <stdbool.h>

#define HOST_TEXTURE_COUNT 4

#define HOST_X 65.0f
#define HOST_Y 260.0f
#define HOST_SIZE 150.0f

static Texture2D host_textures[HOST_TEXTURE_COUNT];
static bool textures_loaded = false;

static const char *texture_paths[HOST_TEXTURE_COUNT] = {
    "DrawnAssets/wizardMood/wizard_idle.png",
    "DrawnAssets/wizardMood/wizard_happy.png",
    "DrawnAssets/wizardMood/wizard_worried.png",
    "DrawnAssets/wizardMood/wizard_happy.png"
};

void init_host(HostActor *host, float x, float y)
{
    (void)x;
    (void)y;

    if (!textures_loaded)
    {
        for (int i = 0; i < HOST_TEXTURE_COUNT; i++)
        {
            host_textures[i] = LoadTexture(texture_paths[i]);

            if (host_textures[i].id > 0)
            {
                SetTextureFilter(
                    host_textures[i],
                    TEXTURE_FILTER_BILINEAR
                );
            }
        }

        textures_loaded = true;
    }

    host->mood = HOST_IDLE;

    /* Fixed position on the left side. */
    host->position = (Vector2){HOST_X, HOST_Y};

    host->slide_in_y = 100.0f;
    host->comment_display_timer = 0.0f;
    host->current_comment[0] = '\0';
}

void update_host(HostActor *host, float dt)
{
    if (!host)
        return;

    if (host->slide_in_y > 0.0f)
    {
        host->slide_in_y -= dt * 300.0f;

        if (host->slide_in_y < 0.0f)
            host->slide_in_y = 0.0f;
    }

    if (host->comment_display_timer > 0.0f)
    {
        host->comment_display_timer -= dt;

        if (host->comment_display_timer <= 0.0f)
        {
            host->comment_display_timer = 0.0f;
            host->mood = HOST_IDLE;
            host->current_comment[0] = '\0';
        }
    }
}

void draw_host(const HostActor *host)
{
    if (!host || !textures_loaded)
        return;

    float draw_x = HOST_X;
    float draw_y = HOST_Y + host->slide_in_y;

    int mood = (int)host->mood;

    if (mood < 0 || mood >= HOST_TEXTURE_COUNT)
        mood = HOST_IDLE;

    Texture2D texture = host_textures[mood];

    /* Draw one large wizard PNG. */
    if (texture.id > 0)
    {
        float largest_dimension =
            (texture.width > texture.height)
            ? (float)texture.width
            : (float)texture.height;

        float scale = HOST_SIZE / largest_dimension;

        float image_width = texture.width * scale;
        float image_height = texture.height * scale;

        Rectangle source = {
            0.0f,
            0.0f,
            (float)texture.width,
            (float)texture.height
        };

        Rectangle destination = {
            draw_x,
            draw_y,
            image_width,
            image_height
        };

        DrawTexturePro(
            texture,
            source,
            destination,
            (Vector2){0, 0},
            0.0f,
            WHITE
        );
    }

    /* Display the wizard's comment beside the wizard. */
    if (
        host->comment_display_timer > 0.0f &&
        host->current_comment[0] != '\0'
    )
    {
        int font_size = 16;

        int text_width = MeasureText(
            host->current_comment,
            font_size
        );

        float box_width = (float)text_width + 26.0f;
        float box_height = 40.0f;

        float bubble_x = draw_x + HOST_SIZE + 15.0f;
        float bubble_y = draw_y + 15.0f;

        if (bubble_x + box_width > 1260.0f)
            bubble_x = 1260.0f - box_width;

        Rectangle bubble = {
            bubble_x,
            bubble_y,
            box_width,
            box_height
        };

        DrawRectangleRounded(
            bubble,
            0.25f,
            10,
            (Color){28, 22, 48, 245}
        );

        DrawRectangleRoundedLines(
            bubble,
            0.25f,
            10,
            (Color){239, 190, 91, 255}
        );

        DrawText(
            host->current_comment,
            (int)bubble_x + 13,
            (int)bubble_y + 11,
            font_size,
            WHITE
        );
    }
}

void set_host_reaction(
    HostActor *host,
    HostMood mood,
    const char *comment
)
{
    if (!host)
        return;

    host->mood = mood;

    if (comment)
    {
        strncpy(
            host->current_comment,
            comment,
            sizeof(host->current_comment) - 1
        );

        host->current_comment[
            sizeof(host->current_comment) - 1
        ] = '\0';
    }
    else
    {
        host->current_comment[0] = '\0';
    }

    host->comment_display_timer = 3.5f;
}

void unload_host(void)
{
    if (!textures_loaded)
        return;

    for (int i = 0; i < HOST_TEXTURE_COUNT; i++)
    {
        if (host_textures[i].id > 0)
            UnloadTexture(host_textures[i]);

        host_textures[i] = (Texture2D){0};
    }

    textures_loaded = false;
}
