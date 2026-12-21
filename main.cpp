#include "raylib.h"
#include "graphics.h"
#include "rlgl.h"
#include <ctime>
#include <assert.h>
#include <fstream>

using namespace std;

struct Circle {
    Vector2 centre;
    float radius;
};

//function to generate random float;
float GetRandomFloat(float min, float max) {
    float scale = static_cast<float>(GetRandomValue(0, 1000000)) / 1000000.0f;
    return min + scale * (max - min);
}

enum AttackType {deathBeam, kamehameha, spiritBall};
enum GameState {MainMenu, Running, Defeated, Victory};

// GUI only: which character's sprites belong to an enemy / attack type
Gfx::Character characterOf(AttackType type) {
    switch (type) {
        case deathBeam:  return Gfx::Frieza;
        case kamehameha: return Gfx::Cell;
        default:         return Gfx::Buu;
    }
}

struct enemyAttackConfig {
    AttackType attackType;
    float speed;
    float width;
    float height;
    float radius;
    int damage;
};

struct enemyConfig {
    AttackType attackType;
    Vector2 position;  //for rectangles, i am taking this to be the centre of the rectangle, but raylib uses top right
    float width;
    float height;
    int health;
    int attackNum;
    float cooldown;
    bool isActive;
};

class PlayerAttack 
{
    private:
        Vector2 position;
        float radius;
        float speed;
        int damage;
        bool isActive = false;
    public:
        void initialize(Vector2 pos, int r, float speedVal, int damageVal) {
            position = pos;
            radius = r;
            speed = speedVal;
            damage = damageVal;
            isActive = true;
        }
        bool getIsActive() {
            return isActive;
        }
        void deActivate() {
            isActive = false;
        }
        void update() {
            position.x += speed * GetFrameTime();
            if (position.x > Gfx::VIRTUAL_W + 50) isActive = false;
        }
        void draw() {
            Gfx::drawPlayerShot(this, position, radius);
        }
        Circle getCircularHitbox() {
            return Circle{position, radius};
        }
};


class Player {
  private:
    Vector2 position;
    float width = 30;
    float height = 70;
    int speed = 520;     //px per second: quick enough to slip between attacks
    int maxHealth = 200;
    int healthRemaining = maxHealth;
    float coolDown = 0.75;  
    float timer = 0;
    int attackDamage = 12;
    float attackSpeed = 1100;
    int attackRadius = 20;
    PlayerAttack attackPool[10];
    
    public:

    Player() {
        position = {width-20.0f, static_cast<float>(Gfx::VIRTUAL_H/2)};   //to place the player in the middle
    }
    void attack() {
        for (int i = 0; i < 10; ++i) {
            if (!attackPool[i].getIsActive()) {
                attackPool[i].initialize({position.x+width+10, position.y+height/2.0f}, attackRadius, attackSpeed, attackDamage);
                break;
            }
        }
    }
    void update() {
        float dt = GetFrameTime();   
        if (timer < coolDown) timer += dt;
        if (IsKeyDown(KEY_W) && (position.y - speed*dt) > 0)  position.y -= speed * dt;
        if (IsKeyDown(KEY_S) && (position.y + speed*dt + height + 1) < Gfx::VIRTUAL_H) position.y += speed * dt;
        // if (IsKeyDown(KEY_A) && (position.x - speed*dt - radiusX - 1) > 0) position.x -= speed * dt;
        // if (IsKeyDown(KEY_D) && (position.x + speed*dt + radiusX + 1) < Gfx::VIRTUAL_W) position.x += speed * dt;
        while (IsKeyDown(KEY_ENTER) && timer >= coolDown) {
            attack();
            timer -= coolDown;
        }
        for (int i =0; i < 10; ++i) {
            if (attackPool[i].getIsActive()) {
                attackPool[i].update();
            }
        }
    }
    Rectangle getRectangularHitbox() {
        return Rectangle{position.x, position.y, width, height};
    }
    void takeDamage(int damage) {
        healthRemaining -= damage;
    }
    int getAttackDamage() {
        return attackDamage;
    }
    bool isDead() {
        return healthRemaining <= 0;
    }
    PlayerAttack* getAttackPool() {
        return attackPool;
    }
    void draw() {
        Gfx::drawCharacter(Gfx::Goku, getRectangularHitbox(), healthRemaining);
        for (int i =0; i < 10; ++i) {
            if (attackPool[i].getIsActive()) {
                attackPool[i].draw();
            }
        }
    }
    void drawHealthBar() {
        Gfx::drawPlayerHealthBar(healthRemaining, maxHealth);
    }
    void reset() {
        healthRemaining = maxHealth;
        position = {width-20.0f, static_cast<float>(Gfx::VIRTUAL_H/2)};
        for (int i = 0; i < 10; ++i) {
            attackPool[i].deActivate();
            timer = 0;
        }
    }
};


