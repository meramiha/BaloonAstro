#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "raylib.h"
#include "raymath.h"

#include "compiled_assets/img_baloon.c"
#include "compiled_assets/img_asteroids.c"
#include "compiled_assets/img_window.c"


Texture2D baloon_texture;
Texture2D asteroids_texture;
Texture2D window_texture;


Sound coin_sound;
Music bg_music;
Sound hit_sound;
Sound click_sound;


void load_assets() {
    Image img = {0};
    
    img.format = IMG_BALOON_FORMAT;
    img.width = IMG_BALOON_WIDTH;
    img.height = IMG_BALOON_HEIGHT;
    img.data = IMG_BALOON_DATA;
    img.mipmaps = 1;
    baloon_texture = LoadTextureFromImage(img);


    img.format = IMG_ASTEROIDS_FORMAT;
    img.width = IMG_ASTEROIDS_WIDTH;
    img.height = IMG_ASTEROIDS_HEIGHT;
    img.data = IMG_ASTEROIDS_DATA;
    asteroids_texture = LoadTextureFromImage(img);


    img.format = IMG_WINDOW_FORMAT;
    img.width = IMG_WINDOW_WIDTH;
    img.height = IMG_WINDOW_HEIGHT;
    img.data = IMG_WINDOW_DATA;
    window_texture = LoadTextureFromImage(img);



    InitAudioDevice();

        
    bg_music = LoadMusicStream("assets/music_bg.mp3");
    hit_sound = LoadSound("assets/sound_hit.wav");
    click_sound = LoadSound("assets/sound_click.wav");
    coin_sound = LoadSound("assets/sound_coin.wav");  
}

#define SOUND_MAX_LEVEL 10
struct {
    struct {
       int width;
       int height; 
    } screen;
    int scale;
    int target_fps;
    bool show_fps;


    int music_volume; // 0 to 10
    int sound_volume; // 0 to 10


} game_preferences = {.screen = {1280, 720}, .scale=3, .target_fps=60, .music_volume=SOUND_MAX_LEVEL, .sound_volume=SOUND_MAX_LEVEL};



#define PANIC(...)                          \
    do {                                    \
        (void)fprintf(stderr, __VA_ARGS__); \
        exit(1);                            \
    } while (0)

#define append(array, element)                                                 \
    do {                                                                       \
        if ((array).size >= (array).capacity) {                                \
            if ((array).capacity == 0) {                                       \
                (array).capacity = 128;                                        \
            }                                                                  \
            (array).capacity *= 2;                                             \
                                                                               \
            void *new_buffer =                                                 \
                realloc((array).elements, sizeof(element) * (array).capacity); \
            if (new_buffer == NULL) {                                          \
                PANIC("OOM");                                                  \
            }                                                                  \
            (array).elements = new_buffer;                                     \
        }                                                                      \
        (array).elements[(array).size++] = (element);                          \
    } while (0)

#define foreach(el, array) for (size_t(el) = 0; (el) < (array).size; (el)++)
#define repeat(num) \
    for (size_t my_loop_index__ = 0; my_loop_index__ < (num); my_loop_index__++)

#define get(array, el) (array).elements[(el)]

void DrawButton(float x, float y, float width, float height, const char *text, int font_size) {
    //x -= width / 2;
    //y -= height / 2;
    Vector2 mouse_pos = GetMousePosition();
    if (CheckCollisionPointRec(mouse_pos, (Rectangle) {x, y, width, height})) {
        DrawRectangle(x, y, width, height, LIGHTGRAY);
    } else {
        DrawRectangle(x, y, width, height, GRAY);
    }
    DrawRectangleLinesEx((Rectangle) {x, y, width, height}, 2, BLACK);
    int text_size = MeasureText(text, font_size);
    assert(text_size <= width);


    DrawText(text, x + (width - text_size)/2, y + (height - font_size) / 2, font_size, BLACK);
}

int _draw_button_i = 0;

#define DRAW_BUTTON(x, y, width, height, text, font_size) for ( \
    _draw_button_i = 0, DrawButton((x), (y), (width), (height), (text), (font_size));   \
    _draw_button_i == 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), (Rectangle) {x, y, width, height}); \
    _draw_button_i++ \
)



