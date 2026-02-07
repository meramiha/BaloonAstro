#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "raylib.h"
#include "raymath.h"

#include "baloon_img.c"
#include "asteroid_img.c"

#define WINDOW_WIDTH 1512
#define WINDOW_HEIGHT 982
#define SCALE 3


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




Color palette[] = (Color[]){
    (Color) {34, 32, 52, 255},
};


void populate_positions(Vector2* array, int count) {
    for (int i = 0; i < count; ++i) {
        array[i] = (Vector2) { rand() % WINDOW_WIDTH, rand() % WINDOW_HEIGHT };
    }

}

void draw_stars(Vector2* stars, int count) {
    for (int i = 0; i < count; ++i) {
        DrawPixelV(stars[i], WHITE);
    }
}

#define STARS_COUNT 69
Vector2 stars[STARS_COUNT];    

struct {
    size_t size;
    size_t capacity;
    Vector2 *elements;
} asteroids = {0};

Texture2D baloon_texture;
Texture2D asteroid_texture;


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


void (*stage)(void);
void menu(void);
void lost(void);

void init_level1(void);
void level1(void);



float score = 0;
float height_score = 0;


Vector2 baloon_pos;
void init_level1() {
    score = 0;
    baloon_pos = (Vector2) {WINDOW_WIDTH/2, WINDOW_HEIGHT*3/4};
    asteroids.size = 0;
new_asteroid:
    srand(time(NULL));
    while(asteroids.size < 20) {
        Vector2 new_pos = (Vector2) { rand() % WINDOW_WIDTH, rand() % WINDOW_HEIGHT };
        foreach(i, asteroids) {
            Vector2 prev = asteroids.elements[i];
            
            float max_dist_sqr = asteroid_texture.width * asteroid_texture.width * SCALE * SCALE;
            if (Vector2DistanceSqr(new_pos, prev) < max_dist_sqr) {
                goto new_asteroid;
            }
        }
        append(asteroids, new_pos); 
        
    }

    foreach(i, asteroids) {
        asteroids.elements[i].y -= WINDOW_HEIGHT*3/4;
    }
    stage = level1;
}

Sound hit_sound;
Sound click_sound;

void level1() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        stage = menu;
        return;
    }

    float dtime = GetFrameTime();
    int baloon_speed = 300;
    Vector2 delta = {0};
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        delta.x = -1;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        delta.x = +1;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        delta.y = +1;
    }
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        delta.y = -1;
    }
    delta = Vector2Normalize(delta);

    delta = Vector2Scale(delta, dtime * baloon_speed);

    Vector2 new_baloon_pos = Vector2Add(baloon_pos, delta);
    
    float r = asteroid_texture.width / 2 * SCALE;
    if (CheckCollisionPointRec(new_baloon_pos, (Rectangle) {r, r, WINDOW_WIDTH-2*r, WINDOW_HEIGHT-4*r})) {
        baloon_pos = new_baloon_pos;
    }


    score += dtime * 10;
    if (score > height_score) {
        height_score = score;
    }
    float asteroid_speed = 400;

    foreach(i, asteroids) {
        Vector2 *a_pos = &asteroids.elements[i];
        Vector2 delta = (Vector2) {0, 1};
        delta = Vector2Scale(delta, asteroid_speed * dtime);

        Vector2 new_pos = Vector2Add(*a_pos, delta);
        if (new_pos.y >= WINDOW_HEIGHT) {
            new_pos = (Vector2) { rand() % WINDOW_WIDTH, -asteroid_texture.height * SCALE };
        }
        *a_pos = new_pos;
    } 

    BeginDrawing();

    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);


    foreach(i, asteroids) {
        DrawTextureEx(asteroid_texture, asteroids.elements[i], 0, SCALE, WHITE);
    }


    //Vector2 mouse_pos = GetMousePosition();

    // Vector2 baloon_pos = Vector2AddValue(mouse_pos, r);


    bool colliding = false;

    foreach(i, asteroids) {
        Vector2 asteroid_pos = Vector2AddValue(asteroids.elements[i], r);
        // DrawCircleLinesV(asteroid_pos, r, GREEN);
        if(CheckCollisionCircles(baloon_pos, r, asteroid_pos, r)) {
            PlaySound(hit_sound);
            colliding = true;
            break;
        }
    }

    if (colliding) {
        stage = lost;
        return;
    }
    Color base_color = colliding ? BLUE : WHITE;

    DrawTextureEx(baloon_texture, Vector2AddValue(baloon_pos, -r), 0, SCALE, base_color);

    // DrawCircleLinesV(baloon_pos, r, GREEN);
    DrawText(TextFormat("score: %d", (int)score), 650, 10, 20, WHITE);
    DrawFPS(10, 10);
    EndDrawing(); 
}


