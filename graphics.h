// graphics.h - everything visual for Dragon Ball SEECS.
//
// Textures, sprite frames, animations, hit effects, HUD and the menu / game-over / victory
// screens all live here. Gameplay classes only call in with values they already have
// (hitboxes, health, positions); nothing in this file changes gameplay state.
//
// Sprites: Dragon Ball Z: Supersonic Warriors 2 (DS) sheets in assets/, ripped by Grim.
// Frame rectangles below were measured from those sheets.
#pragma once

#include "raylib.h"
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

namespace Gfx {

enum Character { Goku, Frieza, Cell, Buu, CharacterCount };

// ---------------------------------------------------------------- sprite frames

struct Anim {
    const Rectangle* frames;
    int count;
    float frameTime;   // seconds per frame
    const float* anchorX = nullptr;   // per-frame body centre in sheet pixels (from the frame's left edge);
                                      // keeps the body still when frames differ in width. nullptr = centre
};

// Goku.png
inline const Rectangle gokuIdle[]     = {{27,30,51,53}, {89,31,51,52}, {150,32,51,51}, {89,31,51,52}};
// One-handed ki blast: pull the hand back, then push the open palm out towards the right.
inline const Rectangle gokuAttack[]   = {{40,1169,33,60}, {143,1166,36,68}, {143,1166,36,68}, {143,1166,36,68}};
inline const float     gokuAttackX[]  = {17, 14, 14, 14};
inline const Rectangle gokuBomb[]     = {{949,1404,54,54}, {1012,1402,58,59}};          // Spirit Bomb ball
inline const Rectangle gokuVictory[]  = {{282,2413,30,59}, {331,2413,35,58}, {381,2394,28,75}};
inline const Rectangle gokuKnockedOut = {567,2360,72,27};
inline const Rectangle gokuAura[]     = {{735,1868,109,127}, {860,1869,123,126}};
// Frieza.png
inline const Rectangle friezaIdle[]   = {{27,21,45,64}, {84,21,47,64}, {138,21,46,64}, {84,21,47,64}};
inline const Rectangle friezaAttack[] = {{553,1325,52,63}, {612,1325,50,65}, {670,1325,46,65}, {670,1325,46,65}};
// PerfectCell.png
inline const Rectangle cellIdle[]     = {{42,17,39,80}, {98,16,39,81}, {155,16,39,81}, {98,16,39,81}};
// Kamehameha: crouch and cup both hands at the side, then thrust both palms forward. Same side stance
// in both frames, so the body does not turn.
inline const Rectangle cellAttack[]   = {{333,2311,61,64}, {405,2306,66,67}, {405,2306,66,67}, {405,2306,66,67}};
inline const float     cellAttackX[]  = {34, 40, 40, 40};
// SuperBuu.png
inline const Rectangle buuIdle[]      = {{59,21,26,73}, {101,21,26,73}, {145,22,27,72}, {101,21,26,73}};
// Buu fights from a side stance and only pushes his arm out to fire: both frames share the same body.
inline const Rectangle buuStance[]    = {{55,1316,26,75}};
inline const float     buuStanceX[]   = {14};
inline const Rectangle buuAttack[]    = {{55,1316,26,75}, {97,1316,31,75}, {97,1316,31,75}, {97,1316,31,75}, {55,1316,26,75}};
inline const float     buuAttackX[]   = {14, 8, 8, 8, 14};
inline const Rectangle buuBall        = {978,1455,24,24};                                 // ki ball (spirit ball)
inline const Rectangle explosion[]    = {{550,1341,19,23}, {646,1339,29,27}, {680,1337,30,30}, {714,1336,31,32},
                                         {749,1337,29,31}, {785,1336,32,32}, {824,1336,19,23}};

// A beam is drawn from three pieces of its sheet: the round origin, a stretchable body and the tip.
struct BeamArt { Character sheet; Rectangle head, body, tip; float thickness; Color glow; };
inline const BeamArt deathBeamArt  = {Frieza, {850,1435,62,57}, {916,1455,63,18}, {983,1441,61,47}, 1.5f, {255,80,220,255}};
inline const BeamArt kamehamehaArt = {Cell,   {364,1897,62,62}, {428,1897,64,62}, {494,1897,62,62}, 1.8f, {80,255,140,255}};

struct CharacterArt {
    const char* file;
    const char* name;
    Anim idle;
    Anim attack;
    float height;        // on-screen height of the idle frame, in pixels
    bool facesLeft;      // all sheets face right; enemies are mirrored to face the player
    Color fallback;      // drawn if the sheet failed to load
};

inline const CharacterArt art[CharacterCount] = {
    {"Goku.png",        "GOKU",      {gokuIdle, 4, 0.16f},   {gokuAttack, 4, 0.08f, gokuAttackX}, 86,  false, RED},
    {"Frieza.png",      "FRIEZA",    {friezaIdle, 4, 0.18f}, {friezaAttack, 4, 0.11f}, 118, true,  GREEN},
    {"PerfectCell.png", "CELL",      {cellIdle, 4, 0.17f},   {cellAttack, 4, 0.09f, cellAttackX}, 122, true,  GREEN},
    {"SuperBuu.png",    "MAJIN BUU", {buuStance, 1, 1.0f, buuStanceX}, {buuAttack, 5, 0.07f, buuAttackX}, 118, true,  GREEN},
};

// ---------------------------------------------------------------- loaded resources

inline Texture2D sheets[CharacterCount] = {};
inline Texture2D lookout = {};          // optional Kami's Lookout background
inline Font font = {};
inline bool customFont = false;

inline const char* assetPath(const char* file) {
    return TextFormat("%sassets/%s", GetApplicationDirectory(), file);
}

// Loads a sheet and turns its solid background colour (taken from the top-left pixel) transparent.
inline Texture2D loadSheet(const char* file) {
    Image img = LoadImage(assetPath(file));
    if (img.data == nullptr) return Texture2D{};
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageColorReplace(&img, GetImageColor(img, 0, 0), BLANK);
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    return tex;
}

// Any image in assets/ whose name contains "lookout" or "kami" is used as the Kami's Lookout background.
inline void loadLookout() {
    FilePathList files = LoadDirectoryFiles(TextFormat("%sassets", GetApplicationDirectory()));
    for (unsigned int i = 0; i < files.count && !IsTextureValid(lookout); ++i) {
        const char* name = TextToLower(GetFileName(files.paths[i]));
        if ((TextFindIndex(name, "lookout") >= 0 || TextFindIndex(name, "kami") >= 0) &&
            IsFileExtension(files.paths[i], ".png;.jpg;.jpeg;.bmp")) {
            lookout = LoadTexture(files.paths[i]);
            SetTextureFilter(lookout, TEXTURE_FILTER_BILINEAR);
        }
    }
    UnloadDirectoryFiles(files);
}

inline void load() {
    for (int c = 0; c < CharacterCount; ++c) sheets[c] = loadSheet(art[c].file);
    loadLookout();
    font = LoadFontEx(assetPath("fonts/NotoSans-Bold.ttf"), 128, nullptr, 0);
    customFont = IsFontValid(font) && font.texture.id != 0;
    if (customFont) {
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    } else {
        font = GetFontDefault();
    }
}

inline void clearTextCache();   // defined with the text helpers below

inline void unload() {
    for (int c = 0; c < CharacterCount; ++c) {
        if (IsTextureValid(sheets[c])) UnloadTexture(sheets[c]);
        sheets[c] = Texture2D{};
    }
    if (IsTextureValid(lookout)) UnloadTexture(lookout);
    lookout = Texture2D{};
    clearTextCache();
    if (customFont) UnloadFont(font);
    customFont = false;
}

// ---------------------------------------------------------------- small helpers

// The game always draws at this fixed size into a render texture, which is then scaled to
// fit the real window. That keeps it looking the same on every screen resolution.
constexpr int VIRTUAL_W = 1300, VIRTUAL_H = 731;
inline RenderTexture2D* frameTarget = nullptr;            // set while drawing a frame

inline float W() { return (float)VIRTUAL_W; }
inline float H() { return (float)VIRTUAL_H; }
inline float U() { return H() / 1080.0f; }               // UI scale, 1.0 at 1080p

inline float hash(float n) { float s = sinf(n * 12.9898f) * 43758.5453f; return s - floorf(s); }

inline Color lerpColor(Color a, Color b, float t) {
    return Color{(unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                 (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t)};
}

inline void drawFrame(Character sheet, Rectangle src, Rectangle dest, bool flip, Color tint = WHITE,
                      float rotation = 0, bool centreOrigin = false) {
    if (flip) src.width = -src.width;
    Vector2 origin = {0, 0};
    if (centreOrigin) {
        origin = {dest.width / 2, dest.height / 2};
        dest.x += origin.x;
        dest.y += origin.y;
    }
    DrawTexturePro(sheets[sheet], src, dest, origin, rotation, tint);
}

// ---------------------------------------------------------------- text

inline float spacing(float size) { return customFont ? size * 0.02f : size / 10; }

inline Vector2 measure(const char* t, float size) { return MeasureTextEx(font, t, size, spacing(size)); }

inline void text(const char* t, Vector2 p, float size, Color c) { DrawTextEx(font, t, p, size, spacing(size), c); }

// Outlined text is drawn many times over to build its outline, which is slow on software
// renderers. Each distinct (text, size, colours) is therefore rendered once into a texture
// and drawn from there; alpha and scale are applied when drawing so animation stays cheap.
struct CachedText { RenderTexture2D rt; float pad; Vector2 size; };
inline std::unordered_map<std::string, CachedText> textCache;

inline void clearTextCache() {
    for (auto& kv : textCache) UnloadRenderTexture(kv.second.rt);
    textCache.clear();
}

inline void rawOutlined(const char* t, Vector2 p, float size, Color fill, Color outline, float thick) {
    if (thick > 0)
        for (int i = 0; i < 16; ++i) {
            float a = i * PI / 8;
            text(t, {p.x + cosf(a) * thick, p.y + sinf(a) * thick}, size, outline);
        }
    text(t, p, size, fill);
}

// logo = true: two-tone fill (fill on top, bottom colour on the lower half) plus a drop shadow.
inline const CachedText& cachedText(const char* t, float size, Color fill, Color outline, float thick, bool logo, Color bottom) {
    std::string key = TextFormat("%s|%.1f|%08x|%08x|%.1f|%d|%08x", t, size, ColorToInt(fill), ColorToInt(outline), thick, logo, ColorToInt(bottom));
    auto it = textCache.find(key);
    if (it != textCache.end()) return it->second;

    Vector2 m = measure(t, size);
    float pad = thick * 2.5f + 4;
    CachedText c = {LoadRenderTexture((int)(m.x + pad * 2), (int)(m.y + pad * 2)), pad, m};
    BeginTextureMode(c.rt);
    ClearBackground(BLANK);
    Vector2 p = {pad, pad};
    if (logo) {
        for (int i = 0; i < 16; ++i) {
            float a = i * PI / 8;
            text(t, {p.x + cosf(a) * thick + thick * 0.8f, p.y + sinf(a) * thick + thick * 1.2f}, size, Fade(BLACK, 0.6f));
        }
    }
    rawOutlined(t, p, size, fill, outline, thick);
    if (logo) {
        BeginScissorMode((int)(p.x - thick), (int)(p.y + m.y * 0.56f), (int)(m.x + thick * 2), (int)m.y);
        text(t, p, size, bottom);
        EndScissorMode();
    }
    EndTextureMode();
    if (frameTarget) BeginTextureMode(*frameTarget);     // resume drawing the game frame
    SetTextureFilter(c.rt.texture, TEXTURE_FILTER_BILINEAR);
    return textCache.emplace(key, c).first->second;
}

// Draws cached text with its top-left at p (scale grows from the top centre).
inline void drawCached(const CachedText& c, Vector2 p, float scale, float alpha) {
    float w = c.rt.texture.width, h = c.rt.texture.height;
    float cx = p.x + c.size.x / 2;
    Rectangle dest = {cx - w * scale / 2, p.y - c.pad * scale, w * scale, h * scale};
    DrawTexturePro(c.rt.texture, {0, 0, w, -h}, dest, {0, 0}, 0, Fade(WHITE, alpha));
}

inline void textOutlined(const char* t, Vector2 p, float size, Color fill, Color outline, float thick, float alpha = 1) {
    drawCached(cachedText(t, size, fill, outline, thick, false, BLANK), p, 1, alpha);
}

inline void textCentered(const char* t, float cx, float y, float size, Color fill, Color outline, float thick,
                         float alpha = 1, float scale = 1) {
    const CachedText& c = cachedText(t, size, fill, outline, thick, false, BLANK);
    drawCached(c, {cx - c.size.x / 2, y}, scale, alpha);
}

inline void textLogo(const char* t, float cx, float y, float size, Color top, Color bottom, Color outline, float thick,
                     float alpha = 1, float scale = 1) {
    const CachedText& c = cachedText(t, size, top, outline, thick, true, bottom);
    drawCached(c, {cx - c.size.x / 2, y}, scale, alpha);
}

inline void keyCap(const char* key, float x, float y, float h) {
    float size = h * 0.5f;
    float w = fmaxf(h, measure(key, size).x + h * 0.6f);
    Rectangle r = {x, y, w, h};
    DrawRectangleRounded({r.x, r.y + h * 0.1f, r.width, r.height}, 0.3f, 8, Color{40, 40, 55, 255});
    DrawRectangleRounded(r, 0.3f, 8, Color{235, 235, 240, 255});
    DrawRectangleRounded({r.x + 3, r.y + 3, r.width - 6, r.height * 0.55f}, 0.3f, 8, WHITE);
    DrawRectangleRoundedLinesEx(r, 0.3f, 8, 2, Color{40, 40, 55, 255});
    Vector2 m = measure(key, size);
    text(key, {x + (w - m.x) / 2, y + (h - m.y) / 2}, size, Color{30, 30, 45, 255});
}

// Returns the width used so rows of keys can be laid out.
inline float keyCapWidth(const char* key, float h) { return fmaxf(h, measure(key, h * 0.5f).x + h * 0.6f); }

// ---------------------------------------------------------------- per-character animation state

struct Actor {
    float clock = 0;          // drives the idle loop
    bool attacking = false;
    float attackTime = 0;
    float flash = 0;          // hit flash, counts down
    int lastHealth = -1;
};
inline Actor actors[CharacterCount];

inline void triggerAttack(Character c) {
    actors[c].attacking = true;
    actors[c].attackTime = 0;
}

// Which animation and frame a character is showing right now.
inline const Anim& currentAnim(Character c) { return actors[c].attacking ? art[c].attack : art[c].idle; }
inline int currentFrameIndex(Character c) {
    const Actor& a = actors[c];
    const Anim& an = currentAnim(c);
    if (a.attacking) {
        int i = (int)(a.attackTime / an.frameTime);
        return i < an.count ? i : an.count - 1;
    }
    return (int)(a.clock / an.frameTime) % an.count;
}
inline const Rectangle& currentFrame(Character c) { return currentAnim(c).frames[currentFrameIndex(c)]; }

inline float spriteScale(Character c) { return art[c].height / art[c].idle.frames[0].height; }

// ---------------------------------------------------------------- effects

struct Explosion { Vector2 pos; float size; float t; };
inline std::vector<Explosion> explosions;
inline float shake = 0;

inline void spawnExplosion(Vector2 pos, float size, float delay = 0) {
    explosions.push_back({pos, size, -delay});
}

// Projectiles and enemies are recognised from frame to frame by the address of their object, so
// the renderer can tell when one appears (play the shooter's attack animation) or disappears on
// screen (play an explosion) without the gameplay code having to report anything.
enum TrackKind { PlayerShot, EnemyShot, EnemyBody };
struct Tracked { TrackKind kind; Character owner; Vector2 pos; float size; unsigned frame; };
inline std::unordered_map<const void*, Tracked> tracked;
inline unsigned frameNo = 0;

inline void track(const void* key, TrackKind kind, Character owner, Vector2 pos, float size) {
    auto it = tracked.find(key);
    bool isNew = (it == tracked.end()) || (it->second.frame + 1 < frameNo);
    tracked[key] = {kind, owner, pos, size, frameNo};
    if (isNew && kind != EnemyBody) triggerAttack(owner);
}

inline void onDisappear(const Tracked& t) {
    bool onScreen = t.pos.x > 0 && t.pos.x < W() && t.pos.y > 0 && t.pos.y < H();
    if (!onScreen) return;
    if (t.kind == EnemyBody) {
        for (int i = 0; i < 6; ++i) {
            Vector2 p = {t.pos.x + (hash(i * 3.1f) - 0.5f) * 60, t.pos.y + (hash(i * 7.7f) - 0.5f) * 110};
            spawnExplosion(p, 90 + 50 * hash(i * 1.3f), i * 0.09f);
        }
        shake = 0.35f;
    } else {
        spawnExplosion(t.pos, t.size);
    }
}

inline void resetEffects() {
    tracked.clear();
    explosions.clear();
    shake = 0;
    for (Actor& a : actors) a = Actor{};
}

// Call once per gameplay frame, before anything is drawn.
inline void beginFrame() {
    ++frameNo;
    float dt = GetFrameTime();
    for (int c = 0; c < CharacterCount; ++c) {
        Actor& a = actors[c];
        a.clock += dt;
        if (a.flash > 0) a.flash -= dt;
        if (a.attacking) {
            a.attackTime += dt;
            const Anim& at = art[c].attack;
            if (a.attackTime >= at.count * at.frameTime + 0.12f) a.attacking = false;   // short hold, then idle
        }
    }
    if (shake > 0) shake -= dt;
}

// Call once per gameplay frame, after everything is drawn.
inline void endFrame() {
    for (auto it = tracked.begin(); it != tracked.end();) {
        if (it->second.frame != frameNo) {
            onDisappear(it->second);
            it = tracked.erase(it);
        } else {
            ++it;
        }
    }
}

// Small camera shake used while drawing the battlefield.
inline Camera2D camera() {
    Camera2D cam = {};
    cam.zoom = 1;
    if (shake > 0) {
        float k = shake * 18;
        cam.offset = {(hash(GetTime() * 91) - 0.5f) * k, (hash(GetTime() * 57) - 0.5f) * k};
    }
    return cam;
}

inline void drawEffects() {
    float dt = GetFrameTime();
    const int n = sizeof(explosion) / sizeof(explosion[0]);
    const float ft = 0.05f;
    for (auto it = explosions.begin(); it != explosions.end();) {
        it->t += dt;
        if (it->t >= n * ft) { it = explosions.erase(it); continue; }
        if (it->t >= 0) {
            const Rectangle& f = explosion[(int)(it->t / ft)];
            float s = it->size / 32.0f;
            DrawCircleGradient(it->pos, it->size * 0.6f, Fade(Color{255, 220, 120, 255}, 0.35f * (1 - it->t / (n * ft))), Fade(ORANGE, 0));
            drawFrame(Buu, f, {it->pos.x - f.width * s / 2, it->pos.y - f.height * s / 2, f.width * s, f.height * s}, false);
        }
        ++it;
    }
}

// ---------------------------------------------------------------- characters

// Draws a character over its gameplay hitbox: idle sprite vertically centred on the hitbox,
// other frames share the same foot line so the character does not jump between frames.
inline void drawCharacter(Character c, Rectangle hitbox, int health) {
    Actor& a = actors[c];
    if (a.lastHealth >= 0 && health < a.lastHealth) {
        a.flash = 0.18f;
        if (c == Goku) shake = 0.2f;
    }
    a.lastHealth = health;

    float cx = hitbox.x + hitbox.width / 2;
    float cy = hitbox.y + hitbox.height / 2;
    if (c != Goku) track(&actors[c], EnemyBody, c, {cx, cy}, 120);

    if (!IsTextureValid(sheets[c])) { DrawRectangleRec(hitbox, art[c].fallback); return; }

    float s = spriteScale(c);
    const Rectangle& idle0 = art[c].idle.frames[0];
    if (c == Goku) cx = fmaxf(cx, idle0.width * s / 2 + 4);       // keep the wide stance on screen
    float feet = cy + art[c].height / 2;

    const Rectangle& f = currentFrame(c);
    const Anim& an = currentAnim(c);
    float anchor = an.anchorX ? an.anchorX[currentFrameIndex(c)] : f.width / 2;
    if (art[c].facesLeft) anchor = f.width - anchor;           // mirrored on screen
    Rectangle dest = {cx - anchor * s, feet - f.height * s, f.width * s, f.height * s};

    // soft ki glow behind the fighter
    Color glow = (c == Goku) ? Color{255, 230, 120, 255} : Color{200, 120, 255, 255};
    DrawCircleGradient({cx, cy}, art[c].height * 0.55f, Fade(glow, 0.18f), Fade(glow, 0));

    drawFrame(c, f, dest, art[c].facesLeft);
    if (a.flash > 0) {
        BeginBlendMode(BLEND_ADDITIVE);
        drawFrame(c, f, dest, art[c].facesLeft, Fade(Color{255, 90, 90, 255}, a.flash / 0.18f));
        EndBlendMode();
    }
}

// ---------------------------------------------------------------- projectiles

inline void drawPlayerShot(const void* key, Vector2 centre, float radius) {
    track(key, PlayerShot, Goku, centre, radius * 3);
    if (!IsTextureValid(sheets[Goku])) { DrawCircleV(centre, radius, ORANGE); return; }
    float t = (float)GetTime();
    DrawCircleGradient(centre, radius * 2.0f, Fade(Color{120, 220, 255, 255}, 0.45f), Fade(SKYBLUE, 0));
    const Rectangle& f = gokuBomb[(int)(t * 12) % 2];
    float d = radius * 2 * 1.45f * (1 + 0.05f * sinf(t * 25));
    drawFrame(Goku, f, {centre.x - d / 2, centre.y - d / 2, d, d}, false, WHITE, t * 120, true);
}

inline void drawEnemyBall(const void* key, Character owner, Vector2 centre, float radius) {
    track(key, EnemyShot, owner, centre, radius * 3);
    if (!IsTextureValid(sheets[Buu])) { DrawCircleV(centre, radius, RED); return; }
    float t = (float)GetTime();
    float pulse = 1 + 0.08f * sinf(t * 20 + centre.y);
    DrawCircleGradient(centre, radius * 2.0f * pulse, Fade(Color{255, 120, 190, 255}, 0.5f), Fade(Color{255, 60, 160, 255}, 0));
    float d = radius * 2 * 1.35f * pulse;
    DrawCircleGradient(centre, radius * 1.05f * pulse, Color{255, 90, 170, 255}, Fade(Color{200, 20, 120, 255}, 0));
    drawFrame(Buu, buuBall, {centre.x - d / 2, centre.y - d / 2, d, d}, false, Color{255, 140, 210, 255}, t * 200, true);
}

// Beam travelling to the left: tip at the leading (left) edge of the hitbox, origin blob at the back.
inline void drawEnemyBeam(const void* key, Character owner, Rectangle r) {
    const BeamArt& b = (owner == Frieza) ? deathBeamArt : kamehamehaArt;
    float cy = r.y + r.height / 2;
    track(key, EnemyShot, owner, {r.x + r.height, cy}, r.height * 2.8f);
    if (!IsTextureValid(sheets[b.sheet])) { DrawRectangleRec(r, BLUE); return; }

    float t = (float)GetTime();
    float h = r.height * b.thickness * (1 + 0.07f * sinf(t * 35 + r.y));
    float s = h / b.head.height;
    float tipW = b.tip.width * s, headW = b.head.width * s;
    float bodyW = r.width - tipW - headW;
    if (bodyW < 0) { float k = r.width / (tipW + headW); tipW *= k; headW *= k; bodyW = 0; }

    DrawRectangleRounded({r.x, cy - h * 0.45f, r.width, h * 0.9f}, 1, 8, Fade(b.glow, 0.18f));
    Rectangle tip  = {r.x, cy - b.tip.height * s / 2, tipW, b.tip.height * s};
    Rectangle body = {r.x + tipW - 2, cy - b.body.height * s / 2, bodyW + 4, b.body.height * s};
    Rectangle head = {r.x + tipW + bodyW, cy - b.head.height * s / 2, headW, b.head.height * s};
    drawFrame(b.sheet, b.body, body, true);
    drawFrame(b.sheet, b.tip, tip, true);
    drawFrame(b.sheet, b.head, head, true);
}

// ---------------------------------------------------------------- HUD

inline void drawPlayerHealthBar(int health, int maxHealth) {
    float u = fmaxf(U(), 0.7f);
    float pct = health / (float)maxHealth;
    if (pct < 0) pct = 0;
    Rectangle panel = {130 * u, 14 * u, 400 * u, 78 * u};     // clear of Goku, who flies along the left edge
    DrawRectangleRounded(panel, 0.25f, 8, Fade(Color{10, 10, 30, 255}, 0.65f));
    DrawRectangleRoundedLinesEx(panel, 0.25f, 8, 2, Fade(Color{255, 200, 80, 255}, 0.8f));

    textOutlined(art[Goku].name, {panel.x + 16 * u, panel.y + 6 * u}, 30 * u, Color{255, 170, 40, 255}, Color{60, 20, 0, 255}, 2.5f * u);
    const char* hp = TextFormat("%d / %d", health < 0 ? 0 : health, maxHealth);
    Vector2 m = measure(hp, 20 * u);
    text(hp, {panel.x + panel.width - 16 * u - m.x, panel.y + 12 * u}, 20 * u, RAYWHITE);

    Rectangle bar = {panel.x + 16 * u, panel.y + 44 * u, panel.width - 32 * u, 20 * u};
    Color fill = pct > 0.5f ? lerpColor(Color{250, 220, 40, 255}, Color{60, 220, 90, 255}, (pct - 0.5f) * 2)
                            : lerpColor(Color{230, 40, 40, 255}, Color{250, 220, 40, 255}, pct * 2);
    DrawRectangleRounded(bar, 0.5f, 8, Color{40, 20, 20, 255});
    if (pct > 0) {
        Rectangle f = {bar.x, bar.y, bar.width * pct, bar.height};
        DrawRectangleRounded(f, 0.5f, 8, fill);
        DrawRectangleRounded({f.x + 4, f.y + 3, fmaxf(f.width - 8, 0), f.height * 0.3f}, 0.5f, 8, Fade(WHITE, 0.45f));
    }
    DrawRectangleRoundedLinesEx(bar, 0.5f, 8, 2, Color{20, 10, 10, 255});
}

inline void drawEnemyHealthBar(Character c, Rectangle hitbox, int health, int maxHealth) {
    float pct = health / (float)maxHealth;
    if (pct < 0) pct = 0;
    float cx = hitbox.x + hitbox.width / 2;
    float top = hitbox.y + hitbox.height / 2 - art[c].height / 2;
    float w = 100, h = 10;
    float y = fmaxf(top - 16, 24);
    Rectangle bar = {cx - w / 2, y, w, h};
    if (bar.x + w > W() - 6) bar.x = W() - 6 - w;
    textCentered(art[c].name, bar.x + w / 2, y - 20, 17, RAYWHITE, Color{40, 0, 40, 255}, 2);
    DrawRectangleRec(bar, Color{40, 10, 20, 230});
    DrawRectangleRec({bar.x, bar.y, w * pct, h}, Color{235, 50, 70, 255});
    DrawRectangleRec({bar.x, bar.y, w * pct, h * 0.35f}, Fade(WHITE, 0.35f));
    DrawRectangleLinesEx(bar, 1.5f, Color{255, 230, 230, 255});
}

inline const char* formatTime(float seconds) {
    int s = (int)seconds;
    return TextFormat("%02d:%02d", s / 60, s % 60);
}

inline void drawHud(float timeSurvived, int level = 0, int maxLevel = 0) {
    float u = fmaxf(U(), 0.7f);
    textCentered("DRAGON BALL SEECS", W() / 2, 10 * u, 26 * u, Color{255, 200, 40, 255}, Color{90, 20, 0, 255}, 2.5f * u);
    // The timer is built from one cached texture per character, so no new texture has to be
    // made every second (making one mid-frame stalls the GPU and caused flicker and hitches).
    {
        const char* t = formatTime(timeSurvived);
        float size = 34 * u, thick = 3 * u, total = 0;
        const CachedText* glyphs[16];
        int n = 0;
        for (const char* ch = t; *ch && n < 16; ++ch, ++n) {
            char one[2] = {*ch, 0};
            glyphs[n] = &cachedText(one, size, RAYWHITE, Color{10, 10, 30, 255}, thick, false, BLANK);
            total += glyphs[n]->size.x + spacing(size);
        }
        total -= spacing(size);
        float x = W() / 2 - total / 2;
        for (int i = 0; i < n; ++i) {
            drawCached(*glyphs[i], {x, 42 * u}, 1, 1);
            x += glyphs[i]->size.x + spacing(size);
        }
    }
    const char* lv = level >= maxLevel ? TextFormat("ENEMY POWER  LV %d  MAX", level + 1) : TextFormat("ENEMY POWER  LV %d", level + 1);
    Color c = level >= maxLevel ? Color{255, 90, 90, 255} : Color{255, 200, 40, 255};
    textCentered(lv, W() / 2, 80 * u, 18 * u, c, Color{10, 10, 30, 255}, 2 * u);
}

// Builds every HUD text texture up front (call once after load, outside of any drawing) so
// none has to be created in the middle of a game frame.
inline void warmHud(int maxLevel) {
    float u = fmaxf(U(), 0.7f);
    const char* chars = "0123456789:";
    for (const char* ch = chars; *ch; ++ch) {
        char one[2] = {*ch, 0};
        cachedText(one, 34 * u, RAYWHITE, Color{10, 10, 30, 255}, 3 * u, false, BLANK);
    }
    cachedText("DRAGON BALL SEECS", 26 * u, Color{255, 200, 40, 255}, Color{90, 20, 0, 255}, 2.5f * u, false, BLANK);
    cachedText(art[Goku].name, 30 * u, Color{255, 170, 40, 255}, Color{60, 20, 0, 255}, 2.5f * u, false, BLANK);
    for (int lv = 0; lv <= maxLevel; ++lv) {
        const char* t = lv >= maxLevel ? TextFormat("ENEMY POWER  LV %d  MAX", lv + 1) : TextFormat("ENEMY POWER  LV %d", lv + 1);
        Color c = lv >= maxLevel ? Color{255, 90, 90, 255} : Color{255, 200, 40, 255};
        cachedText(t, 18 * u, c, Color{10, 10, 30, 255}, 2 * u, false, BLANK);
    }
    for (int c = Frieza; c < CharacterCount; ++c)
        cachedText(art[c].name, 17, RAYWHITE, Color{40, 0, 40, 255}, 2, false, BLANK);
}

// ---------------------------------------------------------------- backgrounds

inline void drawCover(Texture2D t, Color tint) {
    float s = fmaxf(W() / t.width, H() / t.height);
    float w = t.width * s, h = t.height * s;
    DrawTexturePro(t, {0, 0, (float)t.width, (float)t.height}, {(W() - w) / 2, (H() - h) / 2, w, h}, {0, 0}, 0, tint);
}

inline void drawCloud(float x, float y, float s, float alpha) {
    Color c = Fade(WHITE, alpha);
    DrawEllipse((int)x, (int)y, 90 * s, 28 * s, c);
    DrawCircle((int)(x - 40 * s), (int)(y - 10 * s), 34 * s, c);
    DrawCircle((int)(x + 10 * s), (int)(y - 24 * s), 44 * s, c);
    DrawCircle((int)(x + 55 * s), (int)(y - 6 * s), 30 * s, c);
}

// Procedural Dragon Ball sky: used when no Kami's Lookout image is in assets/.
inline void drawSky(float speed) {
    DrawRectangleGradientV(0, 0, (int)W(), (int)H(), Color{25, 70, 170, 255}, Color{140, 200, 250, 255});
    DrawCircleGradient({W() * 0.82f, H() * 0.16f}, H() * 0.22f, Fade(Color{255, 250, 220, 255}, 0.55f), Fade(WHITE, 0));
    float t = (float)GetTime();
    for (int layer = 0; layer < 2; ++layer) {
        for (int i = 0; i < 7; ++i) {
            float s = (layer ? 1.4f : 0.8f) * U() * (0.8f + 0.5f * hash(i + layer * 10));
            float span = W() + 400;
            float x = fmodf(hash(i * 3.7f + layer) * span - t * speed * (layer ? 60 : 25), span);
            if (x < 0) x += span;
            float y = H() * (0.12f + 0.75f * hash(i * 5.3f + layer * 2));
            drawCloud(x - 200, y, s, layer ? 0.55f : 0.3f);
        }
    }
}

inline void drawArenaBackground() {
    if (IsTextureValid(lookout)) {
        drawCover(lookout, WHITE);
        DrawRectangle(0, 0, (int)W(), (int)H(), Fade(Color{0, 0, 30, 255}, 0.35f));
    } else {
        drawSky(1.0f);
    }
    // faint speed lines give a sense of flight
    float t = (float)GetTime();
    for (int i = 0; i < 14; ++i) {
        float y = H() * hash(i * 9.1f);
        float len = 80 + 160 * hash(i * 2.3f);
        float x = W() - fmodf(t * (500 + 400 * hash(i)) + hash(i * 4.4f) * W(), W() + len);
        DrawLineEx({x, y}, {x + len, y}, 2, Fade(WHITE, 0.12f));
    }
}

// Stateless drifting particles (sparks, embers, glitter).
inline void drawParticles(int count, float speed, Color c, float size, bool rise) {
    float t = (float)GetTime();
    for (int i = 0; i < count; ++i) {
        float x = W() * hash(i * 1.7f) + sinf(t * (0.5f + hash(i)) + i) * 20;
        float travel = fmodf(t * speed * (0.5f + hash(i * 2.9f)) + hash(i * 6.1f) * (H() + 40), H() + 40);
        float y = rise ? H() + 20 - travel : travel - 20;
        float r = size * (0.5f + hash(i * 4.2f)) * U();
        DrawCircleGradient({x, y}, r * 3, Fade(c, 0.25f), Fade(c, 0));
        DrawCircleV({x, y}, r, Fade(WHITE, 0.8f));
    }
}

// ---------------------------------------------------------------- screens

inline int currentScreen = -1;
inline float screenTime = 0;
inline void screenTick(int id) {
    if (id != currentScreen) { currentScreen = id; screenTime = 0; }
    else screenTime += GetFrameTime();
}

// Glowing ki orb used to frame the title.
inline void drawEnergyOrb(Vector2 c, float r, float t) {
    float pulse = 1 + 0.08f * sinf(t * 4);
    DrawCircleGradient(c, r * 1.9f * pulse, Fade(Color{255, 200, 60, 255}, 0.45f), Fade(ORANGE, 0));
    DrawCircleGradient(c, r * pulse, Color{255, 255, 230, 255}, Color{255, 170, 30, 255});
    DrawRing(c, r * pulse - 2, r * pulse + 1, 0, 360, 36, Fade(Color{255, 120, 0, 255}, 0.8f));
}

inline Rectangle playButtonRect() {
    float u = fmaxf(U(), 0.7f);
    float w = 400 * u, h = 92 * u;
    return {W() / 2 - w / 2, H() * 0.50f, w, h};
}

// Draws a character sprite standing with its feet at `feet`, scaled to `height` pixels.
inline void drawStanding(Character c, const Rectangle& f, Vector2 feet, float height, bool flip) {
    if (!IsTextureValid(sheets[c])) return;
    float s = height / art[c].idle.frames[0].height;
    drawFrame(c, f, {feet.x - f.width * s / 2, feet.y - f.height * s, f.width * s, f.height * s}, flip);
}

inline void drawMainMenu(float longestTime = 0, float shortestTime = 0) {
    screenTick(0);
    float u = U();
    float t = (float)GetTime();

    if (IsTextureValid(lookout)) {
        drawCover(lookout, WHITE);
        DrawRectangleGradientV(0, 0, (int)W(), (int)(H() * 0.4f), Fade(BLACK, 0.55f), Fade(BLACK, 0));
    } else {
        drawSky(0.6f);
    }
    DrawRectangleGradientV(0, (int)(H() * 0.55f), (int)W(), (int)(H() * 0.45f + 1), Fade(BLACK, 0), Fade(Color{10, 0, 20, 255}, 0.8f));
    drawParticles(40, 60, Color{255, 210, 90, 255}, 2.2f, true);

    // fighters: Goku on the left, the villains on the right, all idling
    float ground = H() * 0.93f;
    float big = H() * 0.32f;
    const float idleTime = 0.18f;
    int fi = (int)(t / idleTime) % 4;
    DrawCircleGradient({W() * 0.17f, ground - big * 0.5f}, big * 0.8f, Fade(Color{255, 220, 90, 255}, 0.35f), Fade(ORANGE, 0));
    drawStanding(Goku, gokuIdle[fi], {W() * 0.17f, ground}, big, false);
    drawStanding(Buu, buuIdle[fi], {W() * 0.70f, ground - big * 0.05f}, big * 0.85f, true);
    drawStanding(Frieza, friezaIdle[fi], {W() * 0.79f, ground + big * 0.02f}, big * 0.9f, true);
    drawStanding(Cell, cellIdle[fi], {W() * 0.89f, ground}, big * 0.98f, true);

    // title
    float titleY = H() * 0.08f;
    float titleSize = 150 * u;
    textLogo("DRAGON BALL", W() / 2, titleY, titleSize, Color{255, 230, 60, 255}, Color{255, 120, 10, 255}, Color{70, 15, 0, 255}, 7 * u);
    Vector2 tm = measure("DRAGON BALL", titleSize);
    float bob = sinf(t * 2) * 6 * u;
    drawEnergyOrb({W() / 2 - tm.x / 2 - 70 * u, titleY + titleSize * 0.55f + bob}, 34 * u, t);
    drawEnergyOrb({W() / 2 + tm.x / 2 + 70 * u, titleY + titleSize * 0.55f - bob}, 34 * u, t + 1.5f);

    float subY = titleY + titleSize * 1.05f;
    Vector2 sm = measure("SEECS", 84 * u);
    Rectangle ribbon = {W() / 2 - sm.x / 2 - 50 * u, subY + 6 * u, sm.x + 100 * u, 84 * u};
    DrawRectangleRounded({ribbon.x + 6 * u, ribbon.y + 8 * u, ribbon.width, ribbon.height}, 0.3f, 8, Fade(BLACK, 0.5f));
    DrawRectangleRounded(ribbon, 0.3f, 8, Color{200, 20, 30, 255});
    DrawRectangleRoundedLinesEx(ribbon, 0.3f, 8, 4 * u, Color{255, 220, 120, 255});
    textCentered("SEECS", W() / 2, subY, 84 * u, WHITE, Color{90, 0, 0, 255}, 4 * u);
    textCentered("SURVIVE THE VILLAINS OF DRAGON BALL Z", W() / 2, ribbon.y + ribbon.height + 16 * u, 26 * u,
                 RAYWHITE, Color{20, 10, 40, 255}, 2.5f * u);

    // PLAY GAME button
    Rectangle b = playButtonRect();
    bool hover = CheckCollisionPointRec(GetMousePosition(), b);
    float grow = hover ? 1.06f : 1.0f + 0.02f * sinf(t * 4);
    Rectangle r = {b.x - b.width * (grow - 1) / 2, b.y - b.height * (grow - 1) / 2, b.width * grow, b.height * grow};
    float glowA = 0.35f + 0.25f * sinf(t * 4);
    DrawRectangleRounded({r.x - 14 * u, r.y - 14 * u, r.width + 28 * u, r.height + 28 * u}, 0.6f, 12, Fade(Color{255, 170, 30, 255}, glowA * 0.5f));
    DrawRectangleRounded({r.x + 5 * u, r.y + 8 * u, r.width, r.height}, 0.45f, 12, Fade(BLACK, 0.5f));
    DrawRectangleRounded(r, 0.45f, 12, hover ? Color{255, 120, 0, 255} : Color{240, 95, 0, 255});
    DrawRectangleRounded({r.x + 6 * u, r.y + 5 * u, r.width - 12 * u, r.height * 0.48f}, 0.45f, 12, hover ? Color{255, 200, 70, 255} : Color{255, 170, 40, 255});
    DrawRectangleRoundedLinesEx(r, 0.45f, 12, 4 * u, hover ? WHITE : Color{255, 240, 200, 255});
    // The label is cached at one fixed size and scaled when drawn. Passing the pulsing size to the
    // cache made a new render texture every frame, which made the menu flicker black.
    float ps = 52 * u;
    const CachedText& pt = cachedText("PLAY GAME", ps, WHITE, Color{110, 20, 0, 255}, 4 * u, false, BLANK);
    float py = r.y + r.height / 2 - pt.size.y * grow / 2;
    drawCached(pt, {r.x + (r.width - pt.size.x) / 2, py}, grow, 1);
    static bool pointing = false;                       // only tell the OS when the cursor changes
    if (hover != pointing) {
        SetMouseCursor(hover ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        pointing = hover;
    }

    // controls panel
    float kh = 46 * u;
    float rowGap = 58 * u;
    Rectangle panel = {W() / 2 - 300 * u, b.y + b.height + 40 * u, 600 * u, 3 * rowGap + 72 * u};
    DrawRectangleRounded(panel, 0.15f, 10, Fade(Color{10, 10, 35, 255}, 0.75f));
    DrawRectangleRoundedLinesEx(panel, 0.15f, 10, 2.5f * u, Fade(Color{255, 200, 80, 255}, 0.9f));
    textCentered("CONTROLS", W() / 2, panel.y + 12 * u, 28 * u, Color{255, 200, 40, 255}, Color{60, 20, 0, 255}, 2 * u);
    const char* keys[3] = {"W", "S", "ENTER"};
    const char* what[3] = {"Press W to move up", "Press S to move down", "Press ENTER to attack"};
    for (int i = 0; i < 3; ++i) {
        float y = panel.y + 56 * u + i * rowGap;
        float x = panel.x + 60 * u;
        keyCap(keys[i], x, y, kh);
        text(what[i], {x + 150 * u, y + (kh - 30 * u) / 2}, 30 * u, RAYWHITE);
    }

    // victory times, read from records.txt
    std::string longest = formatTime(longestTime);
    std::string shortest = formatTime(shortestTime);
    textCentered(TextFormat("LONGEST VICTORY  %s     SHORTEST VICTORY  %s", longest.c_str(), shortest.c_str()),
                 W() / 2, panel.y + panel.height + 24 * u, 28 * u, Color{255, 220, 120, 255}, Color{20, 10, 0, 255}, 2.5f * u);

    float blink = 0.75f + 0.25f * sinf(t * 5);
    textCentered("PRESS ENTER OR CLICK PLAY GAME", W() / 2, H() - 46 * u, 26 * u, Color{255, 235, 160, 255}, Color{40, 10, 0, 255}, 3 * u, blink);
}

inline void drawStatsPanel(float y, float timeSurvived, int enemiesDefeated, Color accent) {
    float u = U();
    Rectangle p = {W() / 2 - 320 * u, y, 640 * u, 150 * u};
    DrawRectangleRounded(p, 0.2f, 10, Fade(Color{8, 8, 20, 255}, 0.8f));
    DrawRectangleRoundedLinesEx(p, 0.2f, 10, 3 * u, accent);
    DrawLineEx({W() / 2, p.y + 24 * u}, {W() / 2, p.y + p.height - 24 * u}, 2 * u, Fade(accent, 0.6f));
    float colL = p.x + p.width * 0.25f, colR = p.x + p.width * 0.75f;
    textCentered("SURVIVAL TIME", colL, p.y + 22 * u, 26 * u, Fade(RAYWHITE, 0.85f), BLANK, 0);
    textCentered(formatTime(timeSurvived), colL, p.y + 58 * u, 64 * u, accent, Color{20, 10, 0, 255}, 3 * u);
    textCentered("ENEMIES DEFEATED", colR, p.y + 22 * u, 26 * u, Fade(RAYWHITE, 0.85f), BLANK, 0);
    textCentered(TextFormat("%d / 3", enemiesDefeated), colR, p.y + 58 * u, 64 * u, accent, Color{20, 10, 0, 255}, 3 * u);
}

inline void drawEndInstructions(float y) {
    float u = U();
    float kh = 50 * u, gap = 18 * u, size = 30 * u;
    const char* k1 = "SPACE"; const char* l1 = "Replay";
    const char* k2 = "SHIFT"; const char* l2 = "Main Menu";
    float w1 = keyCapWidth(k1, kh) + gap + measure(l1, size).x;
    float w2 = keyCapWidth(k2, kh) + gap + measure(l2, size).x;
    float sep = 80 * u;
    float x = W() / 2 - (w1 + sep + w2) / 2;
    keyCap(k1, x, y, kh);
    textOutlined(l1, {x + keyCapWidth(k1, kh) + gap, y + (kh - size) / 2}, size, RAYWHITE, Fade(BLACK, 0.8f), 2 * u);
    x += w1 + sep;
    keyCap(k2, x, y, kh);
    textOutlined(l2, {x + keyCapWidth(k2, kh) + gap, y + (kh - size) / 2}, size, RAYWHITE, Fade(BLACK, 0.8f), 2 * u);
}

// Drawn on top of the frozen battlefield.
inline void drawGameOverScreen(float timeSurvived, int enemiesDefeated) {
    screenTick(1);
    float u = U();
    float in = fminf(screenTime / 0.6f, 1.0f);
    DrawRectangleGradientV(0, 0, (int)W(), (int)H(), Fade(Color{10, 0, 0, 255}, 0.88f * in), Fade(Color{90, 0, 10, 255}, 0.92f * in));
    drawParticles(50, 70, Color{255, 80, 40, 255}, 1.8f, false);
    float vignette = H() * 0.9f;
    DrawCircleGradient({W() / 2, H() * 0.42f}, vignette, Fade(Color{160, 20, 20, 255}, 0.25f * in), Fade(BLACK, 0));

    // Goku knocked out
    if (IsTextureValid(sheets[Goku])) {
        float s = (H() * 0.24f) / gokuIdle[0].height;
        const Rectangle& f = gokuKnockedOut;
        Rectangle d = {W() / 2 - f.width * s / 2, H() * 0.40f, f.width * s, f.height * s};
        DrawEllipse((int)(W() / 2), (int)(d.y + d.height * 0.92f), d.width * 0.45f, 14 * u, Fade(BLACK, 0.5f * in));
        drawFrame(Goku, f, d, false, Fade(Color{200, 170, 170, 255}, in));
    }

    float drop = (1 - in) * -80 * u;
    float size = 190 * u;
    textLogo("GAME OVER", W() / 2, H() * 0.10f + drop, size, Color{255, 70, 50, 255}, Color{170, 0, 20, 255}, Color{25, 0, 0, 255}, 8 * u,
             in, 1 + 0.02f * sinf(screenTime * 3));
    textCentered("You Lost...", W() / 2, H() * 0.10f + size * 1.02f + drop, 34 * u, Color{255, 200, 190, 255}, BLACK, 2.5f * u, in);

    drawStatsPanel(H() * 0.62f, timeSurvived, enemiesDefeated, Color{255, 90, 70, 255});
    drawEndInstructions(H() * 0.62f + 180 * u);
}

inline void drawVictoryScreen(float timeSurvived, int enemiesDefeated) {
    screenTick(2);
    float u = U();
    float t = screenTime;
    float in = fminf(t / 0.6f, 1.0f);

    // golden background with rotating light rays
    DrawRectangleGradientV(0, 0, (int)W(), (int)H(), Fade(Color{255, 170, 30, 255}, in), Fade(Color{150, 40, 0, 255}, in));
    Vector2 c = {W() / 2, H() * 0.42f};
    float R = W() + H();
    for (int i = 0; i < 18; ++i) {
        float a0 = t * 0.25f + i * 2 * PI / 18;
        Vector2 p1 = {c.x + cosf(a0) * R, c.y + sinf(a0) * R};
        Vector2 p2 = {c.x + cosf(a0 + 0.12f) * R, c.y + sinf(a0 + 0.12f) * R};
        DrawTriangle(c, p2, p1, Fade(Color{255, 250, 200, 255}, 0.18f * in));
        DrawTriangle(c, p1, p2, Fade(Color{255, 250, 200, 255}, 0.18f * in));
    }
    DrawCircleGradient(c, H() * 0.45f, Fade(Color{255, 255, 220, 255}, 0.6f * in), Fade(Color{255, 200, 80, 255}, 0));
    drawParticles(60, 90, Color{255, 240, 150, 255}, 2.0f, true);

    // Goku powering up with a golden aura, then holding his victory pose
    if (IsTextureValid(sheets[Goku])) {
        float gh = H() * 0.26f;
        float s = gh / gokuIdle[0].height;
        Vector2 feet = {W() / 2, H() * 0.635f};
        const Rectangle& aura = gokuAura[(int)(t * 10) % 2];
        float ah = gh * 1.6f;
        float as = ah / aura.height;
        BeginBlendMode(BLEND_ADDITIVE);
        drawFrame(Goku, aura, {feet.x - aura.width * as / 2, feet.y - ah + gh * 0.12f, aura.width * as, ah}, false, Fade(WHITE, 0.85f * in));
        EndBlendMode();
        int vi = (int)(t / 0.15f);
        const Rectangle& f = gokuVictory[vi < 3 ? vi : 2];
        drawFrame(Goku, f, {feet.x - f.width * s / 2, feet.y - f.height * s, f.width * s, f.height * s}, false, Fade(WHITE, in));
    }

    float pop = in < 1 ? 0.6f + 0.4f * in : 1 + 0.03f * sinf(t * 3);
    textLogo("VICTORY!", W() / 2, H() * 0.06f + (1 - pop) * 100 * u, 200 * u, Color{255, 255, 170, 255}, Color{255, 190, 20, 255}, Color{110, 40, 0, 255}, 9 * u,
             in, pop);
    textCentered("You are the next FOCP teacher!", W() / 2, H() * 0.06f + 200 * u * 1.02f, 36 * u, WHITE, Color{90, 25, 0, 255}, 4.5f * u);

    drawStatsPanel(H() * 0.66f, timeSurvived, enemiesDefeated, Color{255, 210, 60, 255});
    drawEndInstructions(H() * 0.66f + 180 * u);
}

}  // namespace Gfx