Color palette[] = (Color[]){
    (Color) {34, 32, 52, 255},
};


void populate_positions(Vector2* array, int count) {
    for (int i = 0; i < count; ++i) {
        array[i] = (Vector2) { rand() % game_preferences.screen.width, rand() % game_preferences.screen.height };
    }

}

void draw_stars(Vector2* stars, int count) {
    for (int i = 0; i < count; ++i) {
        DrawPixelV(stars[i], WHITE);
    }
}

#define STARS_COUNT 69
Vector2 stars[STARS_COUNT];    

typedef enum {
    GOLDEN,
    SPEED_UP,
    HORIZONTAL,
    WINDOW_POPUP,

    NORMAL,
    TYPES_COUNT
} AsteroidType;
#define GOLDEN_POINTS 100

typedef struct {
    Vector2 pos;
    int score;
    float ttl;
    Color color;
    const char *message;
    int text_size;
} ScorePopup;

struct {
    size_t size;
    size_t capacity;
    ScorePopup *elements;
} score_popups = {0};

typedef struct {
    Vector2 pos;
    AsteroidType type;
    Vector2 velocity;
    float size;
    Color color;
} Asteroid;

struct {
    size_t size;
    size_t capacity;
    Asteroid *elements;
} asteroids = {0};


void (*screen)(void);
void menu(void);
void lost(void);
void settings(void);

void init_level1(void);
void level1(void);
void message_window(void);


typedef enum {
    STAGE_0,
    STAGE_1,
    STAGE_2,
    STAGE_3,
    STAGE_COUNT
} Stage;

const float stage_end_times[STAGE_COUNT] = {
    [STAGE_0] = 10,
    [STAGE_1] = 20,
    [STAGE_2] = 30,
    [STAGE_3] = 40,
};


struct {
    float score;
    float high_score;

    float playback_speed; // defaults to 1

    float speed_up_ttl;
    Vector2 baloon_pos;
    float igtime;
    
    Stage stage;

} game = { .playback_speed=1 };


#define RAND_FAC 0.2
void init_level1() {
    printf("Initializing level1\n");
    BeginDrawing();
    
    game.score = 0;
    game.stage = STAGE_0;
    game.playback_speed = 1;
    game.baloon_pos = (Vector2) {game_preferences.screen.width/2, game_preferences.screen.height*3/4};
    asteroids.size = 0;
    game.igtime = 0;

    score_popups.size = 0;

    srand(time(NULL));
    while(asteroids.size < 16) {
        Vector2 new_pos = (Vector2) { rand() % game_preferences.screen.width, rand() % game_preferences.screen.height };
        /*
        foreach(i, asteroids) {
            Vector2 prev = asteroids.elements[i].pos;
            
            float max_dist_sqr = asteroid_texture.width * asteroid_texture.width * game_preferences.scale * game_preferences.scale;
            if (Vector2DistanceSqr(new_pos, prev) < max_dist_sqr) {
                goto new_asteroid;
            }
        }
        */

        Vector2 velocity = (Vector2) {0, 1 + ((float) rand() / RAND_MAX) * RAND_FAC }; 
        append(asteroids, ((Asteroid) { .pos=new_pos, .type=NORMAL, .velocity=velocity, .size=1 })); 
        
    }

    foreach(i, asteroids) {
        asteroids.elements[i].pos.y -= game_preferences.screen.height*3/4;
    }
    screen = level1;

    StopMusicStream(bg_music);
    PlayMusicStream(bg_music);
    EndDrawing();
}



Vector2 window_pos;
RenderTexture window_canvas;

typedef enum {
    NEXT_STAGE,
    MESSAGE_COUNT,
} MessageType;

const char *messages[MESSAGE_COUNT] = (const char*[]){
    [NEXT_STAGE] = "next stage",
};


