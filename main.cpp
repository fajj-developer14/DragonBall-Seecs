#include "raylib.h"
#include <ctime>
#include <assert.h>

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
enum GameState {Running, Defeated, Victory};

struct enemyAttackConfig {
    AttackType attackType;
    float speed;
    int width;
    int height;
    int radius;
    int damage;
};

struct enemyConfig {
    AttackType attackType;
    Vector2 position;  //for rectangles, i am taking this to be the centre of the rectangle, but raylib uses top right
    int width;
    int height;
    int health;
    int attackNum;
    float cooldown;
    bool isActive;
};

class PlayerAttack 
{
    private:
        Vector2 position;
        int radius;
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
            if (position.x > GetScreenWidth() + 50) isActive = false;
        }
        void draw() {
            DrawCircleV(position, radius, ORANGE);
        }
        Circle getCircularHitbox() {
            return Circle{position, radius};
        }
};


class Player {
  private:
    Vector2 position;
    int width = 30;
    int height = 70;
    int speed = 400;     //400 px per second
    int maxHealth = 200;
    int healthRemaining = maxHealth;
    float coolDown = 1.0;
    float timer = 0;
    int attackDamage = 30;
    float attackSpeed = 600;
    int attackRadius = 20;
    PlayerAttack attackPool[10];
    
    public:

    Player() {
        position = {width-20, static_cast<float>(GetScreenHeight()/2)};   //to place the player in the middle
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
        float dt = GetFrameTime();   //get the time duration from the last frame in seconds
        if (timer < coolDown) timer += dt;
        if (IsKeyDown(KEY_W) && (position.y - speed*dt) > 0)  position.y -= speed * dt;
        if (IsKeyDown(KEY_S) && (position.y + speed*dt + height + 1) < GetScreenHeight()) position.y += speed * dt;
        // if (IsKeyDown(KEY_A) && (position.x - speed*dt - radiusX - 1) > 0) position.x -= speed * dt;
        // if (IsKeyDown(KEY_D) && (position.x + speed*dt + radiusX + 1) < GetScreenWidth()) position.x += speed * dt;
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
        DrawRectangleV(position, {width, height}, RED);
        for (int i =0; i < 10; ++i) {
            if (attackPool[i].getIsActive()) {
                attackPool[i].draw();
            }
        }
    }
    void drawHealthBar() {
        float healthPercentage = (healthRemaining / static_cast<float>(maxHealth));
        Rectangle barRectangle = { 20, 20, 100, 20};
        Rectangle healthRec = {20, 20, healthPercentage*100, 20};
        DrawRectangleRounded(barRectangle, 5, 5, GRAY);
        DrawRectangleRounded(healthRec, 5, 5,GREEN);
        DrawRectangleRoundedLines(barRectangle, 5, 5, WHITE);
    }
    void reset() {
        healthRemaining = maxHealth;
        position = {width-20, static_cast<float>(GetScreenHeight()/2)};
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
            DrawCircleV(position, config.radius, RED);
        }
        else {
            DrawRectangle(position.x, position.y, config.width, config.height, BLUE);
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
        enemyAttackConfig dBeam = {deathBeam, 2000, 200, 25, -1, 30};
        enemyAttackConfig kamehamehaWave = {kamehameha, 1500, 150, 25, -1, 20 };
        enemyAttackConfig spiritB = {spiritBall, 1000, -1, -1, 25, 15 };
        enemyAttackConfig configs[3] = {dBeam, kamehamehaWave, spiritB};
        EnemyAttack attackPool[30];
        
        public:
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
                    position = {GetScreenWidth() + 25, GetRandomValue(30, GetScreenHeight() - 30)};
                    attackPool[i].initialize(configs[attackType], position);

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
        int healthRemaining;
        bool isActive;
    public:
        Enemy(enemyConfig c) : config(c) {
            timer = 0;
            isActive = true;
            position = {config.position.x - config.width / 2.0f, config.position.y - config.height / 2.0f}; //adjusting position to match top right corner
            healthRemaining = config.health;
        }
        void Attack(EnemyAttackManager &attackManager) {
            attackManager.spawn(config.attackType, config.attackNum);
        }
        void update(EnemyAttackManager &attackManager) {
            timer += GetFrameTime();
            while (timer > config.cooldown) {
                Attack(attackManager);
                timer -= config.cooldown;
            }
        }
        bool getIsActive() {
            return isActive;
        }

        void draw() {
            Vector2 size = {config.width, config.height};
            DrawRectangleV(position, size, GREEN);
        }
        void drawHealthBar() {
            float healthPercentage = (healthRemaining / static_cast<float>(config.health));
            Vector2 barPos = {position.x - config.width/2.0f, position.y + config.height + 10};
            DrawRectangleV(barPos, {80, 13} ,GRAY);
            DrawRectangleV(barPos,  {healthPercentage*80, 13} ,RED);
            DrawRectangleLines(barPos.x, barPos.y, 80, 13, WHITE);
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
            healthRemaining = config.health;
        }
};

class EnemyManager
{
    private:
        enemyConfig friezaConfig = {deathBeam, {GetScreenWidth()-70, GetScreenHeight() * 0.20f}, 40, 100, 200, 2, 4.0};
        enemyConfig cellConfig = {kamehameha, {GetScreenWidth()-70, GetScreenHeight() * 0.50f}, 40, 100, 100, 1, 0.5};
        enemyConfig buuConfig = {spiritBall, {GetScreenWidth()-70, GetScreenHeight() * 0.80f}, 40, 100, 150, 4, 1.3};
        EnemyAttackManager& attackManager;
        Enemy enemies[3] = {Enemy(friezaConfig), Enemy(cellConfig), Enemy(buuConfig)};
        
