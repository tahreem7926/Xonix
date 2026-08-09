#ifndef THEME_H
#define THEME_H
#include <SFML/Graphics.hpp>

namespace Theme {
    
    inline const sf::Color BG_DARK(225, 235, 248);       
    inline const sf::Color CAPTURED_LAND(135, 206, 235); 
    inline const sf::Color PLAYER_TRAIL(100, 149, 237);  
    inline const sf::Color HUD_FRAME(85, 119, 170);      

    inline const sf::Color PANEL_BG(85, 119, 170, 200);

    inline const sf::Color ACCENT_DANGER(255, 46, 99);
    inline const sf::Color ACCENT_POSITIVE(135, 206, 235); 
    inline const sf::Color ACCENT_P2(100, 149, 237);      

    inline const sf::Color TEXT_PRIMARY(245, 245, 245);
    inline const sf::Color TEXT_MUTED(180, 190, 205);
    inline const sf::Color TEXT_HOVER(255, 255, 255);
    inline const sf::Color BUTTON_HOVER_BG(255, 255, 255, 40);
    inline const sf::Color BUTTON_IDLE_BG(0, 0, 0, 90);
    
    inline const sf::Color BTN_GRADIENT_TOP(45, 70, 115, 235);
    inline const sf::Color BTN_GRADIENT_BOTTOM(20, 40, 75, 235);
    inline const sf::Color BTN_GRADIENT_TOP_HOVER(70, 100, 150, 240);
    inline const sf::Color BTN_GRADIENT_BOTTOM_HOVER(40, 65, 105, 240);
    inline const sf::Color BTN_BORDER_IDLE(90, 130, 180, 200); 
    inline const sf::Color BTN_BORDER_HOVER(150, 190, 230, 255); 
    inline const sf::Color BTN_SHADOW(0, 0, 30, 60);
    inline const sf::Color BTN_GLOSS(255, 255, 255, 30);
    constexpr float BTN_CORNER_RADIUS = 14.f;
    constexpr float BTN_SHADOW_OFFSET_X = 4.f;
    constexpr float BTN_SHADOW_OFFSET_Y = 6.f;
    constexpr float BTN_HOVER_SCALE = 1.035f;
    constexpr float BTN_PRESS_SCALE = 0.97f;

    constexpr float MARGIN = 20.f;
    constexpr float PANEL_PADDING = 15.f;
    constexpr unsigned FONT_SIZE_LARGE = 54;
    constexpr unsigned FONT_SIZE_MEDIUM = 32;
    constexpr unsigned FONT_SIZE_SMALL = 18;

    constexpr int GRID_ROWS = 35;
    constexpr int GRID_COLS = 55;
    constexpr int TILE_SIZE = 18;
    constexpr float WINDOW_WIDTH = GRID_COLS * TILE_SIZE;
    constexpr float WINDOW_HEIGHT = GRID_ROWS * TILE_SIZE;
    constexpr float HUD_BAR_HEIGHT = 44.f;
}
#endif