void level1() {
    BeginDrawing();
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen = menu;
        return;
    }

    float dtime = GetFrameTime();
    game.igtime += dtime;

    if (game.igtime > stage_end_times[game.stage]) {
        if (game.stage + 1 < STAGE_COUNT) {
            game.stage += 1;
            append(score_popups, ((ScorePopup) {
                .pos={game_preferences.screen.width/2,game_preferences.screen.height/2},
                .score=0,
                .ttl=2, 
                .color=WHITE,
                .message=messages[NEXT_STAGE], 
                .text_size=28
            }));
        }
    }

    game.speed_up_ttl-=dtime;
    if(game.speed_up_ttl <= 0) {
        if(game.playback_speed > 1) {
            game.playback_speed *= 0.98;
            SetMusicPitch(bg_music, game.playback_speed);
        }
        if(game.playback_speed < 1) {
            game.playback_speed = 1;
            SetMusicPitch(bg_music, game.playback_speed);
        }
    }


    // move baloon
    int baloon_speed = 300;
    Vector2 baloon_delta = {0};
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        baloon_delta.x = -1;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        baloon_delta.x = +1;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        baloon_delta.y = +1;
    }
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        baloon_delta.y = -1;
    }
    baloon_delta = Vector2Normalize(baloon_delta);

    baloon_delta = Vector2Scale(baloon_delta, dtime * baloon_speed * game.playback_speed);
    Vector2 new_baloon_pos = Vector2Add(game.baloon_pos, baloon_delta);
    
    float baloon_r = baloon_texture.width / 2 * game_preferences.scale;
    if (CheckCollisionPointRec(new_baloon_pos, (Rectangle) {baloon_r, baloon_r, game_preferences.screen.width-2*baloon_r, game_preferences.screen.height-2*baloon_r})) {
        game.baloon_pos = new_baloon_pos;
    }
    // end move baloon




    game.score += dtime * 10;
    if (game.score > game.high_score) {
        game.high_score = game.score;
    }
    float asteroid_speed = 300;


    foreach(i, asteroids) {
        Vector2 a_pos = asteroids.elements[i].pos;
        Vector2 delta = asteroids.elements[i].velocity; //  (Vector2) {0, 1} ;
        float r = 8 * game_preferences.scale * asteroids.elements[i].size; // TODO remove 8
        delta = Vector2Scale(delta, asteroid_speed * dtime * game.playback_speed);

        Vector2 new_pos = Vector2Add(a_pos, delta);


        if (a_pos.y >= game_preferences.screen.height+r || (delta.x > 0 && new_pos.x >= game_preferences.screen.width + r) || (delta.x < 0 && new_pos.x < -r )) {
            new_pos = (Vector2) { rand() % game_preferences.screen.width, -r };
            double rand_k = (double)rand() / RAND_MAX;
            float probabilities[TYPES_COUNT-1] = (float[]) {
                [GOLDEN] = 0.2,
                [SPEED_UP] = 0.00,
                [HORIZONTAL] = 0.0,
                [WINDOW_POPUP] = 0.0,
            };

            switch(game.stage) {
                case STAGE_0: break;
                case STAGE_1: {
                    probabilities[GOLDEN] = 0.2;
                    probabilities[SPEED_UP] = 0.07;
                    probabilities[HORIZONTAL] = 0.00;
                    probabilities[WINDOW_POPUP] = 0.00;
                } break;
                case STAGE_2: {
                    probabilities[GOLDEN] = 0.2;
                    probabilities[SPEED_UP] = 0.07;
                    probabilities[HORIZONTAL] = 0.07;
                    probabilities[WINDOW_POPUP] = 0.00;
                } break;
                case STAGE_3: {
                    probabilities[GOLDEN] = 0.2;
                    probabilities[SPEED_UP] = 0.07;
                    probabilities[HORIZONTAL] = 0.07;
                    probabilities[WINDOW_POPUP] = 0.07;
                } break;
                case STAGE_COUNT: PANIC("unreachale");
            }



            asteroids.elements[i].type = NORMAL;
            for (size_t j = 0; j < TYPES_COUNT-1; j++) {
                if (rand_k < probabilities[j]) {
                    asteroids.elements[i].type = j;
                    break;
                }
                rand_k -= probabilities[j];
            }
            Vector2 new_velocity = (Vector2) { 0, 1 + ((float) rand() / RAND_MAX) * RAND_FAC };
            float new_size = 1;
            if (asteroids.elements[i].type == HORIZONTAL) {
                if (rand() % 2 == 0) {
                    new_velocity = (Vector2) { 1, 0 };
                    new_pos = (Vector2) {-game_preferences.screen.width*0.5, rand() % game_preferences.screen.height};
                } else {
                    new_velocity = (Vector2) { -1, 0 };
                    new_pos = (Vector2) {game_preferences.screen.width*1.5, rand() % game_preferences.screen.height};
                }
                
                new_size = 2;
            }
            
            asteroids.elements[i].velocity = new_velocity;    
            asteroids.elements[i].size = new_size;

        }
        asteroids.elements[i].pos = new_pos;
    }



    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);
    //DrawLineEx((Vector2){0, game_preferences.screen.height-15}, (Vector2){game_preferences.screen.width, game_preferences.screen.height-15}, 30, GREEN);

    foreach(i, asteroids) {
        if(asteroids.elements[i].type == HORIZONTAL) {
            if (!CheckCollisionCircleRec(asteroids.elements[i].pos, game_preferences.scale * asteroids.elements[i].size, (Rectangle) {0, 0, game_preferences.screen.width, game_preferences.screen.height})) {
                if (asteroids.elements[i].pos.x < 0) {
                    DrawCircle(10, asteroids.elements[i].pos.y, 30, PINK);
                } else {
                    DrawCircle(game_preferences.screen.width - 10, asteroids.elements[i].pos.y, 30, PINK);
                }
                
             }
      
        }

        int SPRITE_WIDTH = 16;
        DrawTexturePro(asteroids_texture, 
            (Rectangle){(int)asteroids.elements[i].type * SPRITE_WIDTH,0, SPRITE_WIDTH, SPRITE_WIDTH},
            (Rectangle){
                asteroids.elements[i].pos.x, 
                asteroids.elements[i].pos.y, 
                SPRITE_WIDTH*game_preferences.scale*asteroids.elements[i].size, 
                SPRITE_WIDTH*game_preferences.scale*asteroids.elements[i].size
            }, 
            Vector2Zero(),
            0, 
            WHITE);
    }


    //Vector2 mouse_pos = GetMousePosition();

    // Vector2 baloon_pos = Vector2AddValue(mouse_pos, r);


    bool colliding = false;

    foreach(i, asteroids) {
        float r = 8 * game_preferences.scale * asteroids.elements[i].size;
        Vector2 asteroid_center_pos = Vector2AddValue(asteroids.elements[i].pos, r);

        if(CheckCollisionCircles(game.baloon_pos, baloon_r, asteroid_center_pos, r)) {
            switch (asteroids.elements[i].type) {
            case HORIZONTAL:    
            case NORMAL: {
                    PlaySound(hit_sound);
                    colliding = true;
                    goto die;
            } break;
            case GOLDEN: {
                PlaySound(coin_sound);
                append(score_popups, ((ScorePopup) { .pos=asteroids.elements[i].pos, .score=GOLDEN_POINTS, .ttl=2, .color=YELLOW}));
                asteroids.elements[i].pos.y = -r;
                asteroids.elements[i].pos.x = rand() % game_preferences.screen.width;
                game.score += GOLDEN_POINTS;
            } break;
            case SPEED_UP: {
                game.speed_up_ttl = 3;
                game.playback_speed = 2;
                game.score += 5*GOLDEN_POINTS;
                append(score_popups, ((ScorePopup) { .pos=asteroids.elements[i].pos, .score=5*GOLDEN_POINTS, .ttl=2, .color=RED}));
                // baloon_speed = 2;
                SetMusicPitch(bg_music, game.playback_speed);
                asteroids.elements[i].pos.y = -r;
                asteroids.elements[i].pos.x = rand() % game_preferences.screen.width;
            } break;
            case WINDOW_POPUP: {
                PlaySound(hit_sound);
                window_pos = game.baloon_pos;
                window_canvas = LoadRenderTexture(game_preferences.screen.width, game_preferences.screen.height);
                screen = message_window;

                asteroids.elements[i].pos.y = -r;
                asteroids.elements[i].pos.x = rand() % game_preferences.screen.width;
            } break;
            case TYPES_COUNT: PANIC("unreachale");
            }
        }
    }

    for (size_t i = 0; i < score_popups.size; i++) {
        ScorePopup *popup = &get(score_popups,i);
        Vector2 pos = popup->pos;
        const int DEFAULT_POPUP_TEXT_SIZE = 15;
        int text_size = popup->text_size ? popup->text_size : DEFAULT_POPUP_TEXT_SIZE;


        if (get(score_popups,i).score != 0) {
            DrawText(TextFormat("%c%d",'+', popup->score), pos.x, pos.y, text_size, popup->color);
        } else if(get(score_popups,i).message != NULL) {
            DrawText(popup->message, pos.x - MeasureText(popup->message, text_size)/2, pos.y, text_size, popup->color);
        }
        
        popup->ttl -= dtime;

        if (popup->ttl < 0) {
            score_popups.elements[i] = score_popups.elements[score_popups.size-1];
            score_popups.size -= 1;
        }
    }
    

    if (colliding) {
die:
        screen = lost;
        return;
    }
    Color base_color = colliding ? BLUE : WHITE;

    DrawTextureEx(baloon_texture, Vector2AddValue(game.baloon_pos, -baloon_r), 0, game_preferences.scale, base_color);

    // DrawCircleLinesV(baloon_pos, r, GREEN);
    DrawText(TextFormat("score: %d", (int)game.score), 650, 10, 20, WHITE);
    if (game_preferences.show_fps) {
        DrawFPS(10, 10);
    }
    EndDrawing(); 
}

