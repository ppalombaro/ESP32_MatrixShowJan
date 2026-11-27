/* Animations.cpp
   Procedural animations implementation
   VERSION: V16.2.3-2026-01-10T21:40:00Z - Namespace-based (NO CLASS)
*/

#include "Animations.h"
#include "ThemeManager.h"
#include "Config.h"
#include <FastLED.h>

// V16.2.3-2026-01-10T21:40:00Z - Procedural animations in namespace (NOT a class!)

extern ThemeManager themeManager;

// V16.4.14 - Snow reads white for Christmas (its traditional look); every other
// theme gets its own palette color instead.
static CRGB snowColorForCurrentTheme() {
    if (themeManager.getCurrentTheme() == THEME_CHRISTMAS) {
        return CRGB(220, 240, 255);
    }
    return themeManager.getColor1();
}

namespace Animations {

// Chase animation - diagonal lines bouncing
void chase(MatrixDisplay* disp) {
    static int position = 0;
    static int direction = 1;
    static int colorIndex = 0;
    static unsigned long lastUpdate = 0;
    
    unsigned long now = millis();
    if (now - lastUpdate < 50) return;
    lastUpdate = now;
    
    disp->clear();
    
    CRGB colors[] = {themeManager.getColor1(), themeManager.getColor2(), themeManager.getColor3(), CRGB::White};
    
    int spacing = 8;
    // V16.2.4-2026-01-10T21:52:00Z - Use Config.h COLS/ROWS macros
    
    for (int matrix = 0; matrix < 2; matrix++) {
        for (int lineNum = 0; lineNum < 3; lineNum++) {
            int linePosition = position + (lineNum * spacing);
            CRGB lineColor = colors[(colorIndex + lineNum) % 4];
            
            for (int offset = -ROWS; offset < COLS; offset++) {
                if (offset == linePosition) {
                    for (int i = 0; i < ROWS; i++) {
                        int x = offset + i;
                        int y = i;
                        if (x >= 0 && x < COLS && y >= 0 && y < ROWS) {
                            disp->setPixel(matrix, x, y, lineColor);
                        }
                    }
                }
            }
        }
    }
    
    position += direction;
    if (position >= COLS - 1) {
        position = COLS - 1;
        direction = -1;
        colorIndex++;
    } else if (position <= -(ROWS - 1)) {
        position = -(ROWS - 1);
        direction = 1;
        colorIndex++;
    }
    
    disp->show();
}

// Snowfall animation - standard speed
void snowfall(MatrixDisplay* disp) {
    // V16.2.4-2026-01-10T21:52:00Z - Use Config.h COLS/ROWS macros
    const int MAX_FLAKES = 50;
    const CRGB SNOW_WHITE = snowColorForCurrentTheme();
    
    static struct Flake {
        float x, y, dx, dy;
    } flakes[2][MAX_FLAKES];

    static bool initialized = false;
    static unsigned long lastUpdate = 0;

    if (!initialized) {
        for (int m = 0; m < 2; m++) {
            for (int i = 0; i < MAX_FLAKES; i++) {
                flakes[m][i].x = random(COLS);
                flakes[m][i].y = random(ROWS);
                flakes[m][i].dx = (random(200) - 100) / 100.0f;
                flakes[m][i].dy = (random(25) + 25) / 100.0f;
            }
        }
        initialized = true;
    }

    unsigned long now = millis();
    if (now - lastUpdate < 50) return;
    lastUpdate = now;

    disp->clear();

    for (int m = 0; m < 2; m++) {
        for (int i = 0; i < MAX_FLAKES; i++) {
            flakes[m][i].x += flakes[m][i].dx;
            flakes[m][i].y += flakes[m][i].dy;

            if (flakes[m][i].x < 0) flakes[m][i].x = COLS - 1;
            if (flakes[m][i].x >= COLS) flakes[m][i].x = 0;
            if (flakes[m][i].y >= ROWS) {
                flakes[m][i].y = 0;
                flakes[m][i].x = random(COLS);
            }

            int x = (int)flakes[m][i].x;
            int y = (int)flakes[m][i].y;
            if (x >= 0 && x < COLS && y >= 0 && y < ROWS) {
                disp->setPixel(m, x, y, SNOW_WHITE);
            }
        }
    }

    disp->show();
}

// Gentle snowfall - slower
void snowfallGentle(MatrixDisplay* disp) {
    // V16.2.4-2026-01-10T21:52:00Z - Use Config.h COLS/ROWS macros
    const int MAX_FLAKES = 30;
    const CRGB SNOW_WHITE = snowColorForCurrentTheme();
    
    static struct Flake {
        float x, y, dx, dy;
    } flakes[2][MAX_FLAKES];
    
    static bool initialized = false;
    static unsigned long lastUpdate = 0;
    
    if (!initialized) {
        for (int m = 0; m < 2; m++) {
            for (int i = 0; i < MAX_FLAKES; i++) {
                flakes[m][i].x = random(COLS);
                flakes[m][i].y = random(ROWS);
                flakes[m][i].dx = (random(100) - 50) / 100.0f;
                flakes[m][i].dy = (random(15) + 10) / 100.0f;
            }
        }
        initialized = true;
    }

    unsigned long now = millis();
    if (now - lastUpdate < 80) return;
    lastUpdate = now;

    disp->clear();

    for (int m = 0; m < 2; m++) {
        for (int i = 0; i < MAX_FLAKES; i++) {
            flakes[m][i].x += flakes[m][i].dx;
            flakes[m][i].y += flakes[m][i].dy;

            if (flakes[m][i].x < 0) flakes[m][i].x = COLS - 1;
            if (flakes[m][i].x >= COLS) flakes[m][i].x = 0;
            if (flakes[m][i].y >= ROWS) {
                flakes[m][i].y = 0;
                flakes[m][i].x = random(COLS);
            }
            
            int x = (int)flakes[m][i].x;
            int y = (int)flakes[m][i].y;
            if (x >= 0 && x < COLS && y >= 0 && y < ROWS) {
                disp->setPixel(m, x, y, SNOW_WHITE);
            }
        }
    }
    
    disp->show();
}

// Heavy snowfall - faster
void snowfallHeavy(MatrixDisplay* disp) {
    // V16.2.4-2026-01-10T21:52:00Z - Use Config.h COLS/ROWS macros
    const int MAX_FLAKES = 80;
    const CRGB SNOW_WHITE = snowColorForCurrentTheme();
    
    static struct Flake {
        float x, y, dx, dy;
    } flakes[2][MAX_FLAKES];
    
    static bool initialized = false;
    static unsigned long lastUpdate = 0;
    
    if (!initialized) {
        for (int m = 0; m < 2; m++) {
            for (int i = 0; i < MAX_FLAKES; i++) {
                flakes[m][i].x = random(COLS);
                flakes[m][i].y = random(ROWS);
                flakes[m][i].dx = (random(150) - 75) / 100.0f;
                flakes[m][i].dy = (random(20) + 20) / 100.0f;
            }
        }
        initialized = true;
    }

    unsigned long now = millis();
    if (now - lastUpdate < 30) return;
    lastUpdate = now;

    disp->clear();

    for (int m = 0; m < 2; m++) {
        for (int i = 0; i < MAX_FLAKES; i++) {
            flakes[m][i].x += flakes[m][i].dx;
            flakes[m][i].y += flakes[m][i].dy;

            if (flakes[m][i].x < 0) flakes[m][i].x = COLS - 1;
            if (flakes[m][i].x >= COLS) flakes[m][i].x = 0;
            if (flakes[m][i].y >= ROWS) {
                flakes[m][i].y = 0;
                flakes[m][i].x = random(COLS);
            }
            
            int x = (int)flakes[m][i].x;
            int y = (int)flakes[m][i].y;
            if (x >= 0 && x < COLS && y >= 0 && y < ROWS) {
                disp->setPixel(m, x, y, SNOW_WHITE);
            }
        }
    }
    
    disp->show();
}

// Sparkling stars animation
void sparklingStars(MatrixDisplay* disp) {
    // V16.2.4-2026-01-10T21:52:00Z - Use Config.h COLS/ROWS macros
    static unsigned long lastUpdate = 0;
    
    unsigned long now = millis();
    if (now - lastUpdate < 100) return;
    lastUpdate = now;
    
    disp->clear();
    
    int cx = COLS / 2;
    int cy = ROWS / 2;
    CRGB starColor = themeManager.getColor1();

    for (int matrix = 0; matrix < 2; matrix++) {
        // Main star lines
        for (int i = -8; i <= 8; i++) {
            if (cx + i >= 0 && cx + i < COLS) {
                disp->setPixel(matrix, cx + i, cy, starColor);
            }
            if (cy + i >= 0 && cy + i < ROWS) {
                disp->setPixel(matrix, cx, cy + i, starColor);
            }
        }

        // Diagonal lines
        for (int i = -6; i <= 6; i++) {
            if (cx + i >= 0 && cx + i < COLS && cy + i >= 0 && cy + i < ROWS) {
                disp->setPixel(matrix, cx + i, cy + i, starColor);
                disp->setPixel(matrix, cx + i, cy - i, starColor);
            }
        }
        
        // Random sparkles
        for (int i = 0; i < 20; i++) {
            int x = random(COLS);
            int y = random(ROWS);
            if (random(2)) {
                disp->setPixel(matrix, x, y, CRGB::White);
            }
        }
    }
    
    disp->show();
}

// V16.4.14 - Color Wave: horizontal sweep cycling through the active theme's palette
void colorWave(MatrixDisplay* disp) {
    static unsigned long lastUpdate = 0;
    static uint8_t waveOffset = 0;

    unsigned long now = millis();
    if (now - lastUpdate < 40) return;
    lastUpdate = now;

    CRGB c1, c2, c3;
    if (themeManager.getCurrentTheme() == THEME_HALLOWEEN) {
        // V16.4.14 - Spookier wave: stay in the blue/purple range instead of the
        // theme's usual orange/purple/green palette.
        c1 = CRGB(0, 60, 255);   // electric blue
        c2 = CRGB(138, 0, 226);  // vivid purple
        c3 = CRGB(60, 0, 130);   // deep indigo
    } else {
        c1 = themeManager.getColor1();
        c2 = themeManager.getColor2();
        c3 = themeManager.getColor3();
    }

    for (int m = 0; m < 2; m++) {
        for (int x = 0; x < COLS; x++) {
            uint8_t pos = waveOffset + (m * COLS + x) * 4;
            // Three 85-wide bands: c1->c2->c3->c1, blended smoothly across each band.
            CRGB c;
            if (themeManager.getCurrentTheme() == THEME_CHRISTMAS) {
                // Christmas: plain red and green bars that fade up and down with dark
                // gaps between them (no yellow/brown blend), peak capped at 200. Far
                // less lit area and no white-ish blends, so a much lighter power draw.
                uint8_t p = pos & 127;                       // position within a 128-wide bar
                uint8_t tri = (p < 64) ? p * 4 : (127 - p) * 4;  // 0..252..0
                c = (pos < 128) ? CRGB(200, 0, 0) : CRGB(0, 150, 0);
                c.nscale8(tri);
            } else if (pos < 85) {
                c = blend(c1, c2, pos * 3);
            } else if (pos < 170) {
                c = blend(c2, c3, (pos - 85) * 3);
            } else {
                c = blend(c3, c1, (pos - 170) * 3);
            }
            // V16.4.15 - Power: light only every other LED instead of the full
            // column. Even columns light even rows, odd columns light odd rows,
            // so roughly half the panel is lit at once (was all 500/matrix,
            // continuously, at ~40ms refresh) instead of a sustained full-panel draw.
            // colorWave never clears the display, so the skipped half must be
            // explicitly written black (truly off, draws no current) rather than
            // left alone, or it would keep showing whatever content ran before.
            for (int y = 0; y < ROWS; y++) {
                bool lit = (y % 2) == (x % 2);
                disp->setPixel(m, x, y, lit ? c : CRGB::Black);
            }
        }
    }

    waveOffset += 3;
    disp->show();
}

} // namespace Animations