class EnemyAttack{
  private:
    Vector2 position;
    enemyAttackConfig config;
    bool isActive;
  public:
    EnemyAttack() {  // empty constructor needed for array 
        isActive = false;
    }
    void initialize(enemyAttackConfig c, Vector2 pos) {
        config = c;
        position = pos;
        isActive = false;
    }
    void activate() {
        isActive = true;
    }
    void deActivate() {
        isActive = false;
    }
    void update() {
        float dt = GetFrameTime();
        position.x -= config.speed * dt;  //change this later as well
        if (position.x < -100) deActivate();
    }
    void draw() {
        if (config.attackType == spiritBall) {
            Gfx::drawEnemyBall(this, characterOf(config.attackType), position, config.radius);
        }
        else {
            Gfx::drawEnemyBeam(this, characterOf(config.attackType), {position.x, position.y, (float)config.width, (float)config.height});
        }
    }
    bool getIsActive() {
        return isActive;
    }
    int getDamage() {
        return config.damage;
    }
    AttackType getAttackType() {
        return config.attackType;
    }
    Rectangle getRectangularHitbox() {
        assert(config.attackType != spiritBall);
        return Rectangle{position.x, position.y, config.width, config.height};
    }
    Circle getCircularHitbox() {
        assert(config.attackType == spiritBall);
        return Circle{position, config.radius};
    }
};

class EnemyAttackManager {
    private:
        // {type, speed (px/s), width, height, radius, damage}
        enemyAttackConfig dBeam = {deathBeam, 1400, 160, 16, -1, 22};               
        enemyAttackConfig kamehamehaWave = {kamehameha, 850, 220, 36, -1, 18 };     
        enemyAttackConfig spiritB = {spiritBall, 520, -1, -1, 22, 10 };             
        enemyAttackConfig configs[3] = {dBeam, kamehamehaWave, spiritB};
        EnemyAttack attackPool[30];
        float speedMultiplier = 1;   
        
        public:
        void setSpeedMultiplier(float m) {
            speedMultiplier = m;
        }
        bool checkCollisionOfAttacks(EnemyAttack& attack1, EnemyAttack& attack2) {
            if(attack1.getAttackType() == spiritBall) {
                Circle circle1 = attack1.getCircularHitbox();
                if (attack2.getAttackType() == spiritBall) {
                    Circle circle2 = attack2.getCircularHitbox();
                    return CheckCollisionCircles(circle1.centre, circle1.radius , circle2.centre, circle2.radius);
                }
            return CheckCollisionCircleRec(circle1.centre, circle1.radius, attack2.getRectangularHitbox());    
            } 
            else if (attack2.getAttackType() == spiritBall) {
                    Circle circle2 = attack2.getCircularHitbox();
                    return CheckCollisionCircleRec(circle2.centre, circle2.radius, attack1.getRectangularHitbox());
                }
            return CheckCollisionRecs(attack1.getRectangularHitbox(), attack2.getRectangularHitbox());
        }