void (*back)(void);

void settings() {
    BeginDrawing();
    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);
    
    { // music volume
    float x = game_preferences.screen.width/3;
    float y = game_preferences.screen.height/2 - 50;
    DRAW_BUTTON(x, y, 50, 50, "music--", 10) {
        game_preferences.music_volume--;
        if (game_preferences.music_volume < 0) {
            game_preferences.music_volume = 0;
        }
        PlaySound(click_sound);
    }
    DRAW_BUTTON(x + 75, y, 50, 50, "music++", 10) {
        game_preferences.music_volume++;
        if (game_preferences.music_volume > SOUND_MAX_LEVEL) {
            game_preferences.music_volume = SOUND_MAX_LEVEL;
        }
        PlaySound(click_sound);
    }
    DrawText(TextFormat("music volume: %d", game_preferences.music_volume), x + 150, y, 50, WHITE);
    } // end music volume
    
    {
    float x = game_preferences.screen.width/3;
    float y = game_preferences.screen.height/4;
    DRAW_BUTTON(x, y, 50, 50, "show fps", 10) {
        game_preferences.show_fps = !game_preferences.show_fps;
        PlaySound(click_sound);
    }
    if (game_preferences.show_fps) {
       DrawText(TextFormat("on"), x + 150, y, 50, WHITE);
    }
    else {
        DrawText(TextFormat("off"), x + 150, y, 50, WHITE);
    }
    }


    { // sound volume
    float x = game_preferences.screen.width/3;
    float y = game_preferences.screen.height/2 + 50;
    DRAW_BUTTON(x, y, 50, 50, "sound--", 10) {
        game_preferences.sound_volume--;
        if (game_preferences.sound_volume < 0) {
            game_preferences.sound_volume = 0;
        }
        PlaySound(click_sound);
    }
    DRAW_BUTTON(x + 75, y, 50, 50, "sound++", 10) {
        game_preferences.sound_volume++;
        if (game_preferences.sound_volume > SOUND_MAX_LEVEL) {
            game_preferences.sound_volume = SOUND_MAX_LEVEL;
        }
        PlaySound(click_sound);
    }
    DrawText(TextFormat("sound volume: %d", game_preferences.sound_volume), x + 150, y, 50, WHITE);
    } // end sound volume


    DRAW_BUTTON(game_preferences.screen.width/3, game_preferences.screen.height - 150, game_preferences.screen.width/3, 100, "back", 20) {
        screen = back;
        PlaySound(click_sound);
    }

    // apply 
    SetMusicVolume(bg_music, (float)game_preferences.music_volume/SOUND_MAX_LEVEL);
    
    SetSoundVolume(click_sound, (float)game_preferences.sound_volume/SOUND_MAX_LEVEL);
    SetSoundVolume(hit_sound, (float)game_preferences.sound_volume/SOUND_MAX_LEVEL);
    SetSoundVolume(coin_sound, (float)game_preferences.sound_volume/SOUND_MAX_LEVEL);
    // 


    if (game_preferences.show_fps) {
        DrawFPS(10, 10);
    }


    EndDrawing();
}