void menu() {
    BeginDrawing();

    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);

    DRAW_BUTTON(WINDOW_WIDTH/3, WINDOW_HEIGHT/3 - 50, WINDOW_WIDTH/3, 100, "play", 20) {
        stage = level1;
        PlaySound(click_sound);
    }

    DRAW_BUTTON(WINDOW_WIDTH/3, WINDOW_HEIGHT*2/3 - 50, WINDOW_WIDTH/3, 100, "exit", 20) {
        PlaySound(click_sound);
        EndDrawing();
        CloseWindow();
        exit(0);
    }

    EndDrawing();
}


void DrawTextCentered(const char *text, int x, int y, int fontSize, Color color) {
    int textSize = MeasureText(text, fontSize);
    DrawText(text, x   - textSize/2, y  - fontSize / 2, fontSize, color);
}

void lost() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        stage = menu;
        return;
    }

    BeginDrawing();

    ClearBackground(palette[0]);
    draw_stars(stars, STARS_COUNT);


    const char * text = TextFormat("your score: %d\nhigh score: %d\n", (int) score, (int) height_score);
    // const char * text2 = TextFormat("high score: %d", (int) score);


    DrawTextCentered(text, WINDOW_WIDTH / 2, WINDOW_HEIGHT/3, 30, BLACK);



    DRAW_BUTTON(WINDOW_WIDTH/5, WINDOW_HEIGHT*2/3 - 50, WINDOW_WIDTH/5, 100, "play again", 20) {
        stage = init_level1;
        PlaySound(click_sound);
    }

    DRAW_BUTTON(WINDOW_WIDTH*3/5, WINDOW_HEIGHT*2/3 - 50, WINDOW_WIDTH/5, 100, "menu", 20) {
        stage = menu;
        PlaySound(click_sound);
    }

    EndDrawing();
}

int main(void) {
    // SetConfigFlags(FLAG_FULLSCREEN_MODE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "main");
    SetExitKey(KEY_NULL);
    SetTargetFPS(240);

    Image img = {0};
    
    img.format = BALOON_IMG_FORMAT;
    img.width = BALOON_IMG_WIDTH;
    img.height = BALOON_IMG_HEIGHT;
    img.data = BALOON_IMG_DATA;
    img.mipmaps = 1;
    baloon_texture = LoadTextureFromImage(img);


    img.format = ASTEROID_IMG_FORMAT;
    img.width = ASTEROID_IMG_WIDTH;
    img.height = ASTEROID_IMG_HEIGHT;
    img.data = ASTEROID_IMG_DATA;
    asteroid_texture = LoadTextureFromImage(img);

    InitAudioDevice();
    Sound bg_music = LoadSound("assets/bg_music.wav");
    hit_sound = LoadSound("assets/hit_sound.wav");
    click_sound = LoadSound("assets/click_sound.wav");


    populate_positions(stars, STARS_COUNT);

    init_level1();
    stage = menu;

    while (!WindowShouldClose()) {
        if (!IsSoundPlaying(bg_music)) {
            PlaySound(bg_music);
        }
        stage();
    }
    CloseWindow();
    return 0;
}
