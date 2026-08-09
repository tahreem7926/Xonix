#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <time.h>
#include <cmath>
#include <cstdlib>
#include <string>
#include <cstring>
#include <iostream>
#include <fstream>
#include "Theme.h"
using namespace std;
using namespace sf;

enum GameState
{
    MENU,
    PLAY,
    GAMEOVER_MENU,
    MODES,
    HIGHSCORE
};
enum GameMode
{
    SINGLE_PLAYER,
    TWO_PLAYER
};
enum difficulty
{
    EASY,
    MEDIUM,
    HARD,
    CONTINUOUS
};
enum movement_type
{
    LINEAR,
    ZIG_ZAG,
    CIRCULAR
};

GameState gameState = MENU;
difficulty gameDifficulty = EASY;
GameMode gameMode = SINGLE_PLAYER;

float continuousModeTimer = 0;
float enemySpeed_timer = 0;
float enemy_movement_timer = 0;

int tiles_covered_1p = 0;
int tiles_covered_2p = 0;
int movementCounter_1p = 0;
int movementCounter_2p = 0;
bool isBuilding_1p = false;
bool isBuilding_2p = false;
int _1p_points = 0;
int _2p_points = 0;
int reward_counter_1p = 1;
int reward_counter_2p = 1;

Clock powerUpClock;
Clock playModeClock;
bool playModeClock_clockRunning = false;
bool isPaused = false;
bool disablePlayer2Controls = false;
bool disablePlayer1Controls = false;
bool p1_dead = false;
bool p2_dead = false;
bool New_highscore = false;

int power_up_inventory_1p = 0;
int power_up_inventory_2p = 0;
bool power_up_1p_active = false;
bool power_up_2p_active = false;
float power_up_duration = 3.0f;
int elapsedTime = 0;
float playElapsedTime = 0;

const int M = 35;
const int N = 55;

int grid[M][N] = {0};
int ts = 18;

struct Enemy
{
    int x, y, dx, dy;
    movement_type movement = LINEAR;
    Enemy()
    {
        x = y = 300;
        dx = 4 - rand() % 11;
        dy = 4 - rand() % 11;
    }
    void move()
    {
        if (isPaused) return;
        if (movement == LINEAR)
        {
            x += dx;
            if (grid[y / ts][x / ts] == 1)
            {
                dx = -dx;
                x += dx;
            }
            y += dy;
            if (grid[y / ts][x / ts] == 1)
            {
                dy = -dy;
                y += dy;
            }
        }
        else if (movement == ZIG_ZAG)
        {
            zig_zag();
        }
        else if (movement == CIRCULAR)
        {
            circular();
        }
    }
    void zig_zag()
    {
        static int frameCount = 0;
        static bool goingRight = true;
        static int verticalDir = 1;
        const int zigzagInterval = 50;
        frameCount++;
        if (frameCount >= zigzagInterval)
        {
            goingRight = !goingRight;
            frameCount = 0;
        }
        int move_dx = goingRight ? 5 : -5;
        int move_dy = verticalDir * 3;
        move_dx += rand() % 3 - 1;
        move_dy += rand() % 3 - 1;
        int new_x = x + move_dx;
        int new_y = y + move_dy;
        if (new_x >= 0 && new_x < N * ts && new_y >= 0 && new_y < M * ts) {
            if (grid[new_y / ts][new_x / ts] != 1) {
                x = new_x;
                y = new_y;
            }
            else {
                goingRight = !goingRight;
                verticalDir *= -1;
                frameCount = 0;
            }
        }
        else {
            goingRight = !goingRight;
            verticalDir *= -1;
        }
    }
    void circular() {
        static float angle = 0.0f;
        angle += 0.03f;
        int radius = 60;
        int cx = 300, cy = 300;
        x = cx + static_cast<int>(radius * cos(angle));
        y = cy + static_cast<int>(radius * sin(angle));
    }
};

struct ScoreEntry
{
    int score;
    int timeTaken;
};

void ensureScoreFileExists()
{
    ifstream file("scores.txt");
    if (!file)
    {
        cout << "File not found." << endl;
        ofstream newFile("scores.txt");
        if (!newFile)
        {
            cout << "Could not create file" << endl;
            return;
        }
        newFile.close();
    }
    else
    {
        cout << "File already exists." << endl;
    }
}

void loadScoresFromFile(ScoreEntry scores[], int &count)
{
    ifstream file("scores.txt");
    if (!file)
    {
        cout << "File not found." << endl;
        ofstream newFile("scores.txt");
        if (!newFile)
        {
            cout << "Could not create file" << endl;
            count = 0;
            return;
        }
        newFile.close();
        count = 0;
        return;
    }
    count = 0;
    while (file >> scores[count].score >> scores[count].timeTaken)
    {
        count++;
    }
    file.close();
}

void updateScoreboard(ScoreEntry scores[], int &count, int newScore, int newTime)
{
    if (count < 5 || newScore > scores[count - 1].score)
    {
        if (count == 0 || newScore > scores[0].score) { New_highscore = true; }
        if (count < 5) count++;
        int i = count - 1;
        while (i > 0 && scores[i - 1].score < newScore)
        {
            scores[i] = scores[i - 1];
            i--;
        }
        scores[i].score = newScore;
        scores[i].timeTaken = newTime;
    }
    else
    {
        New_highscore = false;
    }
}

void saveScoresToFile(ScoreEntry scores[], int count)
{
    ofstream file("scores.txt");
    if (!file)
    {
        cout << "Could not open file for writing!" << endl;
        return;
    }
    int limit = (count < 5) ? count : 5;
    for (int i = 0; i < limit; i++)
    {
        file << scores[i].score << " " << scores[i].timeTaken << endl;
    }
    file.close();
}

void handleGameOver()
{
    ScoreEntry scores[5];
    int count = 0;
    loadScoresFromFile(scores, count);
    int newScore = (_1p_points > _2p_points) ? _1p_points : _2p_points;
    int newTime = static_cast<int>(playElapsedTime);
    updateScoreboard(scores, count, newScore, newTime);
    saveScoresToFile(scores, count);
    cout << "New Score has been added to the score board." << endl;
}

void drop(int y, int x)
{
    if (grid[y][x] == 0) grid[y][x] = -1;
    if (grid[y - 1][x] == 0) drop(y - 1, x);
    if (grid[y + 1][x] == 0) drop(y + 1, x);
    if (grid[y][x - 1] == 0) drop(y, x - 1);
    if (grid[y][x + 1] == 0) drop(y, x + 1);
}