        void spawn(AttackType attackType, int numOfAttacks) {
            int count = 0;
            Vector2 position;
            for(int i = 0; i < 30 && count < numOfAttacks; ++i) {
                bool isUnique = true;
                if (!attackPool[i].getIsActive()) {
                    position = {Gfx::VIRTUAL_W + 25.0f, GetRandomFloat(30.0, Gfx::VIRTUAL_H - 30.0)};
                    enemyAttackConfig config = configs[attackType];
                    config.speed *= speedMultiplier;
                    attackPool[i].initialize(config, position);

                    for (int j = 0; j < 30; ++j) {
                        if (attackPool[j].getIsActive() && checkCollisionOfAttacks(attackPool[i], attackPool[j])) {
                            isUnique = false;
                            break;
                        }
                    }
                    if (isUnique) {
                        attackPool[i].activate();
                        ++count;
                    }
                }
            }
        }
        void update() {
            for(int i = 0; i < 30; ++i) {
                if (attackPool[i].getIsActive()) {
                    attackPool[i].update();
                }
            }
        }
        void draw() {
            for(int i = 0; i < 30; ++i) {
                if (attackPool[i].getIsActive()) {
                    attackPool[i].draw();
                }
            }
        }
        EnemyAttack* getAttackPool() {
            return attackPool;
        }
        void reset() {
            for (int i = 0; i < 30; ++i) {
                attackPool[i].deActivate();
            }
        }

};

class Enemy 
{
    private:
        enemyConfig config;
        Vector2 position;
        float timer;
        float cooldownMultiplier = 1;   // set by Game::levelChange, < 1 means attacking more often
        int healthRemaining;
        bool isActive;
        float baseY;
        float moveTime;
        float slowAmp, slowFreq, fastAmp, fastFreq, phase;

        void randomizeMovement() {
            float screenH = Gfx::VIRTUAL_H;
            slowAmp = GetRandomFloat(0.05f, 0.08f) * screenH;
            slowFreq = GetRandomFloat(0.25f, 0.45f);   // full swings per second
            fastAmp = GetRandomFloat(0.012f, 0.03f) * screenH;
            fastFreq = GetRandomFloat(0.9f, 1.6f);
            phase = GetRandomFloat(0, 2 * PI);
        }
        void move() {
            moveTime += GetFrameTime();
            float y = baseY + slowAmp * sinf(2 * PI * slowFreq * moveTime + phase)
                            + fastAmp * sinf(2 * PI * fastFreq * moveTime + phase * 1.7f);
            float minY = 10, maxY = Gfx::VIRTUAL_H - config.height - 10;
            position.y = y < minY ? minY : (y > maxY ? maxY : y);
        }
    public:
        Enemy(enemyConfig c) : config(c) {
            timer = 0;
            isActive = true;
            position = {config.position.x - config.width / 2.0f, config.position.y - config.height / 2.0f}; //adjusting position to match top right corner
            healthRemaining = config.health;
            baseY = position.y;
            moveTime = 0;
            randomizeMovement();
        }
        void Attack(EnemyAttackManager &attackManager) {
            attackManager.spawn(config.attackType, config.attackNum);
        }

        void setCooldownMultiplier(float m) {
            cooldownMultiplier = m;
        }

        void update(EnemyAttackManager &attackManager) {
            move();
            float cooldown = config.cooldown * cooldownMultiplier;
            timer += GetFrameTime();
            while (timer > cooldown) {
                Attack(attackManager);
                timer -= cooldown;
            }
        }
        bool getIsActive() {
            return isActive;
        }

        void draw() {
            Gfx::drawCharacter(characterOf(config.attackType), getRectangularHitbox(), healthRemaining);
        }
        void drawHealthBar() {
            Gfx::drawEnemyHealthBar(characterOf(config.attackType), getRectangularHitbox(), healthRemaining, config.health);
        }
        Rectangle getRectangularHitbox() {
            return Rectangle{position.x, position.y, config.width, config.height};
        }
        void takeDamage(int damage) {
            healthRemaining -= damage;
            if (healthRemaining <=0 ) {
                isActive = false;
            }
        }
        void reset() {
            isActive = true;
            timer = 0;
            healthRemaining = config.health;
            position.y = baseY;
            moveTime = 0;
            randomizeMovement();
        }
};