void message_window() {
    BeginTextureMode(window_canvas);
    
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        window_pos = Vector2Add(window_pos, GetMouseDelta());
    }
    DrawTextureV(window_texture, window_pos, WHITE);
    EndTextureMode();

    BeginDrawing();
    DrawTextureRec(window_canvas.texture, (Rectangle){ 0.0f, 0.0f, (float)window_canvas.texture.width, (float)-window_canvas.texture.height }, Vector2Zero(), WHITE);
    DrawText("Message title", window_pos.x + 20, window_pos.y + 5, 16, BLACK);

    const char * text = TextFormat("aboba\nsome more text\nbboba");
    DrawText(text, window_pos.x + 20, window_pos.y + 30, 12, BLACK);

    DrawRectangleLines(window_pos.x + window_texture.width - 64 - 12, window_pos.y + window_texture.height - 32, 65, 25, GREEN);
    DRAW_BUTTON(window_pos.x + window_texture.width - 64 - 12, window_pos.y + window_texture.height - 32, 65, 25, "ok", 10) {
        screen = level1;
    }
    EndDrawing();
}

void menu() {
    BeginDrawing();

    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);

    DRAW_BUTTON(game_preferences.screen.width/3, game_preferences.screen.height/4 - 50, game_preferences.screen.width/3, 100, "play", 20) {
        screen = level1;
        // screen = message_window;
        PlaySound(click_sound);
    }

    DRAW_BUTTON(game_preferences.screen.width/3, game_preferences.screen.height*2/4 - 50, game_preferences.screen.width/3, 100, "settings", 20) {
        back = menu;
        screen = settings;
        PlaySound(click_sound);
    }