void construct_boundry()
{
    for (int i = 0; i < M; i++)
        for (int j = 0; j < N; j++)
            if (i == 0 || j == 0 || i == M - 1 || j == N - 1)
                grid[i][j] = 1;
}

void reward_p1()
{
    if (tiles_covered_1p >= 10 && reward_counter_1p <= 3)
    {
        _1p_points += tiles_covered_1p * 2;
        reward_counter_1p++;
    }
    else if (tiles_covered_1p >= 5 && reward_counter_1p > 3 && reward_counter_1p <= 5)
    {
        _1p_points += tiles_covered_1p * 2;
        reward_counter_1p++;
    }
    else if (tiles_covered_1p >= 5 && reward_counter_1p > 5)
    {
        _1p_points += tiles_covered_1p * 4;
        reward_counter_1p++;
    }
    static int nextPowerUpThreshold = 50;
    if (_1p_points >= nextPowerUpThreshold)
    {
        power_up_inventory_1p++;
        nextPowerUpThreshold += 30;
        cout << "Player 1 earned a power-up! Total power-ups: " << power_up_inventory_1p << endl;
    }
    tiles_covered_1p = 0;
}

void reward_p2()
{
    if (tiles_covered_2p >= 10 && reward_counter_2p <= 3)
    {
        _2p_points += tiles_covered_2p * 2;
        reward_counter_2p++;
    }
    else if (tiles_covered_2p >= 5 && reward_counter_2p > 3 && reward_counter_2p <= 5)
    {
        _2p_points += tiles_covered_2p * 2;
        reward_counter_2p++;
    }
    else if (tiles_covered_2p >= 5 && reward_counter_2p > 5)
    {
        _2p_points += tiles_covered_2p * 4;
        reward_counter_2p++;
    }
    static int nextPowerUpThreshold = 50;
    if (_2p_points >= nextPowerUpThreshold)
    {
        power_up_inventory_2p++;
        nextPowerUpThreshold += 30;
    }
    tiles_covered_2p = 0;
}

void floodFill(int i, int j, int playerTrail)
{
    if (i < 0 || i >= M || j < 0 || j >= N || grid[i][j] != 0) return;

    grid[i][j] = playerTrail;
    floodFill(i - 1, j, playerTrail);
    floodFill(i + 1, j, playerTrail);
    floodFill(i, j - 1, playerTrail);
    floodFill(i, j + 1, playerTrail);
}

void processFloodFill(int playerTrail)
{
    for (int i = 0; i < M; i++)
    {
        for (int j = 0; j < N; j++)
        {
            if (grid[i][j] == playerTrail)
            {
                if (i > 0) floodFill(i - 1, j, playerTrail);
                if (i < M - 1) floodFill(i + 1, j, playerTrail);
                if (j > 0) floodFill(i, j - 1, playerTrail);
                if (j < N - 1) floodFill(i, j + 1, playerTrail);
            }
        }
    }
}

struct RoundedPath
{
    Vector2f pts[64];
    int count = 0;
};

static RoundedPath buildRoundedPoints(const Vector2f& topLeft, const Vector2f& size, float radius)
{
    float minSide = (size.x < size.y) ? size.x : size.y;
    if (radius > minSide / 2.f) radius = minSide / 2.f;
    float x0 = topLeft.x, y0 = topLeft.y, x1 = topLeft.x + size.x, y1 = topLeft.y + size.y;
    const int segments = 12;
    RoundedPath path;

    auto arc = [&](float cx, float cy, float startDeg, float endDeg) {
        for (int i = 0; i <= segments; ++i) {
            float a = (startDeg + (endDeg - startDeg) * i / segments) * 3.14159265f / 180.f;
            path.pts[path.count++] = Vector2f(cx + radius * cosf(a), cy + radius * sinf(a));
        }
    };
    arc(x0 + radius, y0 + radius, 180.f, 270.f);
    arc(x1 - radius, y0 + radius, 270.f, 360.f);
    arc(x1 - radius, y1 - radius, 0.f, 90.f);
    arc(x0 + radius, y1 - radius, 90.f, 180.f);
    return path;
}

static Color blendColor(const Color& a, const Color& b, float t)
{
    if (t < 0.f) t = 0.f;
    if (t > 1.f) t = 1.f;
    return Color(
        static_cast<Uint8>(a.r + (b.r - a.r) * t),
        static_cast<Uint8>(a.g + (b.g - a.g) * t),
        static_cast<Uint8>(a.b + (b.b - a.b) * t),
        static_cast<Uint8>(a.a + (b.a - a.a) * t)
    );
}

static void drawRoundedSolid(RenderWindow& window, const RoundedPath& path, const Color& fill)
{
    ConvexShape body;
    body.setPointCount(path.count);
    for (int i = 0; i < path.count; ++i) body.setPoint(i, path.pts[i]);
    body.setFillColor(fill);
    window.draw(body);
}

struct BtnHoverState
{
    std::string label;
    float progress = 0.f;
};
static BtnHoverState hoverStates[64];
static int hoverStateCount = 0;

static float* getHoverProgress(const std::string& key)
{
    for (int i = 0; i < hoverStateCount; ++i)
    {
        if (hoverStates[i].label == key) return &hoverStates[i].progress;
    }
    if (hoverStateCount < 64)
    {
        hoverStates[hoverStateCount].label = key;
        hoverStates[hoverStateCount].progress = 0.f;
        return &hoverStates[hoverStateCount++].progress;
    }
    static float fallback = 0.f;
    return &fallback;
}