class EnemyManager
{
    private:
        // {attack, position, width, height, health, attacks per cycle, cooldown (s)}
        // The first attack comes one cooldown in, so Frieza, Cell and Buu join the fight in that order.
        enemyConfig friezaConfig = {deathBeam, {Gfx::VIRTUAL_W-70.0f, Gfx::VIRTUAL_H * 0.20f}, 40, 100, 240, 1, 1.1};  // one beam, often
        enemyConfig cellConfig = {kamehameha, {Gfx::VIRTUAL_W-70.0f, Gfx::VIRTUAL_H * 0.50f}, 40, 100, 180, 2, 2.4};   // steady pairs
        enemyConfig buuConfig = {spiritBall, {Gfx::VIRTUAL_W-70.0f, Gfx::VIRTUAL_H * 0.80f}, 40, 100, 300, 4, 3.4};    // big bursts, long pauses
        EnemyAttackManager& attackManager;
        Enemy enemies[3] = {Enemy(friezaConfig), Enemy(cellConfig), Enemy(buuConfig)};
        
        public:
        EnemyManager(EnemyAttackManager& e) : attackManager(e) {}

        void setDifficulty(float cooldownMultiplier, float attackSpeedMultiplier) {
            for (int i = 0; i < 3; ++i) {
                enemies[i].setCooldownMultiplier(cooldownMultiplier);
            }
            attackManager.setSpeedMultiplier(attackSpeedMultiplier);
        }

        void update() {
            for (int i = 0; i < 3; ++i) {
                if (enemies[i].getIsActive()) {
                    enemies[i].update(attackManager);
                }
            }
            attackManager.update();
        }
        void draw() {
            for (int i = 0; i < 3; ++i) {
                if (enemies[i].getIsActive()) {
                    enemies[i].draw();
                    enemies[i].drawHealthBar();
                }
            }
            attackManager.draw();
        }
        Enemy* getEnemies() {
            return enemies;
        }
        int enemiesDefeated() {
            int count = 0;
            for (int i = 0; i < 3; ++i) {
                if(!enemies[i].getIsActive()) ++count;
            } 
            return count;
        }
        bool areDead() {
            for (int i =0; i < 3; ++i) {
                if(enemies[i].getIsActive()) return false;
            }
            return true;
        }
        void reset() {
            for (int i = 0; i < 3; ++i) {
                enemies[i].reset();
            }
        }
};

class CollisionManager {
    private:
        Player& player;
        Enemy* enemies;
        EnemyAttack* enemyAttackPool;
        PlayerAttack* playerAttackPool;
    public:
        CollisionManager(Player& p, EnemyManager& enemyM, EnemyAttackManager& enemyAttackM) : player(p) {
            enemyAttackPool = enemyAttackM.getAttackPool();
            playerAttackPool = player.getAttackPool();
            enemies = enemyM.getEnemies();
        }
        void playerCollision() {
            for (int i = 0; i < 30; ++i) {
                bool isColliding = false;
                if (enemyAttackPool[i].getIsActive()) {
                    if (enemyAttackPool[i].getAttackType() == spiritBall) {
                        Circle hitbox = enemyAttackPool[i].getCircularHitbox();
                        isColliding = CheckCollisionCircleRec(hitbox.centre, hitbox.radius, player.getRectangularHitbox());
                    }
                    else {
                        isColliding = CheckCollisionRecs(player.getRectangularHitbox(), enemyAttackPool[i].getRectangularHitbox());
                    }
                }
                if (isColliding) {
                    player.takeDamage(enemyAttackPool[i].getDamage());
                    enemyAttackPool[i].deActivate();
                }
            }
        }
    void enemyCollision() {
        for (int i = 0; i < 10; ++i) {
            if (playerAttackPool[i].getIsActive()) {
                for (int j = 0; j < 3; ++j) {
                    if(enemies[j].getIsActive()) {
                        Circle attackHitbox = playerAttackPool[i].getCircularHitbox();
                        if (CheckCollisionCircleRec(attackHitbox.centre, attackHitbox.radius, enemies[j].getRectangularHitbox())) {
                            enemies[j].takeDamage(player.getAttackDamage());
                            playerAttackPool[i].deActivate();
                        }
                    }
                }
            }
        }
    }
    void attackCollision() {
         for (int i = 0; i < 10; ++i) {
            if (playerAttackPool[i].getIsActive()) {
                for (int j = 0; j < 30; ++j) {
                    bool isColliding = false;
                    Circle pHitbox = playerAttackPool[i].getCircularHitbox();
                    if (enemyAttackPool[j].getIsActive()) {
                        if (enemyAttackPool[j].getAttackType() == spiritBall) {
                            Circle eHitbox = enemyAttackPool[j].getCircularHitbox();
                            isColliding = CheckCollisionCircles(eHitbox.centre, eHitbox.radius, pHitbox.centre, pHitbox.radius);
                        }
                        else {
                            isColliding = CheckCollisionCircleRec(pHitbox.centre, pHitbox.radius, enemyAttackPool[j].getRectangularHitbox());
                        };
                        if (isColliding) {
                            playerAttackPool[i].deActivate();
                            enemyAttackPool[j].deActivate();
                        }
                    }
                }
            }
        }
    }
};