#ifndef PLATFORM_WEB
    DRAW_BUTTON(game_preferences.screen.width/3, game_preferences.screen.height*3/4 - 50, game_preferences.screen.width/3, 100, "exit", 20) {
        PlaySound(click_sound);
        EndDrawing();
        CloseWindow();
        exit(0);
    }
#endif

    if (game_preferences.show_fps) {
        DrawFPS(10, 10);
    }
    EndDrawing();
}


void DrawTextCentered(const char *text, int x, int y, int fontSize, Color color) {
    int textSize = MeasureText(text, fontSize);
    DrawText(text, x   - textSize/2, y  - fontSize / 2, fontSize, color);
}

void lost() {
    StopMusicStream(bg_music);
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen = menu;
        return;
    }

    BeginDrawing();

    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);


    const char * text = TextFormat("your score: %d\nhigh score: %d\n", (int) game.score, (int) game.high_score);
    if (game.score == game.high_score) {
        DrawTextCentered("new high score",  game_preferences.screen.width / 2, game_preferences.screen.height/3, 20, RED);
    }

    DrawTextCentered(text, game_preferences.screen.width / 2, game_preferences.screen.height/3+25, 30, WHITE);



    DRAW_BUTTON(game_preferences.screen.width/5, game_preferences.screen.height*2/3 - 50, game_preferences.screen.width/5, 100, "play again", 20) {
        screen = init_level1;
        PlaySound(click_sound);
    }

    DRAW_BUTTON(game_preferences.screen.width*3/5, game_preferences.screen.height*2/3 - 50, game_preferences.screen.width/5, 100, "menu", 20) {
        screen = menu;
        PlaySound(click_sound);
    }

    if (game_preferences.show_fps) {
        DrawFPS(10, 10);
    }
    EndDrawing();
}

int main(void) {
    // SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(game_preferences.screen.width, game_preferences.screen.height, "main");

    window_canvas = LoadRenderTexture(game_preferences.screen.width, game_preferences.screen.height);
    SetExitKey(KEY_NULL);
    SetTargetFPS(game_preferences.target_fps);

    load_assets();



    populate_positions(stars, STARS_COUNT);

    init_level1();
    screen = menu;
    PlayMusicStream(bg_music);
    while (!WindowShouldClose()) {
        screen();
        UpdateMusicStream(bg_music);
    }
    CloseWindow();
    return 0;
}
