#include "raylib.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#include "rat_data.h"
#include "ratfall_data.h"
#include "ratheld_data.h"
#include "ratlay_data.h"

#include "cursor_data.h"
#include "cursorheld_data.h"
#include "cursorgrab_data.h"

#include "explosion_data.h"

#include "squeak_data.h"
#include "splat_data.h"
#include "explode_data.h"

#include "dialtone_data.h"
#include "spamton_data.h"
#include "acidtunnel_data.h"
#include "lostgirl_data.h"
#include "ferriswheel_data.h"
#include "friendship_data.h"
#include "hipshop_data.h"

void addPoints(uint32_t *points, int n) {
    *points += n;
}


bool ratTouchingGround(int posY, int groundY, int r) {
    return (posY + r >= groundY) ? true : false;
}

float pointToRatDistance(int ratX, int ratY, int r, int x, int y) {
    int distX = abs(ratX - x);
    int distY = abs(ratY - y);
    float distance = sqrt(pow(distX, 2) + pow(distY, 2));

    return distance;
}
bool pointTouchingRat(int ratX, int ratY, int r, int x, int y) {
    int distX = abs(ratX - x);
    int distY = abs(ratY - y);


    float dist = sqrt(pow(distX, 2) + pow(distY, 2));

    return (dist > r) ? false : true;
}
Vector2 pointRelativeToRatMiddle(int ratX, int ratY, int r, int x, int y) {
    // i spent so much thinking about this elaborate problem, only to realise I'm fucking stupid and someone has already done this, jesus fucking christ
    int distX = ratX - x;
    int distY = ratY - y;

    int a = r*(sqrt(2)+1) - distX;
    int b = r*(sqrt(2)+1) - distY;

    return (Vector2){a, b};

}


void drawRat(int posX, int posY, float scale, Texture texture, Color tint) {
    Vector2 position = { (float)posX - (texture.width * scale / 2), (float)posY - (texture.height * scale / 2) };
    float rotation = 0.0f;

    DrawTextureEx(texture, position, rotation, scale, tint);
}

void drawDebug(int posX, int posY, int r, float velX, float velY, float g, int groundY, int screenHeight, int screenWidth, uint8_t state, float mouseX, float mouseY, float musicVolume, float soundVolume, int currentMusic) {
    DrawCircleLines(posX, posY, r, GREEN);
    DrawRectangleLines(0, groundY, screenWidth, groundY, RED);
    DrawText("-- debug --", 10, 0, 10, LIGHTGRAY);
    DrawText(TextFormat("Velocity: {%2f, %2f}", velX, velY), 10, 10, 10, LIGHTGRAY);
    DrawText(TextFormat("Position: {%i, %i}", posX, posY), 10, 20, 10, LIGHTGRAY);
    DrawText(TextFormat("State: %i", state), 10, 30, 10, LIGHTGRAY);
    DrawText(TextFormat("Distance to mouse (middle): %i", pointToRatDistance(posX, posY, r, mouseX, mouseY)), 10, 40, 10, LIGHTGRAY);
    DrawText(TextFormat("Mouse position: {%2f, %2f}", mouseX, mouseY), 10, 50, 10, LIGHTGRAY);
    DrawText(TextFormat("Music volume: %f", musicVolume), 10, 60, 10, LIGHTGRAY);
    DrawText(TextFormat("Current music id: %i", currentMusic), 10, 70, 10, LIGHTGRAY);
    DrawText(TextFormat("Sounds volume: %f", soundVolume), 10, 80, 10, LIGHTGRAY);
    DrawText(TextFormat("FPS: %i", GetFPS()), 10, 90, 10, LIGHTGRAY);

}

void updateRat(int *posX, int *posY, float *velX, float *velY, int r, float g, int groundY, int state) {

    float prevVelY = 0;
    float deltaVelY = 0;

    deltaVelY = *velY - prevVelY;

    *posX += *velX;
    *posY += *velY;

    if(!ratTouchingGround(*posY, groundY, r)) {
        *velY += g;
    } else {
        if(deltaVelY > 0) {
            *posY = groundY - r;
            *velY = -*velY * .3;
            if(*velY > -.5) {
                *posY = groundY - r;
                *velY = 0;
            }

        }
    }

    prevVelY = *velY;
}



typedef struct {double t0; double dur; bool active;} Timer;

