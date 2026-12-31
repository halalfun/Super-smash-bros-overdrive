#include <nds.h>
#include <stdio.h>
#include <math.h>

const int SCREEN_W = 256;
const int SCREEN_H = 192;

struct Platform {
    int x, y, w, h;
    bool passThrough;
};

struct Fighter {
    const char* name;
    float x, y;
    float vx, vy;
    int width, height;
    int damage;
    int stocks;
    int jumpsRemaining;
    int facing;
    bool grounded;
    int jumpSquatTimer;
    int landingLagTimer;
    int airdodgeTimer;
    int lCancelWindow;
    bool isAerialAttack;
    bool lCancelSuccess;
    int attackTimer;
    bool isAttacking;
    u16 color;
    float traction;
    float wavedashSpeed;
    float fallSpeed;
};

void drawRect(u16* buffer, int x, int y, int w, int h, u16 color) {
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= SCREEN_H) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= SCREEN_W) continue;
            buffer[py * SCREEN_W + px] = color;
        }
    }
}

bool checkCollision(int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

int main(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16* videoBuffer = bgGetGfxPtr(bg);
    consoleDemoInit();

    Platform stage[4] = {
        {48, 150, 160, 14, false},
        {58, 112, 42, 4, true},
        {156, 112, 42, 4, true},
        {107, 78, 42, 4, true}
    };

    Fighter p1 = {"MARIO", 80, 100, 0, 0, 14, 20, 0, 3, 2, 1, false,
                  0, 0, 0, 0, false, false, 0, false, RGB15(31, 4, 4),
                  0.86f, 4.4f, 0.28f};

    Fighter p2 = {"FOX", 160, 100, 0, 0, 14, 20, 0, 3, 2, -1, false,
                  0, 0, 0, 0, false, false, 0, false, RGB15(28, 16, 4),
                  0.85f, 4.8f, 0.36f};

    const float JUMP_FORCE = -5.4f;
    const float MOVE_SPEED = 2.3f;

    while (1) {
        scanKeys();
        u32 keysDown = keysDown();
        u32 keysHeld = keysHeld();

        if (keysDown & (KEY_L | KEY_R)) p1.lCancelWindow = 7;
        if (p1.lCancelWindow > 0) p1.lCancelWindow--;

        if (p1.landingLagTimer <= 0) {
            if (p1.airdodgeTimer <= 0) {
                if (keysHeld & KEY_LEFT) { p1.vx = -MOVE_SPEED; p1.facing = -1; }
                else if (keysHeld & KEY_RIGHT) { p1.vx = MOVE_SPEED; p1.facing = 1; }
                else if (p1.grounded) p1.vx *= p1.traction;
                else p1.vx *= 0.94f;
            } else if (p1.grounded) {
                p1.vx *= p1.traction;
            }

            if ((keysDown & (KEY_X | KEY_UP)) && p1.jumpsRemaining > 0 && p1.jumpSquatTimer == 0) {
                if (p1.grounded) p1.jumpSquatTimer = 4;
                else { p1.vy = JUMP_FORCE * 0.92f; p1.jumpsRemaining--; }
            }

            if ((keysDown & (KEY_L | KEY_R)) && (p1.jumpSquatTimer > 0 || !p1.grounded) && p1.airdodgeTimer == 0) {
                p1.jumpSquatTimer = 0;
                p1.airdodgeTimer = 14;
                p1.isAttacking = false;
                if (keysHeld & KEY_LEFT) { p1.vx = -p1.wavedashSpeed; p1.vy = 2.8f; }
                else if (keysHeld & KEY_RIGHT) { p1.vx = p1.wavedashSpeed; p1.vy = 2.8f; }
                else { p1.vx = 0; p1.vy = 0; }
            }

            if ((keysDown & KEY_A) && !p1.isAttacking && p1.airdodgeTimer <= 0) {
                p1.isAttacking = true;
                p1.attackTimer = 12;
                p1.isAerialAttack = !p1.grounded;
            }
        } else {
            p1.landingLagTimer--;
            p1.vx *= p1.traction;
            if (p1.landingLagTimer == 0) p1.lCancelSuccess = false;
        }
        if (p1.jumpSquatTimer > 0) {
            p1.jumpSquatTimer--;
            if (p1.jumpSquatTimer == 0) {
                p1.vy = JUMP_FORCE;
                p1.grounded = false;
                p1.jumpsRemaining--;
            }
        }
        if (p1.airdodgeTimer > 0) p1.airdodgeTimer--;

        if (p2.x > p1.x + 25) { p2.vx = -1.5f; p2.facing = -1; }
        else if (p2.x < p1.x - 25) { p2.vx = 1.5f; p2.facing = 1; }
        else {
            p2.vx *= 0.8f;
            if (!p2.isAttacking && (rand() % 35 == 0)) { p2.isAttacking = true; p2.attackTimer = 10; }
        }
        if (p2.y > stage[0].y && p2.jumpsRemaining > 0) { p2.vy = JUMP_FORCE; p2.jumpsRemaining--; }

        Fighter* fighters[2] = {&p1, &p2};
        for (int i = 0; i < 2; i++) {
            Fighter* f = fighters[i];
            f->vy += f->fallSpeed;
            if (i == 0 && !f->grounded && (keysHeld & KEY_DOWN) && f->vy > 0) f->vy += 0.35f;
            f->x += f->vx;
            f->y += f->vy;
            bool wasGrounded = f->grounded;
            f->grounded = false;

            for (int p = 0; p < 4; p++) {
                if (stage[p].passThrough && i == 0 && (keysHeld & KEY_DOWN)) continue;
                if (f->vy >= 0 && f->x + f->width > stage[p].x && f->x < stage[p].x + stage[p].w &&
                    f->y + f->height >= stage[p].y && f->y + f->height <= stage[p].y + 8) {
                    f->y = stage[p].y - f->height;
                    f->vy = 0;
                    f->grounded = true;
                    f->jumpsRemaining = 2;
                    if (!wasGrounded) {
                        if (f->isAerialAttack) {
                            if (f->lCancelWindow > 0) { f->landingLagTimer = 4; f->lCancelSuccess = true; }
                            else { f->landingLagTimer = 10; f->lCancelSuccess = false; }
                            f->isAerialAttack = false;
                            f->isAttacking = false;
                        } else if (f->airdodgeTimer > 0) {
                            f->landingLagTimer = 6;
                            f->airdodgeTimer = 0;
                        }
                    }
                }
            }

            if (f->x < -30 || f->x > SCREEN_W + 30 || f->y > SCREEN_H + 30 || f->y < -50) {
                f->stocks--; f->damage = 0; f->x = 120; f->y = 40; f->vx = 0; f->vy = 0; f->jumpsRemaining = 2;
            }
        }

        if (p1.isAttacking) {
            int hitX = (p1.facing == 1) ? (int)(p1.x + p1.width) : (int)(p1.x - 14);
            if (p1.attackTimer == 9 && checkCollision(hitX, (int)p1.y + 4, 14, 12, (int)p2.x, (int)p2.y, p2.width, p2.height)) {
                p2.damage += 9;
                float kb = 1.9f + (p2.damage * 0.06f);
                p2.vx = p1.facing * kb; p2.vy = -kb * 0.8f;
            }
            p1.attackTimer--;
            if (p1.attackTimer <= 0) { p1.isAttacking = false; p1.isAerialAttack = false; }
        }

        if (p2.isAttacking) {
            int hitX = (p2.facing == 1) ? (int)(p2.x + p2.width) : (int)(p2.x - 14);
            if (p2.attackTimer == 8 && checkCollision(hitX, (int)p2.y + 4, 14, 12, (int)p1.x, (int)p1.y, p1.width, p1.height)) {
                p1.damage += 7;
                float kb = 1.6f + (p1.damage * 0.055f);
                p1.vx = p2.facing * kb; p1.vy = -kb * 0.8f;
            }
            p2.attackTimer--;
            if (p2.attackTimer <= 0) p2.isAttacking = false;
        }

        drawRect(videoBuffer, 0, 0, SCREEN_W, SCREEN_H, RGB15(5, 10, 22));
        for (int p = 0; p < 4; p++) {
            u16 platColor = stage[p].passThrough ? RGB15(20, 22, 28) : RGB15(10, 24, 10);
            drawRect(videoBuffer, stage[p].x, stage[p].y, stage[p].w, stage[p].h, platColor);
        }

        u16 p1DrawColor = p1.color;
        if (p1.lCancelSuccess) p1DrawColor = RGB15(31, 31, 31);
        else if (p1.airdodgeTimer > 0) p1DrawColor = RGB15(15, 28, 31);

        drawRect(videoBuffer, (int)p1.x, (int)p1.y, p1.width, p1.height, p1DrawColor);
        drawRect(videoBuffer, (int)p2.x, (int)p2.y, p2.width, p2.height, p2.color);

        if (p1.isAttacking) {
            int hitX = (p1.facing == 1) ? (int)(p1.x + p1.width) : (int)(p1.x - 14);
            drawRect(videoBuffer, hitX, (int)p1.y + 4, 14, 12, RGB15(31, 31, 0));
        }
        if (p2.isAttacking) {
            int hitX = (p2.facing == 1) ? (int)(p2.x + p2.width) : (int)(p2.x - 14);
            drawRect(videoBuffer, hitX, (int)p2.y + 4, 14, 12, RGB15(31, 31, 0));
        }

        consoleClear();
        iprintf("\x1b[1;1HSUPER SMASH BROS. OVERDRIVE");
        iprintf("\x1b[4;1HP1 %s: %d%% (Stocks: %d)", p1.name, p1.damage, p1.stocks);
        iprintf("\x1b[6;1HP2 %s: %d%% (Stocks: %d)", p2.name, p2.damage, p2.stocks);
        if (p1.lCancelSuccess) iprintf("\x1b[8;1H>> L-CANCEL! <<");
        iprintf("\x1b[11;1HMELEE TECH CONTROLS:");
        iprintf("\x1b[12;1HWavedash: X/Up -> L/R + Left/Right");
        iprintf("\x1b[13;1HL-Cancel: Press L/R right before");
        iprintf("\x1b[14;1H          landing with an aerial!");
        iprintf("\x1b[15;1HFastfall: Hold Down in mid-air");

        if (p1.stocks <= 0 || p2.stocks <= 0) {
            iprintf("\x1b[18;1HGAME! Press START to rematch.");
            if (keysDown & KEY_START) {
                p1.stocks = 3; p1.damage = 0; p1.x = 80; p1.y = 100;
                p2.stocks = 3; p2.damage = 0; p2.x = 160; p2.y = 100;
            }
        }
        swiWaitForVBlank();
    }
    return 0;
}