static void drawButton(RenderWindow& window, Text& text, Vector2f boxTopLeft, Vector2f boxSize, Vector2f mousePos)
{
    FloatRect box(boxTopLeft.x, boxTopLeft.y, boxSize.x, boxSize.y);
    bool hovered = box.contains(mousePos);
    bool pressed = hovered && Mouse::isButtonPressed(Mouse::Left);

    float* pPtr = getHoverProgress(text.getString());
    float& p = *pPtr;
    float target = hovered ? 1.f : 0.f;
    p += (target - p) * 0.18f;
    if (p < 0.001f) p = 0.f;

    float scale = 1.f + (Theme::BTN_HOVER_SCALE - 1.f) * p;
    if (pressed) scale *= Theme::BTN_PRESS_SCALE;

    Vector2f center = boxTopLeft + boxSize / 2.f;
    Vector2f scaledSize = boxSize * scale;
    Vector2f scaledTopLeft = center - scaledSize / 2.f;

    RoundedPath shadowPts = buildRoundedPoints(scaledTopLeft + Vector2f(Theme::BTN_SHADOW_OFFSET_X, Theme::BTN_SHADOW_OFFSET_Y), scaledSize, Theme::BTN_CORNER_RADIUS);
    drawRoundedSolid(window, shadowPts, Theme::BTN_SHADOW);

    Color top = blendColor(Theme::BTN_GRADIENT_TOP, Theme::BTN_GRADIENT_TOP_HOVER, p);
    Color bottom = blendColor(Theme::BTN_GRADIENT_BOTTOM, Theme::BTN_GRADIENT_BOTTOM_HOVER, p);
    Color borderCol = blendColor(Theme::BTN_BORDER_IDLE, Theme::BTN_BORDER_HOVER, p);

    Color solidFill = blendColor(top, bottom, 0.5f);
    RoundedPath pts = buildRoundedPoints(scaledTopLeft, scaledSize, Theme::BTN_CORNER_RADIUS);
    Vector2f c(0, 0);
    for (int i = 0; i < pts.count; ++i) c += pts.pts[i];
    c = Vector2f(c.x / pts.count, c.y / pts.count);

    drawRoundedSolid(window, pts, solidFill);

    VertexArray outline(PrimitiveType::LineStrip, pts.count + 1);
    for (int i = 0; i < pts.count; ++i)
    {
        outline[i].position = pts.pts[i];
        outline[i].color = borderCol;
    }
    outline[pts.count].position = pts.pts[0];
    outline[pts.count].color = borderCol;
    window.draw(outline);

    VertexArray gloss(PrimitiveType::TriangleFan, pts.count + 1);
    Vector2f glossBottom = Vector2f(c.x, scaledTopLeft.y + scaledSize.y * 0.45f);
    gloss[0].position = glossBottom;
    gloss[0].color = Color(0, 0, 0, 0);
    for (int i = 0; i < pts.count; ++i)
    {
        gloss[i + 1].position = pts.pts[i];
        float t = (pts.pts[i].y - scaledTopLeft.y) / scaledSize.y;
        gloss[i + 1].color = (t <= 0.45f) ? Theme::BTN_GLOSS : Color(0, 0, 0, 0);
    }
    window.draw(gloss);

    FloatRect tb = text.getLocalBounds();
    text.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    text.setPosition(center.x, center.y + (pressed ? 1.f : 0.f));
    text.setFillColor(blendColor(Theme::TEXT_PRIMARY, Theme::TEXT_HOVER, p));
    window.draw(text);
}