        public:
        EnemyManager(EnemyAttackManager& e) : attackManager(e) {}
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

void drawGameOverScreen(int timeSurvived = 0, int enemiesDefeated = 0) {
    DrawRectangle(0, 0,GetScreenWidth(), GetScreenHeight(), GRAY);
    DrawRectangle(400, 300, (GetScreenWidth()-400) / 2, (GetScreenHeight()-300) / 2, ORANGE);
}
   
class Game {
    private:
        int timeSurvived = 0;
        int enemiesDefeated = 0;
        GameState gameState;
        Player player;
        EnemyAttackManager attackManager;
        EnemyManager enemies;
        CollisionManager collision;
        
    public:
        Game(): enemies(attackManager), collision(player, enemies, attackManager) {
            gameState = Running;
        }
        void update() {
            switch (gameState)
            {
            case Running:
                enemies.update();
                player.update();
                collision.playerCollision();
                collision.enemyCollision();
                collision.attackCollision();
                timeSurvived += GetFrameTime();

                if(player.isDead()) {
                    gameState = Defeated;
                    for (int i = 0; i < 3; ++i) {
                        if(!enemies.getEnemies()[i].getIsActive()) ++enemiesDefeated;
                    }
                }
                else if (enemies.areDead()) gameState = Victory;
                break;
            case Defeated:
                if (IsKeyDown(KEY_SPACE)) reset();
            case Victory:
                break;
            default:
                break;
            }
        }
        void draw() {
            BeginDrawing();
            ClearBackground(RAYWHITE);
                    
            DrawText("Dragon Ball SEECS", GetScreenWidth()/2 - 100, 0, 20, DARKBLUE);
            player.draw();
            player.drawHealthBar();
            enemies.draw();
            switch (gameState)
            {
            case Defeated:
                drawGameOverScreen(timeSurvived, enemiesDefeated);
                break;
            case Victory:
                break;
            default:
                break;
            }
            EndDrawing();
        }
        void run() {
            while(!WindowShouldClose()) {
                update();
                draw();
            }
        }
        void reset() {
            enemiesDefeated = 0;
            timeSurvived = 0;
            enemies.reset();
            player.reset();
            attackManager.reset();
            gameState = Running;
        }
};

int main() {
    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);
    Game game;
    SetRandomSeed(time(0)); // seed is fixed for development. will change it later
    game.run();
    
    CloseWindow();
    return 0;
}