void drawGameOverScreen(float timeSurvived = 0, int enemiesDefeated = 0) {
    Gfx::drawGameOverScreen(timeSurvived, enemiesDefeated);
}
   
class FileHandling {
    private:
        string fileName = "records.txt";
    public:
        FileHandling() {
            fstream file(fileName, ios::out | ios::__noreplace);
            if (!file.is_open()) file.close();
    }
         void appendTime(float time) {
            ofstream file(fileName, ios::app);
            assert(file.is_open());
            file << to_string(time) << endl;
            file.close();
        }
        float getShortestTime() {
            ifstream file(fileName, ios::in);
            float time = 10000, n;
            while(file >> n) {
                if (n < time) time = n;
            }
            file.close();
            if (time == 10000) return 0; //in case the file is empty
            return time;
        }
        float getLongestTime() {
            ifstream file(fileName, ios::in);
            float time = -1, n;
            while(file >> n) {
                if (n > time) time = n;
            }
            file.close();
            if (time == -1) return 0;
            return time;
        }
};

class Game {
    private:
        RenderTexture2D target;   // the fixed-size frame everything is drawn into
        float timeSurvived = 0;
        int enemiesDefeated = 0;
        GameState gameState;
        Player player;
        EnemyAttackManager attackManager;
        EnemyManager enemies;
        CollisionManager collision;
        FileHandling records;
        float longestTime = 0, shortestTime = 0;   // read from the file only when they can change

        void loadRecords() {
            longestTime = records.getLongestTime();
            shortestTime = records.getShortestTime();
        }

        const float levelDuration = 20;
        const int maxLevel = 6;
        const float cooldownStep = 0.9;
        const float attackSpeedStep = 0.06;
        int level = 0;

        void levelChange(int newLevel) {
            level = newLevel;
            enemies.setDifficulty(powf(cooldownStep, level), 1 + attackSpeedStep * level);
        }

        void updateLevel() {
            int newLevel = static_cast<int>(timeSurvived / levelDuration);
            if (newLevel > maxLevel) newLevel = maxLevel;
            if (newLevel != level) levelChange(newLevel);
        }
        
    public:
        Game(): enemies(attackManager), collision(player, enemies, attackManager) {
            gameState = MainMenu;
            loadRecords();
        }
        void update() {
            switch (gameState)
            {
            case MainMenu:
                if (IsKeyPressed(KEY_ENTER) ||
                    (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), Gfx::playButtonRect()))) {
                    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
                    reset();
                }
                break;
            case Running:
                updateLevel();
                enemies.update();
                player.update();
                collision.playerCollision();
                collision.enemyCollision();
                collision.attackCollision();
                timeSurvived += GetFrameTime();

