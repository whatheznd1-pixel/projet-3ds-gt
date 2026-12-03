#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define SCREEN_W 400.0f
#define SCREEN_H 240.0f
#define PI 3.14159265f

static C3D_RenderTarget *top;
static C3D_RenderTarget *bottom;
static float carX = 200.0f;
static float speed = 0.0f;
static float distanceTravelled = 0.0f;
static float raceTime = 0.0f;
static int lap = 1;
static bool paused = false;
static bool finished = false;

static void rect(float x, float y, float w, float h, u32 color) {
    C2D_DrawRectSolid(x, y, 0.0f, w, h, color);
}

static void text(float x, float y, float size, u32 color, const char *value) {
    C2D_TextBuf buf = C2D_TextBufNew(256);
    C2D_Text t;
    C2D_TextParse(&t, buf, value);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, size, size, color);
    C2D_TextBufDelete(buf);
}

static float trackCurve(float progress) {
    return sinf(progress * 0.00055f) * 55.0f + sinf(progress * 0.00019f) * 35.0f;
}

static void drawTop(void) {
    C2D_SceneBegin(top);
    rect(0, 0, 400, 240, C2D_Color32(105, 177, 225, 255));
    rect(0, 65, 400, 175, C2D_Color32(54, 133, 63, 255));

    // Horizon and distant scenery
    rect(0, 61, 400, 5, C2D_Color32(220, 226, 218, 255));
    for (int i = 0; i < 8; i++) {
        float x = (float)(i * 57 - 10);
        rect(x, 47 + (i % 3) * 5, 24, 18, C2D_Color32(44, 112, 53, 255));
    }

    // Pseudo-3D road built from perspective scanline strips
    float curve = trackCurve(distanceTravelled);
    for (int y = 75; y < 240; y++) {
        float p = (float)(y - 75) / 165.0f;
        float half = 13.0f + p * 160.0f;
        float center = 200.0f + curve * (1.0f - p);
        float left = center - half;
        float roadW = half * 2.0f;
        u32 road = (((y / 7) & 1) == 0) ? C2D_Color32(72, 72, 76, 255) : C2D_Color32(66, 66, 70, 255);
        rect(left, (float)y, roadW, 1.5f, road);
        float kerbW = 2.0f + p * 5.0f;
        bool red = ((y / 5) & 1) == 0;
        u32 kerb = red ? C2D_Color32(210, 45, 42, 255) : C2D_Color32(235, 235, 235, 255);
        rect(left - kerbW, (float)y, kerbW, 1.5f, kerb);
        rect(left + roadW, (float)y, kerbW, 1.5f, kerb);
        if ((y % 22) < 11) {
            float lineW = 1.0f + p * 2.0f;
            rect(center - lineW * 0.5f, (float)y, lineW, 1.5f, C2D_Color32(235, 235, 220, 210));
        }
    }

    // Player car
    rect(carX - 20, 190, 40, 30, C2D_Color32(12, 14, 19, 255));
    rect(carX - 16, 183, 32, 30, C2D_Color32(20, 85, 180, 255));
    rect(carX - 11, 187, 22, 12, C2D_Color32(125, 185, 218, 255));
    rect(carX - 17, 205, 34, 7, C2D_Color32(15, 42, 88, 255));
    rect(carX - 15, 183, 7, 4, C2D_Color32(240, 240, 240, 255));
    rect(carX + 8, 183, 7, 4, C2D_Color32(240, 240, 240, 255));

    // Race HUD
    rect(7, 7, 128, 48, C2D_Color32(10, 15, 22, 210));
    char line[64];
    snprintf(line, sizeof(line), "VITESSE  %03d km/h", (int)(speed * 2.2f));
    text(14, 12, 0.48f, C2D_Color32(255,255,255,255), line);
    snprintf(line, sizeof(line), "TOUR     %d / 3", lap);
    text(14, 29, 0.48f, C2D_Color32(255,255,255,255), line);

    int mins = (int)raceTime / 60;
    int secs = (int)raceTime % 60;
    int cent = (int)((raceTime - floorf(raceTime)) * 100.0f);
    snprintf(line, sizeof(line), "%02d:%02d.%02d", mins, secs, cent);
    text(285, 12, 0.55f, C2D_Color32(255,255,255,255), line);

    if (paused || finished) {
        rect(75, 90, 250, 58, C2D_Color32(0, 0, 0, 220));
        text(125, 101, 0.75f, C2D_Color32(255,255,255,255), finished ? "COURSE TERMINEE" : "PAUSE");
        text(112, 126, 0.42f, C2D_Color32(220,220,220,255), "START : reprendre / recommencer");
    }
}

static void drawBottom(void) {
    C2D_SceneBegin(bottom);
    rect(0, 0, 320, 240, C2D_Color32(18, 24, 33, 255));
    text(18, 16, 0.72f, C2D_Color32(255,255,255,255), "GT RACING 3DS");
    rect(18, 48, 284, 2, C2D_Color32(65, 105, 155, 255));
    text(18, 64, 0.52f, C2D_Color32(235,235,235,255), "COMMANDES");
    text(18, 88, 0.46f, C2D_Color32(210,220,235,255), "A : accelerer");
    text(18, 108, 0.46f, C2D_Color32(210,220,235,255), "B : freiner");
    text(18, 128, 0.46f, C2D_Color32(210,220,235,255), "Gauche / droite : tourner");
    text(18, 148, 0.46f, C2D_Color32(210,220,235,255), "START : pause");
    text(18, 184, 0.40f, C2D_Color32(150,165,185,255), "Prototype homebrew - version 0.1");
    text(18, 202, 0.40f, C2D_Color32(150,165,185,255), "Circuit original, graphismes provisoires");
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();

        if (down & KEY_START) {
            if (finished) {
                finished = false;
                paused = false;
                speed = 0.0f;
                distanceTravelled = 0.0f;
                raceTime = 0.0f;
                lap = 1;
                carX = 200.0f;
            } else {
                paused = !paused;
            }
        }

        if (!paused && !finished) {
            const float dt = 1.0f / 60.0f;
            if (held & KEY_A) speed += 0.42f;
            else speed -= 0.10f;
            if (held & KEY_B) speed -= 0.75f;
            if (speed < 0.0f) speed = 0.0f;
            if (speed > 150.0f) speed = 150.0f;

            float steer = 0.0f;
            if (held & KEY_LEFT) steer -= 1.0f;
            if (held & KEY_RIGHT) steer += 1.0f;
            carX += steer * (1.5f + speed * 0.035f);
            if (carX < 35.0f) carX = 35.0f;
            if (carX > 365.0f) carX = 365.0f;

            distanceTravelled += speed * dt;
            raceTime += dt;
            if (distanceTravelled >= 1800.0f) {
                distanceTravelled -= 1800.0f;
                lap++;
                if (lap > 3) finished = true;
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        drawTop();
        drawBottom();
        C3D_FrameEnd(0);
    }

    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