void startTimer(Timer *t, double seconds) {
    t->t0 = GetTime();
    t->dur = seconds;
    t->active = true;
}
bool timerFinished(Timer t) {
    return t.active && (GetTime()-t.t0 >= t.dur);
}
void stopTimer(Timer *t) {
    t->active = false;
}

int main(void)
{
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "rat");
    InitAudioDevice();


    int posX = 400;
    int posY = 225;

    float velX = 0;
    float velY = 0;
    float prevVelY = velY;

    int r = 50;
    int groundY = 370;
    const float g = .981;

    int textWidth = 0;

    Timer explodeTimer = {0};
    Timer explosionLifeTimer = {0};


    Image rat = LoadImageFromMemory(".png", __resources_images_rat_png, __resources_images_rat_png_len);
    Image ratFall = LoadImageFromMemory(".png", __resources_images_ratfall_png, __resources_images_ratfall_png_len);
    Image ratHeld = LoadImageFromMemory(".png", __resources_images_ratheld_png, __resources_images_ratheld_png_len);
    Image ratLay = LoadImageFromMemory(".png", __resources_images_ratlay_png, __resources_images_ratlay_png_len);
    Image cursor = LoadImageFromMemory(".png", __resources_images_cursor_png, __resources_images_cursor_png_len);
    Image cursorgrab = LoadImageFromMemory(".png", __resources_images_cursorgrab_png, __resources_images_cursorgrab_png_len);
    Image cursorheld = LoadImageFromMemory(".png", __resources_images_cursorheld_png, __resources_images_cursorheld_png_len);
    Image explosion = LoadImageFromMemory(".png", __resources_images_explosion_png, __resources_images_explosion_png_len);
    Texture2D txtRat = LoadTextureFromImage(rat);
    Texture2D txtRatFall = LoadTextureFromImage(ratFall);
    Texture2D txtRatHeld = LoadTextureFromImage(ratHeld);
    Texture2D txtRatLay = LoadTextureFromImage(ratLay);
    Texture2D txtCursor = LoadTextureFromImage(cursor);
    Texture2D txtCursorGrab = LoadTextureFromImage(cursorgrab);
    Texture2D txtCursorHeld = LoadTextureFromImage(cursorheld);
    Texture2D txtExplosion = LoadTextureFromImage(explosion);
    UnloadImage(rat);
    UnloadImage(ratFall);
    UnloadImage(ratHeld);
    UnloadImage(ratLay);
    UnloadImage(cursor);
    UnloadImage(cursorgrab);
    UnloadImage(cursorheld);
    UnloadImage(explosion);

    Wave squeakWave = LoadWaveFromMemory(".mp3", __resources_sounds_squeak_mp3, __resources_sounds_squeak_mp3_len);
    Wave splatWave = LoadWaveFromMemory(".mp3", __resources_sounds_splat_mp3, __resources_sounds_splat_mp3_len);
    Wave explodeWave = LoadWaveFromMemory(".mp3", __resources_sounds_explode_mp3, __resources_sounds_explode_mp3_len);
    Sound squeak = LoadSoundFromWave(squeakWave);
    Sound splat = LoadSoundFromWave(splatWave);
    Sound explode = LoadSoundFromWave(explodeWave);
    UnloadWave(squeakWave);
    UnloadWave(splatWave);
    UnloadWave(explodeWave);
    float soundVolume = 1;



    Music music = LoadMusicStreamFromMemory(".mp3", __resources_music_dialtone_mp3, __resources_music_dialtone_mp3_len);
    int currentMusic = 0;
    float musicVolume = 1;
    music.looping = false;

    uint32_t points = 0;

    bool wasHoldingRat = false;
    bool debug = false;

    int shadowSize = 20;

    uint8_t state = 0;
    uint8_t cursorState = 0;

    int exS = 1;
    int exN = 0;
    Vector2 *explosions = (Vector2*)malloc(exS*sizeof(Vector2));
    

    SetTargetFPS(30);
    HideCursor();
    srand(time(NULL));

    while (!WindowShouldClose())
    {

        float wheel = GetMouseWheelMove();
        float mouseX = GetMousePosition().x;
        float mouseY = GetMousePosition().y;

        updateRat(&posX, &posY, &velX, &velY, r, g, groundY, state);
        if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            if(pointTouchingRat(posX, posY, r, mouseX, mouseY)) {
                wasHoldingRat = true;
                //posX = mouseX + pointRelativeToRatMiddle(posX, posY, r, mouseX, mouseY).x;
                //posY = mouseY + pointRelativeToRatMiddle(posX, posY, r, mouseX, mouseY).y;
                posX = mouseX;
                posY = mouseY;
                velY = 0;
            } else {
                if(wasHoldingRat) {
                    //posX = mouseX + pointRelativeToRatMiddle(posX, posY, r, mouseX, mouseY).x;
                    //posY = mouseY + pointRelativeToRatMiddle(posX, posY, r, mouseX, mouseY).y;
                    posX = mouseX;
                    posY = mouseY;
                    velY = 0;
                }
            }
        } else {
            wasHoldingRat = false;
        }
        if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && pointTouchingRat(posX, posY, r, mouseX, mouseY)) {
            addPoints(&points, 1);
            PlaySound(squeak);
        }

        if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && pointTouchingRat(posX, posY, r, mouseX, mouseY)) {
            if(!explodeTimer.active) startTimer(&explodeTimer, 1.0);

            if(timerFinished(explodeTimer) && !explosionLifeTimer.active) {
                PlaySound(explode);
                stopTimer(&explodeTimer);

                exN ++;
                if(exN >= exS) {
                    exS += exN-exS;
                    explosions = realloc(explosions, exS*sizeof(Vector2));
                }
                explosions[exS-1] = (Vector2){posX-50, posY-50};

                velY = -20;
                state = 3;
            }
        } else {
            stopTimer(&explodeTimer);
        }


        if(wheel != 0) {
            if(mouseX > 0 && mouseX < 22) {

                if(musicVolume <= 2 && musicVolume >= 0){
                    musicVolume += wheel/10;
                }
                if(musicVolume > 2) musicVolume = 2;
                if(musicVolume < 0) musicVolume = 0;
                SetMusicVolume(music, musicVolume);
            }
            if(mouseX >= 22 && mouseX < 37) {

                if(soundVolume <= 2 && soundVolume >= 0){
                    soundVolume += wheel/10;
                }
                if(soundVolume > 2) soundVolume = 2;
                if(soundVolume < 0) soundVolume = 0;
                SetSoundVolume(squeak, soundVolume);
                SetSoundVolume(splat, soundVolume);

            }
        }
        UpdateMusicStream(music);


        

        if(!IsMusicStreamPlaying(music)) {
            UnloadMusicStream(music);
            currentMusic = rand() % 7;
            switch (currentMusic) {
                case 0: music = LoadMusicStreamFromMemory(".mp3", __resources_music_dialtone_mp3, __resources_music_dialtone_mp3_len); break;
                case 1: music = LoadMusicStreamFromMemory(".mp3", __resources_music_spamton_mp3, __resources_music_spamton_mp3_len); break;
                case 2: music = LoadMusicStreamFromMemory(".mp3", __resources_music_lostgirl_mp3, __resources_music_lostgirl_mp3_len); break;
                case 3: music = LoadMusicStreamFromMemory(".mp3", __resources_music_acidtunnel_mp3, __resources_music_acidtunnel_mp3_len); break;
                case 4: music = LoadMusicStreamFromMemory(".mp3", __resources_music_ferriswheel_mp3, __resources_music_ferriswheel_mp3_len); break;
                case 5: music = LoadMusicStreamFromMemory(".mp3", __resources_music_friendship_mp3, __resources_music_friendship_mp3_len); break;
                case 6: music = LoadMusicStreamFromMemory(".mp3", __resources_music_hipshop_mp3, __resources_music_hipshop_mp3_len); break;
            }
            music.looping = false;
            SetMusicVolume(music, musicVolume);
            UpdateMusicStream(music);
            PlayMusicStream(music);
        }



        if(IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
            debug = !debug;
        }



        BeginDrawing();

            ClearBackground(RAYWHITE);

            textWidth = MeasureText(TextFormat("%i", points), 20);
            DrawText(TextFormat("%i", points), screenWidth/2-textWidth/2, 200, 20, LIGHTGRAY);

            DrawRectangle(0, groundY-50, screenWidth, groundY, LIGHTGRAY);

            // color = #27345F color

            

             // 37 on ground

            if(posY < groundY-r) {
                shadowSize = posY/10;
                DrawEllipse(posX, (state != 3) ? groundY : groundY-20, shadowSize, shadowSize/2, (Color){0, 0, 0, posY > 0 ? posY/3.7 : 0});
            } else {
                shadowSize = 37;
                DrawEllipse(posX, (state != 3) ? posY+r : posY+r-20, shadowSize, shadowSize/2, (Color){0, 0, 0, 100});
            }

            if(prevVelY > 24 && ratTouchingGround(posY, groundY, r)) {
                velY = 0;
                PlaySound(splat);
                state = 3;
            }
            

            if(velY == 0 && !IsMouseButtonDown(MOUSE_BUTTON_LEFT && ratTouchingGround(posY, groundY, r)) && state != 3) state = 0;
            if(velY == 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && pointTouchingRat(posX, posY, r, mouseX, mouseY)) state = 1;
            if(velY != 0 && !ratTouchingGround(posY, groundY, r) && state != 3) state = 2;

            switch (state) {
                case 0: drawRat(posX, posY, 1, txtRat, WHITE); break;
                case 1: drawRat(posX, posY, 1, txtRatHeld, WHITE); break;
                case 2: drawRat(posX, posY, 1, txtRatFall, WHITE); break;
                case 3: drawRat(posX, posY, 1, txtRatLay, WHITE); break;
            }


            if(musicVolume <= .2) {
                DrawRectangleGradientV(10, 0, 10, 50*musicVolume, (Color){0, 100, 0, 255}, (Color){0, 255, 0, 255});
            } else if(musicVolume <= .5) {
                DrawRectangleGradientV(10, 0, 10, 50*musicVolume, (Color){50, 100, 0, 255}, (Color){100, 255, 0, 255});
            } else if(musicVolume <= 1) {
                DrawRectangleGradientV(10, 0, 10, 50*musicVolume, (Color){100, 100, 0, 255}, (Color){255, 255, 0, 255});
            } else if(musicVolume <= 1.5) {
                DrawRectangleGradientV(10, 0, 10, 50*musicVolume, (Color){100, 50, 0, 255}, (Color){255, 200, 0, 255});
            } else if(musicVolume <= 2) {
                DrawRectangleGradientV(10, 0, 10, 50*musicVolume, (Color){100, 0, 0, 255}, (Color){255, 0, 0, 255});
            }

            if(soundVolume <= .2) {
                DrawRectangleGradientV(25, 0, 10, 50*soundVolume, (Color){0, 100, 0, 255}, (Color){0, 255, 0, 255});
            } else if(soundVolume <= .5) {
                DrawRectangleGradientV(25, 0, 10, 50*soundVolume, (Color){50, 100, 0, 255}, (Color){100, 255, 0, 255});
            } else if(soundVolume <= 1) {
                DrawRectangleGradientV(25, 0, 10, 50*soundVolume, (Color){100, 100, 0, 255}, (Color){255, 255, 0, 255});
            } else if(soundVolume <= 1.5) {
                DrawRectangleGradientV(25, 0, 10, 50*soundVolume, (Color){100, 50, 0, 255}, (Color){255, 200, 0, 255});
            } else if(soundVolume <= 2) {
                DrawRectangleGradientV(25, 0, 10, 50*soundVolume, (Color){100, 0, 0, 255}, (Color){255, 0, 0, 255});
            }




            for(int i = exN-1; i > 0; i--) {
                DrawTextureEx(txtExplosion, explosions[i], 0, 1, WHITE);
                if(!explosionLifeTimer.active) startTimer(&explosionLifeTimer, 1);
                if(timerFinished(explosionLifeTimer)) {
                    PlaySound(explode);
                    stopTimer(&explosionLifeTimer);
                    exN --;
                    exS --;
                    explosions = realloc(explosions, exS*sizeof(Vector2));
                }
            }





            if(pointTouchingRat(posX, posY, r, mouseX, mouseY)) {
                if(IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                    cursorState = 2;
                } else {
                    cursorState = 1;
                }
            } else {
                cursorState = 0;
            }
            switch (cursorState) {
                case 0: DrawTextureEx(txtCursor, (Vector2){mouseX, mouseY}, 0.0f, 1, WHITE); break;
                case 1: DrawTextureEx(txtCursorGrab, (Vector2){mouseX, mouseY}, 0.0f, 1, WHITE); break;
                case 2: DrawTextureEx(txtCursorHeld, (Vector2){mouseX, mouseY}, 0.0f, 1, WHITE); break;
            }


            if(debug) {
                drawDebug(posX, posY, r, velX, velY, g, groundY, screenHeight, screenWidth, state, mouseX, mouseY, musicVolume, soundVolume, currentMusic);
                ShowCursor();
            } else {
                HideCursor();
            }

        EndDrawing();
        prevVelY = velY;
    }

    CloseWindow();
    UnloadMusicStream(music);

    free(explosions);

    return 0;
}