int main()
{
    ensureScoreFileExists();
    srand(time(0));
    RenderWindow window(VideoMode(N * ts, M * ts + static_cast<unsigned>(Theme::HUD_BAR_HEIGHT)), "Xonix!");
    window.setFramerateLimit(60);

    Texture t1, t2, t3, power_up_texture, background_texture;
    t1.loadFromFile("images/tiles.png");
    t2.loadFromFile("images/gameover.png");
    t3.loadFromFile("images/enemy.png");
    if (!power_up_texture.loadFromFile("images/power_up_effect.png"))
    {
        cout << "Error loading power-up texture!" << endl;
        return -1;
    }
    Sprite sTile(t1), sGameover(t2), sEnemy(t3), power_up(power_up_texture);
    sGameover.setPosition(300, 300 + Theme::HUD_BAR_HEIGHT);
    sEnemy.setOrigin(20, 20);

    int enemyCount = 2;
    Enemy a[18];
    bool Game = true;
    int x = 0, y = 0, dx = 0, dy = 0;
    int x_2 = N - 1, y_2 = M - 1, dx_2 = 0, dy_2 = 0;
    float timer = 0, delay = 0.07;
    Clock clock;
    construct_boundry();
    Font font;
    if (!font.loadFromFile("images/LilitaOne-Regular.ttf"))
    {
        cout << "Error loading font!" << endl;
        return -1;
    }

    Text menu_text;
    menu_text.setFont(font);
    menu_text.setString("Xonix Game");
    menu_text.setCharacterSize(80);
    menu_text.setFillColor(Theme::ACCENT_P2);
    menu_text.setPosition(300, 50);
    menu_text.setStyle(Text::Bold);

    Text start_button_text;
    start_button_text.setFont(font);
    start_button_text.setString("Start");
    start_button_text.setCharacterSize(50);
    start_button_text.setFillColor(Color::White);
    start_button_text.setPosition(450, 200);

    Text mode_button_text;
    mode_button_text.setFont(font);
    mode_button_text.setString("Difficulty Modes");
    mode_button_text.setCharacterSize(50);
    mode_button_text.setFillColor(Color::White);
    mode_button_text.setPosition(350, 300);

    Text highscore_button_text;
    highscore_button_text.setFont(font);
    highscore_button_text.setString("High Scores");
    highscore_button_text.setCharacterSize(50);
    highscore_button_text.setFillColor(Color::White);
    highscore_button_text.setPosition(380, 400);

    Text _1p_button_text;
    _1p_button_text.setFont(font);
    _1p_button_text.setString("1 Player");
    _1p_button_text.setCharacterSize(50);
    _1p_button_text.setFillColor(Color::White);
    _1p_button_text.setPosition(50, 150);

    Text _2p_button_text;
    _2p_button_text.setFont(font);
    _2p_button_text.setString("2 Players");
    _2p_button_text.setCharacterSize(50);
    _2p_button_text.setFillColor(Color::White);
    _2p_button_text.setPosition(50, 250);

    Text easy_button_text;
    easy_button_text.setFont(font);
    easy_button_text.setString("Easy");
    easy_button_text.setCharacterSize(50);
    easy_button_text.setFillColor(Color::White);
    easy_button_text.setPosition(430, 150);

    Text medium_button_text;
    medium_button_text.setFont(font);
    medium_button_text.setString("Medium");
    medium_button_text.setCharacterSize(50);
    medium_button_text.setFillColor(Color::White);
    medium_button_text.setPosition(400, 250);

    Text hard_button_text;
    hard_button_text.setFont(font);
    hard_button_text.setString("Hard");
    hard_button_text.setCharacterSize(50);
    hard_button_text.setFillColor(Color::White);
    hard_button_text.setPosition(430, 350);

    Text continuous_button_text;
    continuous_button_text.setFont(font);
    continuous_button_text.setString("Continuous");
    continuous_button_text.setCharacterSize(50);
    continuous_button_text.setFillColor(Color::White);
    continuous_button_text.setPosition(320, 450);

    Text back_button_mode_text;
    back_button_mode_text.setFont(font);
    back_button_mode_text.setString("Back");
    back_button_mode_text.setCharacterSize(50);
    back_button_mode_text.setFillColor(Color::White);
    back_button_mode_text.setPosition(430, 550);

    Text back_button_score_text;
    back_button_score_text.setFont(font);
    back_button_score_text.setString("Back");
    back_button_score_text.setCharacterSize(50);
    back_button_score_text.setFillColor(Color::White);
back_button_score_text.setPosition(350, 500);

    Text gameover_Menu_restart_text;
    gameover_Menu_restart_text.setFont(font);
    gameover_Menu_restart_text.setString("Restart");
    gameover_Menu_restart_text.setCharacterSize(50);
    gameover_Menu_restart_text.setFillColor(Color::White);
    gameover_Menu_restart_text.setPosition(50, 60);

    Text gameover_Menu_resume_text;
    gameover_Menu_resume_text.setFont(font);
    gameover_Menu_resume_text.setString("Resume");
    gameover_Menu_resume_text.setCharacterSize(50);
    gameover_Menu_resume_text.setFillColor(Color::White);
    gameover_Menu_resume_text.setPosition(55, 170);

    Text gameover_menu_stop_text;
    gameover_menu_stop_text.setFont(font);
    gameover_menu_stop_text.setString("Stop");
    gameover_menu_stop_text.setCharacterSize(50);
    gameover_menu_stop_text.setFillColor(Color::White);
    gameover_menu_stop_text.setPosition(50, 420);

    Text score_show_gameover_menu;
    score_show_gameover_menu.setFont(font);
    score_show_gameover_menu.setString("Score: 0");
    score_show_gameover_menu.setCharacterSize(50);
    score_show_gameover_menu.setFillColor(Theme::ACCENT_P2);
    score_show_gameover_menu.setPosition(600, 170);

Text score_show_gameover_menu_1p;
    score_show_gameover_menu_1p.setFont(font);
    score_show_gameover_menu_1p.setString("Player1 Score: 0");
    score_show_gameover_menu_1p.setCharacterSize(50);
    score_show_gameover_menu_1p.setFillColor(Theme::ACCENT_P2);
    score_show_gameover_menu_1p.setPosition(500, 170);

Text score_show_gameover_menu_2p;
    score_show_gameover_menu_2p.setFont(font);
    score_show_gameover_menu_2p.setString("Player2 Score: 0");
    score_show_gameover_menu_2p.setCharacterSize(50);
    score_show_gameover_menu_2p.setFillColor(Theme::ACCENT_P2);
    score_show_gameover_menu_2p.setPosition(500, 250);

    Text who_wins_text;
    who_wins_text.setFont(font);
    who_wins_text.setString("Still Playing...");
    who_wins_text.setCharacterSize(50);
    who_wins_text.setFillColor(Theme::TEXT_PRIMARY);
    who_wins_text.setPosition(550, 110);

    Text New_highscore_text;
    New_highscore_text.setFont(font);
    New_highscore_text.setString("New Highscore!");
    New_highscore_text.setCharacterSize(50);
    New_highscore_text.setFillColor(Color::Red);
    New_highscore_text.setPosition(600, 250);
    New_highscore_text.setStyle(Text::Bold);

    Text main_menu_text;
    main_menu_text.setFont(font);
    main_menu_text.setString("Main Menu");
    main_menu_text.setCharacterSize(50);
    main_menu_text.setFillColor(Color::White);
    main_menu_text.setPosition(50, 300);

    Text point_1p;
    point_1p.setFont(font);
    point_1p.setCharacterSize(25);
    point_1p.setFillColor(Theme::ACCENT_POSITIVE);
    point_1p.setPosition(10, 8);
    point_1p.setString("0");

    Text movement_counter_1p_text;
    movement_counter_1p_text.setFont(font);
    movement_counter_1p_text.setCharacterSize(25);
    movement_counter_1p_text.setFillColor(Color(255, 0, 0));
    movement_counter_1p_text.setPosition(10, 70);
    movement_counter_1p_text.setString("0");

    Text point_2p;
    point_2p.setFont(font);
    point_2p.setCharacterSize(25);
    point_2p.setFillColor(Theme::ACCENT_P2);
    point_2p.setPosition(720, 8);
    point_2p.setString("0");

    Text movement_counter_2p_text;
    movement_counter_2p_text.setFont(font);
    movement_counter_2p_text.setCharacterSize(25);
    movement_counter_2p_text.setFillColor(Color(255, 165, 0));
    movement_counter_2p_text.setPosition(815, 70);
    movement_counter_2p_text.setString("0");

    Text playElapsedTimeText;
    playElapsedTimeText.setFont(font);
    playElapsedTimeText.setCharacterSize(20);
    playElapsedTimeText.setFillColor(Theme::TEXT_PRIMARY);
    playElapsedTimeText.setPosition(480, 8);
    playElapsedTimeText.setString("0");

    // Sound buffers
    SoundBuffer buffer_gameover, buffer_powerup, buffer_p1_terminated, buffer_p2_terminated, buffer_movement_effect, buffer_button_click;
    if (!buffer_gameover.loadFromFile("sounds/gameover.wav") ||
        !buffer_powerup.loadFromFile("sounds/powerup.wav") ||
        !buffer_p1_terminated.loadFromFile("sounds/p1_terminated.wav") ||
        !buffer_p2_terminated.loadFromFile("sounds/p2_terminated.wav") ||
        !buffer_movement_effect.loadFromFile("sounds/movement_effect.wav") ||
        !buffer_button_click.loadFromFile("sounds/button_click.wav"))
    {
        cout << "Error loading sound files!" << endl;
        return -1;
    }

    Sound gameover_sound(buffer_gameover);
    Sound power_up_sound(buffer_powerup);
    Sound p1_terminated_sound(buffer_p1_terminated);
    Sound p2_terminated_sound(buffer_p2_terminated);
    Sound movement_sound(buffer_movement_effect);
    Sound button_sound(buffer_button_click);

    gameover_sound.setVolume(100);
    power_up_sound.setVolume(100);
    p1_terminated_sound.setVolume(100);
    p2_terminated_sound.setVolume(100);
    movement_sound.setVolume(75);
    movement_sound.setPitch(3.0f);
    button_sound.setVolume(100);

    while (window.isOpen())
    {
        Vector2f mousePosF(Mouse::getPosition(window));
        float time = clock.getElapsedTime().asSeconds();
        clock.restart();
        timer += time;
        Event e;
        while (window.pollEvent(e))
        {
            if (e.type == Event::Closed)
                window.close();
            if (e.type == Event::KeyPressed && e.key.code == Keyboard::Escape)
            {
                if (gameState == PLAY && !power_up_1p_active && !power_up_2p_active)
                {
                    gameState = GAMEOVER_MENU;
                }
            }
            if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
            {
                Vector2i mousePos = Mouse::getPosition(window);

                if (gameState == MENU)
                {
                    if (start_button_text.getGlobalBounds().contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
                    {
                        button_sound.play();
                        gameState = PLAY;
                    }
                    else if (mode_button_text.getGlobalBounds().contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
                    {
                        button_sound.play();
                        gameState = MODES;
                    }
                    else if (highscore_button_text.getGlobalBounds().contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
                    {
                        button_sound.play();
                        gameState = HIGHSCORE;
                    }
                }
                else if (gameState == MODES)
                {
                    if (_1p_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameMode = SINGLE_PLAYER;
                        button_sound.play();
                        cout << "1 Player mode selected!" << endl;
                    }
                    else if (_2p_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameMode = TWO_PLAYER;
                        button_sound.play();
                        cout << "2 Player mode selected!" << endl;
                    }
                    else if (back_button_mode_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        gameState = MENU;
                    }
                    else if (easy_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameDifficulty = EASY;
                        enemyCount = 2;
                        button_sound.play();
                        cout << "Easy mode selected!" << endl;
                    }
                    else if (medium_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameDifficulty = MEDIUM;
                        enemyCount = 4;
                        button_sound.play();
                        cout << "Medium mode selected!" << endl;
                    }
                    else if (hard_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameDifficulty = HARD;
                        enemyCount = 6;
                        button_sound.play();
                        cout << "Hard mode selected!" << endl;
                    }
                    else if (continuous_button_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        gameDifficulty = CONTINUOUS;
                        button_sound.play();
                        cout << "Continuous mode selected!" << endl;
                    }
                }
                else if (gameState == HIGHSCORE)
                {
                    if (back_button_score_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        gameState = MENU;
                    }
                }
                else if (gameState == GAMEOVER_MENU)
                {
                    if (gameover_Menu_restart_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        continuousModeTimer = 0;
                        enemySpeed_timer = 0;
                        enemy_movement_timer = 0;
                        _1p_points = 0;
                        _2p_points = 0;
                        isPaused = false;
                        disablePlayer2Controls = false;
                        disablePlayer1Controls = false;
                        p1_dead = false;
                        p2_dead = false;
                        playElapsedTime = 0;
                        elapsedTime = 0;
                        power_up_1p_active = false;
                        power_up_2p_active = false;
                        reward_counter_1p = 1;
                        reward_counter_2p = 1;
                        movementCounter_1p = 0;
                        movementCounter_2p = 0;
                        power_up_inventory_1p = 0;
                        power_up_inventory_2p = 0;
                        playModeClock.restart();
                        playModeClock_clockRunning = false;
                        for (int i = 1; i < M - 1; i++)
                        {
                            for (int j = 1; j < N - 1; j++)
                            {
                                grid[i][j] = 0;
                            }
                        }
                        for (int i = 0; i < enemyCount; i++)
                        {
                            a[i].x = a[i].y = 300;
                            a[i].dx = 4 - rand() % 11;
                            a[i].dy = 4 - rand() % 11;
                            a[i].movement = LINEAR;
                        }
                        x = 0, y = 0, dx = 0, dy = 0;
                        x_2 = N - 1, y_2 = M - 1, dx_2 = 0, dy_2 = 0;
                        Game = true;
                        gameState = PLAY;
                    }
                    else if (gameover_menu_stop_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        window.close();
                    }
                    else if (gameover_Menu_resume_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        Game = true;
                        gameState = PLAY;
                    }
                    else if (main_menu_text.getGlobalBounds().contains((float)mousePos.x, (float)mousePos.y))
                    {
                        button_sound.play();
                        continuousModeTimer = 0;
                        enemySpeed_timer = 0;
                        enemy_movement_timer = 0;
                        _1p_points = 0;
                        _2p_points = 0;
                        isPaused = false;
                        disablePlayer2Controls = false;
                        disablePlayer1Controls = false;
                        p1_dead = false;
                        p2_dead = false;
                        playElapsedTime = 0;
                        elapsedTime = 0;
                        power_up_1p_active = false;
                        power_up_2p_active = false;
                        reward_counter_1p = 1;
                        reward_counter_2p = 1;
                        movementCounter_1p = 0;
                        movementCounter_2p = 0;
                        playModeClock_clockRunning = false;
                        power_up_inventory_1p = 0;
                        power_up_inventory_2p = 0;
                        for (int i = 1; i < M - 1; i++)
                        {
                            for (int j = 1; j < N - 1; j++)
                            {
                                grid[i][j] = 0;
                            }
                        }
                        for (int i = 0; i < enemyCount; i++)
                        {
                            a[i].x = a[i].y = 300;
                            a[i].dx = 4 - rand() % 11;
                            a[i].dy = 4 - rand() % 11;
                            a[i].movement = LINEAR;
                        }
                        x = 0, y = 0, dx = 0, dy = 0;
                        x_2 = N - 1, y_2 = M - 1, dx_2 = 0, dy_2 = 0;
                        Game = true;
                        gameState = MENU;
                    }
                }
            }
        }

        // ---- MENU ----
        if (gameState == MENU)
        {
            window.clear(Theme::BG_DARK);
            window.draw(menu_text);
            drawButton(window, start_button_text,     Vector2f(295, 220), Vector2f(400, 70), mousePosF);
            drawButton(window, mode_button_text,      Vector2f(295, 320), Vector2f(400, 70), mousePosF);
            drawButton(window, highscore_button_text, Vector2f(295, 420), Vector2f(400, 70), mousePosF);
            window.display();
            continue;
        }

        // Highscore Menu
        if (gameState == HIGHSCORE)
        {
            window.clear(Theme::BG_DARK);
            ScoreEntry high_scores[5];
            int count = 0;
            loadScoresFromFile(high_scores, count);

Text highscore_title;
            highscore_title.setFont(font);
            highscore_title.setString("High Scores");
            highscore_title.setCharacterSize(60);
            highscore_title.setFillColor(Theme::ACCENT_P2);
            highscore_title.setStyle(Text::Bold);
            highscore_title.setPosition(365, 10);

Text highscore_texts[5];
            for (int i = 0; i < 5; i++)
            {
                RoundedPath rowPts = buildRoundedPoints(Vector2f(260, 90 + i * 70), Vector2f(470, 60), 12.f);
                drawRoundedSolid(window, rowPts, Theme::PANEL_BG);

                highscore_texts[i].setFont(font);
                highscore_texts[i].setCharacterSize(34);
                highscore_texts[i].setFillColor(Theme::TEXT_PRIMARY);
                if (i < count)
                {
                    highscore_texts[i].setString(to_string(i + 1) + ".  " + to_string(high_scores[i].score) + " pts   (" + to_string(high_scores[i].timeTaken) + "s)");
                }
                else
                {
                    highscore_texts[i].setString(to_string(i + 1) + ".  ---");
                }
                FloatRect tb = highscore_texts[i].getLocalBounds();
                highscore_texts[i].setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
                highscore_texts[i].setPosition(260 + 235, 90 + i * 70 + 30);
            }

            window.draw(highscore_title);
            drawButton(window, back_button_score_text, Vector2f(345, 500), Vector2f(300, 70), mousePosF);
            for (int i = 0; i < 5; i++)
            {
                window.draw(highscore_texts[i]);
            }
            window.display();
            continue;
        }

        // Game Modes
        if (gameState == MODES)
        {
            window.clear(Theme::BG_DARK);
            drawButton(window, _1p_button_text,        Vector2f(60, 140),  Vector2f(260, 70), mousePosF);
            drawButton(window, _2p_button_text,        Vector2f(60, 250),  Vector2f(260, 70), mousePosF);
            drawButton(window, back_button_mode_text,  Vector2f(60, 470),  Vector2f(260, 70), mousePosF);
            drawButton(window, easy_button_text,       Vector2f(430, 140), Vector2f(300, 70), mousePosF);
            drawButton(window, medium_button_text,     Vector2f(430, 250), Vector2f(300, 70), mousePosF);
            drawButton(window, hard_button_text,       Vector2f(430, 360), Vector2f(300, 70), mousePosF);
            drawButton(window, continuous_button_text, Vector2f(430, 470), Vector2f(300, 70), mousePosF);
            window.display();
            continue;
        }

        // Game Over Menu
        if (gameState == GAMEOVER_MENU)
        {
            window.clear(Theme::BG_DARK);
            drawButton(window, gameover_Menu_restart_text, Vector2f(40, 80),  Vector2f(300, 70), mousePosF);
            drawButton(window, gameover_Menu_resume_text,  Vector2f(40, 190), Vector2f(300, 70), mousePosF);
            drawButton(window, main_menu_text,             Vector2f(40, 300), Vector2f(300, 70), mousePosF);
            drawButton(window, gameover_menu_stop_text,    Vector2f(40, 410), Vector2f(300, 70), mousePosF);
            if (gameMode == SINGLE_PLAYER)
            {
                score_show_gameover_menu.setString("Score: " + to_string(_1p_points));
                window.draw(score_show_gameover_menu);
                New_highscore_text.setPosition(600, 250);
                if (New_highscore)
                {
                    window.draw(New_highscore_text);
                }
            }
            else if (gameMode == TWO_PLAYER)
            {
                score_show_gameover_menu_1p.setString("Player 1 Score: " + to_string(_1p_points));
                score_show_gameover_menu_2p.setString("Player 2 Score: " + to_string(_2p_points));
                if (p1_dead && p2_dead && _2p_points > _1p_points)
                {
                    who_wins_text.setString("Player 2 wins!");
                }
                else if (p1_dead && p2_dead && _1p_points > _2p_points)
                {
                    who_wins_text.setString("Player 1 wins!");
                }
                else if (p2_dead && p1_dead && _2p_points == _1p_points)
                {
                    who_wins_text.setString("It's a tie!");
                }
                else if (!p2_dead && !p1_dead)
                {
                    who_wins_text.setString("Still Playing...");
                }
                window.draw(score_show_gameover_menu_1p);
                window.draw(score_show_gameover_menu_2p);
                window.draw(who_wins_text);
                New_highscore_text.setPosition(550, 320);
                if (New_highscore)
                {
                    window.draw(New_highscore_text);
                }
            }
            window.display();
            continue;
        }

        // Play
        if (gameState == PLAY)
        {
            if (!isPaused)
            {
                playElapsedTime += time;
            }
            if (gameDifficulty == CONTINUOUS)
            {
                continuousModeTimer += time;
                if (continuousModeTimer >= 20.0f)
                {
                    if (enemyCount + 2 <= 18)
                    {
                        enemyCount += 2;
                        cout << "Added 2 more enemies! Total enemies: " << enemyCount << endl;
                    }
                    continuousModeTimer = 0;
                }
            }

            // Player 1 movement
            if (Keyboard::isKeyPressed(Keyboard::Left) && !disablePlayer1Controls && !p1_dead)
            {
                dx = -1;
                dy = 0;
            }
            if (Keyboard::isKeyPressed(Keyboard::Right) && !disablePlayer1Controls && !p1_dead)
            {
                dx = 1;
                dy = 0;
            }
            if (Keyboard::isKeyPressed(Keyboard::Up) && !disablePlayer1Controls && !p1_dead)
            {
                dx = 0;
                dy = -1;
            }
            if (Keyboard::isKeyPressed(Keyboard::Down) && !disablePlayer1Controls && !p1_dead)
            {
                dx = 0;
                dy = 1;
            }

            // Player 1 power-up
            int temp_dx_2, temp_dy_2;
            if (Keyboard::isKeyPressed(Keyboard::RShift) && power_up_inventory_1p > 0 && !isPaused && !disablePlayer1Controls && !p1_dead)
            {
                if (power_up_1p_active == false)
                {
                    power_up_sound.play();
                    power_up_1p_active = true;
                    isPaused = true;
                    disablePlayer2Controls = true;
                    cout << "Power-up activated! Enemies and Player 2 stopped for 3 seconds." << endl;
                    for (int i = 0; i < enemyCount; i++)
                    {
                        a[i].dx = 0;
                        a[i].dy = 0;
                    }
                    for (int i = 0; i < M - 1; i++)
                    {
                        for (int j = 0; j < N - 1; j++)
                        {
                            if (grid[i][j] == 3)
                            {
                                grid[i][j] = 1;
                            }
                        }
                    }
                    temp_dx_2 = dx_2;
                    temp_dy_2 = dy_2;
                    dx_2 = 0;
                    dy_2 = 0;
                    powerUpClock.restart();
                    power_up_inventory_1p--;
                }
            }
            if (isPaused && powerUpClock.getElapsedTime().asSeconds() >= 3.0f && power_up_1p_active)
            {
                for (int i = 0; i < enemyCount; i++)
                {
                    a[i].dx = 4 - rand() % 11;
                    a[i].dy = 4 - rand() % 11;
                }
                dx_2 = temp_dx_2;
                dy_2 = temp_dy_2;
                isPaused = false;
                power_up_1p_active = false;
                disablePlayer2Controls = false;
            }

            // Player 2 controls & power-up
            if (gameMode == TWO_PLAYER)
            {
                if (Keyboard::isKeyPressed(Keyboard::A) && !disablePlayer2Controls && !p2_dead)
                {
                    dx_2 = -1;
                    dy_2 = 0;
                }
                if (Keyboard::isKeyPressed(Keyboard::D) && !disablePlayer2Controls && !p2_dead)
                {
                    dx_2 = 1;
                    dy_2 = 0;
                }
                if (Keyboard::isKeyPressed(Keyboard::W) && !disablePlayer2Controls && !p2_dead)
                {
                    dx_2 = 0;
                    dy_2 = -1;
                }
                if (Keyboard::isKeyPressed(Keyboard::S) && !disablePlayer2Controls && !p2_dead)
                {
                    dx_2 = 0;
                    dy_2 = 1;
                }

                int temp_dx, temp_dy;
                if (Keyboard::isKeyPressed(Keyboard::LShift) && power_up_inventory_2p > 0 && !isPaused && !disablePlayer2Controls && !p2_dead)
                {
                    if (power_up_2p_active == false)
                    {
                        power_up_sound.play();
                        power_up_2p_active = true;
                        isPaused = true;
                        disablePlayer1Controls = true;
                        cout << "Power-up activated! Enemies and Player 1 stopped for 3 seconds." << endl;
                        for (int i = 0; i < enemyCount; i++)
                        {
                            a[i].dx = 0;
                            a[i].dy = 0;
                        }
                        for (int i = 0; i < M - 1; i++)
                        {
                            for (int j = 0; j < N - 1; j++)
                            {
                                if (grid[i][j] == 2)
                                {
                                    grid[i][j] = 1;
                                }
                            }
                        }
                        temp_dx = dx;
                        temp_dy = dy;
                        dx = 0;
                        dy = 0;
                        powerUpClock.restart();
                        power_up_inventory_2p--;
                    }
                }
                if (isPaused && powerUpClock.getElapsedTime().asSeconds() >= 3.0f && power_up_2p_active)
                {
                    for (int i = 0; i < enemyCount; i++)
                    {
                        a[i].dx = 4 - rand() % 11;
                        a[i].dy = 4 - rand() % 11;
                    }
                    dx = temp_dx;
                    dy = temp_dy;
                    isPaused = false;
                    power_up_2p_active = false;
                    disablePlayer1Controls = false;
                }
            }

            if (!Game)
                continue;

            bool justFinishedTrail_1p = false;
            bool justFinishedTrail_2p = false;
            if (timer > delay)
            {
                x += dx;
                y += dy;

                if (x < 0) x = 0;
                if (x > N - 1) x = N - 1;
                if (y < 0) y = 0;
                if (y > M - 1) y = M - 1;

                if (grid[y][x] == 1)
                {
                    if (isBuilding_1p)
                    {
                        isBuilding_1p = false;
                        justFinishedTrail_1p = true;
                    }
                    dx = dy = 0;
                }
                else if (grid[y][x] == 2 || grid[y][x] == 3)
                {
                    if (isBuilding_1p)
                    {
                        movementCounter_1p++;
                        isBuilding_1p = false;
                    }
                    p1_dead = true;
                    cout << "Player 1 is dead!" << endl;
                    p1_terminated_sound.play();
                    dx = dy = 0;
                    for (int i = 0; i < M - 1; i++)
                    {
                        for (int j = 0; j < N - 1; j++)
                        {
                            if (grid[i][j] == 2 || grid[i][j] == 3)
                            {
                                grid[i][j] = 1;
                            }
                        }
                    }
                    if (gameMode == SINGLE_PLAYER || p2_dead)
                        Game = false;
                }
                else if (grid[y][x] == 0)
                {
                    grid[y][x] = 2;
                    if (!isBuilding_1p)
                    {
                        movementCounter_1p++;
                        isBuilding_1p = true;
                    }
                    tiles_covered_1p++;
                    movement_sound.play();
                }

                if (grid[y][x] == 1 && isBuilding_1p)
                {
                    movementCounter_1p++;
                    isBuilding_1p = false;
                }

                timer = 0;

                // TWO PLAYER MODE movement
                if (gameMode == TWO_PLAYER)
                {
                    x_2 += dx_2;
                    y_2 += dy_2;

                    if (x_2 < 0) x_2 = 0;
                    if (x_2 > N - 1) x_2 = N - 1;
                    if (y_2 < 0) y_2 = 0;
                    if (y_2 > M - 1) y_2 = M - 1;
                    justFinishedTrail_2p = false;
                    if (grid[y_2][x_2] == 1)
                    {
                        if (isBuilding_2p)
                        {
                            movementCounter_2p++;
                            isBuilding_2p = false;
                            justFinishedTrail_2p = true;
                        }
                        dx_2 = dy_2 = 0;
                    }
                    else if (grid[y_2][x_2] == 2 || grid[y_2][x_2] == 3)
                    {
                        if (isBuilding_2p)
                        {
                            movementCounter_2p++;
                            isBuilding_2p = false;
                        }
                        p2_dead = true;
                        cout << "Player 2 is dead!" << endl;
                        p2_terminated_sound.play();
                        dx_2 = dy_2 = 0;
                        for (int i = 0; i < M - 1; i++)
                        {
                            for (int j = 0; j < N - 1; j++)
                            {
                                if (grid[i][j] == 3 || grid[i][j] == 2)
                                {
                                    grid[i][j] = 1;
                                }
                            }
                        }
                        if (p1_dead)
                            Game = false;
                    }
                    else if (grid[y_2][x_2] == 0)
                    {
                        grid[y_2][x_2] = 3;
                        if (!isBuilding_2p)
                        {
                            movementCounter_2p++;
                            isBuilding_2p = true;
                        }
                        tiles_covered_2p++;
                        movement_sound.play();
                    }

                    if (grid[y_2][x_2] == 1 && isBuilding_2p)
                    {
                        movementCounter_2p++;
                        isBuilding_2p = false;
                    }
                }
            }

            // Move enemies
            for (int i = 0; i < enemyCount; i++)
            {
                a[i].move();
            }

            // Enemy speed increase
            enemySpeed_timer += time;
            if (enemySpeed_timer >= 20.0f)
            {
                for (int i = 0; i < enemyCount; i++)
                {
                    if (a[i].dx < 0)
                        a[i].dx -= 1;
                    else
                        a[i].dx += 1;
                    if (a[i].dy < 0)
                        a[i].dy -= 1;
                    else
                        a[i].dy += 1;
                }
                cout << "Enemy speed increased!" << endl;
                enemySpeed_timer = 0;
            }

            // Enemy movement pattern switch
            enemy_movement_timer += time;
            if (enemy_movement_timer >= 30.0f)
            {
                for (int i = 0; i < enemyCount / 2; i++)
                {
                    if (i % 2 == 0)
                        a[i].movement = ZIG_ZAG;
                    else
                        a[i].movement = CIRCULAR;
                }
                cout << "Enemies switched to geometric patterns!" << endl;
                enemy_movement_timer = 0;
            }

            // Trail completion for player 1
            if (justFinishedTrail_1p)
            {
                dx = dy = 0;
                tiles_covered_1p = 0;
                for (int i = 0; i < enemyCount; i++)
                {
                    drop(a[i].y / ts, a[i].x / ts);
                }
                processFloodFill(2);
                for (int i = 0; i < M; i++)
                    for (int j = 0; j < N; j++)
                        if (grid[i][j] == -1)
                        {
                            grid[i][j] = 0;
                        }
                        else if (grid[i][j] == 2)
                        {
                            grid[i][j] = 1;
                            tiles_covered_1p++;
                        }
                reward_p1();
            }

            // Trail completion for player 2
            if (gameMode == TWO_PLAYER && justFinishedTrail_2p)
            {
                dx_2 = dy_2 = 0;
                tiles_covered_2p = 0;
                for (int i = 0; i < enemyCount; i++)
                    drop(a[i].y / ts, a[i].x / ts);
                processFloodFill(3);
                for (int i = 0; i < M; i++)
                    for (int j = 0; j < N; j++)
                        if (grid[i][j] == -1)
                        {
                            grid[i][j] = 0;
                        }
                        else if (grid[i][j] == 3)
                        {
                            grid[i][j] = 1;
                            tiles_covered_2p++;
                        }
                reward_p2();
            }

            // Enemy collision with player trails (death check)
            for (int i = 0; i < enemyCount; i++)
            {
                if (grid[a[i].y / ts][a[i].x / ts] == 2)
                {
                    p1_dead = true;
                    p1_terminated_sound.play();
                    for (int r = 0; r < M - 1; r++)
                    {
                        for (int c = 0; c < N - 1; c++)
                        {
                            if (grid[r][c] == 2)
                            {
                                grid[r][c] = 1;
                            }
                        }
                    }
                    if (p2_dead == true && gameMode == TWO_PLAYER)
                    {
                        Game = false;
                    }
                    if (gameMode == SINGLE_PLAYER)
                    {
                        Game = false;
                    }
                }
                if (grid[a[i].y / ts][a[i].x / ts] == 3)
                {
                    p2_dead = true;
                    p2_terminated_sound.play();
                    for (int r = 0; r < M - 1; r++)
                    {
                        for (int c = 0; c < N - 1; c++)
                        {
                            if (grid[r][c] == 3)
                            {
                                grid[r][c] = 1;
                            }
                        }
                    }
                    if (p1_dead == true && gameMode == TWO_PLAYER)
                    {
                        Game = false;
                    }
                }
            }

            //Draw everything
            window.clear();
            RectangleShape hudBar(Vector2f(N * ts, Theme::HUD_BAR_HEIGHT));
            hudBar.setPosition(0, 0);
            hudBar.setFillColor(Theme::PANEL_BG);
            window.draw(hudBar);

            for (int i = 0; i < M; i++)
            {
                for (int j = 0; j < N; j++)
                {
                    if (grid[i][j] == 0)
                        continue;
                    if (grid[i][j] == 1)
                    {
                        sTile.setTextureRect(IntRect(0, 0, ts, ts));
                    }
                    if (grid[i][j] == 2)
                    {
                        sTile.setTextureRect(IntRect(54, 0, ts, ts));
                    }
                    if (grid[i][j] == 3)
                    {
                        sTile.setTextureRect(IntRect(54, 0, ts, ts));
                    }
                    sTile.setPosition(j * ts, i * ts + Theme::HUD_BAR_HEIGHT);
                    window.draw(sTile);
                }
            }

            sTile.setTextureRect(IntRect(36, 0, ts, ts));
            sTile.setPosition(x * ts, y * ts + Theme::HUD_BAR_HEIGHT);
            window.draw(sTile);

            if (gameMode == TWO_PLAYER)
            {
                sTile.setTextureRect(IntRect(109, 0, ts, ts));
                sTile.setPosition(x_2 * ts, y_2 * ts + Theme::HUD_BAR_HEIGHT);
                window.draw(sTile);
            }

            sEnemy.rotate(20);
            for (int i = 0; i < enemyCount; i++)
            {
                sEnemy.setPosition(a[i].x, a[i].y + Theme::HUD_BAR_HEIGHT);
                window.draw(sEnemy);
            }

            if (!Game)
            {
                if (gameState == PLAY)
                {
                    handleGameOver();
                }
                gameover_sound.play();
                window.draw(sGameover);
                gameState = GAMEOVER_MENU;
            }

            point_1p.setString("P1 Score: " + to_string(_1p_points) + "  Moves: " + to_string(movementCounter_1p));
            window.draw(point_1p);

            if (gameMode == TWO_PLAYER)
            {
                point_2p.setString("P2 Score: " + to_string(_2p_points) + "  Moves: " + to_string(movementCounter_2p));
                window.draw(point_2p);
            }

            playElapsedTimeText.setString("Time: " + to_string(static_cast<int>(playElapsedTime)) + "s");
            window.draw(playElapsedTimeText);

            if (power_up_1p_active)
            {
                power_up.setScale(2.0f, 2.0f);
                power_up.setOrigin(power_up_texture.getSize().x / 2, power_up_texture.getSize().y / 2);
                power_up.setPosition(x * ts + ts / 2, y * ts + ts / 2 + Theme::HUD_BAR_HEIGHT);
                window.draw(power_up);
            }

            if (power_up_2p_active)
            {
                power_up.setScale(2.0f, 2.0f);
                power_up.setOrigin(power_up_texture.getSize().x / 2, power_up_texture.getSize().y / 2);
                power_up.setPosition(x_2 * ts + ts / 2, y_2 * ts + ts / 2 + Theme::HUD_BAR_HEIGHT);
                window.draw(power_up);
            }

            window.display();
        }
    }
    return 0;
}