                if(player.isDead() || enemies.areDead()) {
                    gameState = player.isDead() ? Defeated : Victory;
                    if (gameState == Victory) { records.appendTime(timeSurvived); loadRecords(); }
                    enemiesDefeated = enemies.enemiesDefeated();
                }
                break;
            case Defeated:
            case Victory:
                if (IsKeyPressed(KEY_SPACE)) reset();
                else if (IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT)) gameState = MainMenu;
                break;
            default:
                break;
            }
        }
        void draw() {
            BeginTextureMode(target);
            Gfx::frameTarget = &target;
            ClearBackground(BLACK);
            drawFrame();
            Gfx::frameTarget = nullptr;
            EndTextureMode();

            // scale the fixed-size frame to fill the screen, keeping its shape (black bars if the
            // screen is a different shape)
            Rectangle dest = frameRect();
            BeginDrawing();
            ClearBackground(BLACK);
            // Copy the frame with blending off. Semi-transparent drawing (clouds, glows, the HUD
            // panel) lowers the frame's alpha, and blending it onto black would show dark patches
            // and flicker wherever something see-through moves.
            rlDrawRenderBatchActive();
            rlDisableColorBlend();
            DrawTexturePro(target.texture, {0, 0, (float)Gfx::VIRTUAL_W, -(float)Gfx::VIRTUAL_H},
                           dest, {0, 0}, 0, WHITE);
            rlDrawRenderBatchActive();
            rlEnableColorBlend();
            EndDrawing();
        }
        // Where the game frame sits in the window, in window pixels.
        Rectangle frameRect() {
            float sw = (float)GetScreenWidth(), sh = (float)GetScreenHeight();
            float s = fminf(sw / Gfx::VIRTUAL_W, sh / Gfx::VIRTUAL_H);
            float w = Gfx::VIRTUAL_W * s, h = Gfx::VIRTUAL_H * s;
            return {(sw - w) / 2, (sh - h) / 2, w, h};
        }
        void drawFrame() {
            if (gameState == MainMenu) {
                Gfx::drawMainMenu(longestTime, shortestTime);
                return;
            }
            switch (gameState)
            {
            case Running:
                Gfx::beginFrame();
                Gfx::drawArenaBackground();
                BeginMode2D(Gfx::camera());
                player.draw();
                enemies.draw();
                Gfx::drawEffects();
                EndMode2D();
                Gfx::endFrame();
                player.drawHealthBar();
                Gfx::drawHud(timeSurvived, level, maxLevel);
                break;
            case Defeated:
                drawGameOverScreen(timeSurvived, enemiesDefeated);
                break;
            case Victory:
                Gfx::drawVictoryScreen(timeSurvived, enemiesDefeated);
                break;
            default:
                break;
            }
        }
        void run() {
            target = LoadRenderTexture(Gfx::VIRTUAL_W, Gfx::VIRTUAL_H);
            SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
            Gfx::warmHud(maxLevel);
            while(!WindowShouldClose()) {
                // mouse positions come in window pixels; map them back to game coordinates
                Rectangle f = frameRect();
                SetMouseOffset((int)-f.x, (int)-f.y);
                SetMouseScale(Gfx::VIRTUAL_W / f.width, Gfx::VIRTUAL_H / f.height);
                update();
                draw();
            }
        }
        void reset() {
            enemiesDefeated = 0;
            timeSurvived = 0;
            levelChange(0);
            enemies.reset();
            player.reset();
            attackManager.reset();
            Gfx::resetEffects();
            gameState = Running;
        }
};

int main() {
    SetConfigFlags(FLAG_WINDOW_UNDECORATED | FLAG_VSYNC_HINT);   // borderless; vsync stops tearing
    InitWindow(Gfx::VIRTUAL_W, Gfx::VIRTUAL_H, "Dragon Ball: SEECS");

    // fill the whole monitor with a borderless window. The game itself is always drawn at
    // VIRTUAL_W x VIRTUAL_H and scaled up, so it looks the same on every screen size.
    int monitor = GetCurrentMonitor();
    Vector2 monitorPos = GetMonitorPosition(monitor);
    SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
    SetWindowPosition((int)monitorPos.x, (int)monitorPos.y);
    SetTargetFPS(60);
    Gfx::load();
    Game game;
    SetRandomSeed(time(0)); // seed is fixed for development. will change it later
    game.run();

    Gfx::unload();
    CloseWindow();
    return 0;
}