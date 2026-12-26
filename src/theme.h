#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

// ==============================================================================
// SENSORSVIEW WEATHER DASHBOARD - THEME SELECTION
// Change THEME_DARK to 1 for Dark Theme, or 0 for Light Theme
// ==============================================================================
#define THEME_DARK 1

#if THEME_DARK
// ==============================================================================
// 🌙 DARK THEME (Modern Slate Dark Dashboard - Currently Active)
// ==============================================================================
#define COLOR_BG        0x0841  // Screen background: Very dark charcoal blue (#0B0F19)
#define COLOR_CARD      0x10A2  // Card surface: Dark slate card (#121926)
#define COLOR_CARD_HL   0x18C4  // Highlighted card surface (#1A2234)
#define COLOR_BORDER    0x2965  // Card borders and dividers (#2A374D)
#define COLOR_ACCENT    0x07FF  // Brand & highlights: Electric Cyan (#06B6D4)
#define COLOR_TEXT      0xFFFF  // Main numbers & primary text: Pure Crisp White (#FFFFFF)
#define COLOR_MUTED     0x9CF3  // Metric labels & secondary text: Slate grey (#94A3B8)
#define COLOR_ORANGE    0xFD20  // 12H Time clock & High temp: Warm Amber (#F97316)
#define COLOR_GREEN     0x2FE0  // Location (Gwalior) & status: Bright Emerald (#10B981)
#define COLOR_BLUE      0x3DFF  // Rain probability & dew point: Vivid Sky Blue (#38BDF8)
#define COLOR_RED       0xF800  // Weather alerts & API errors: Bright Red (#EF4444)
#define COLOR_PURPLE    0xD9BF  // UV Index badge: Vibrant Purple (#A855F7)
#define COLOR_CLOUD     0xFFFF  // Cloud icons fill: Crisp White (#FFFFFF)
#define COLOR_CYAN      0x07FF  // Cyan highlight (#06B6D4)
#define COLOR_YELLOW    0xFFE0  // Yellow highlight (#FACC15)

#else
// ==============================================================================
// ☀️ LIGHT THEME (Modern High-Contrast Clean Dashboard - Alternative)
// ==============================================================================
#define COLOR_BG        0xEF7E  // Screen background: Soft light slate (#EBEFF2)
#define COLOR_CARD      0xFFFF  // Card surface: Pure crisp white (#FFFFFF)
#define COLOR_CARD_HL   0xE73C  // Highlighted card surface (#E5E7EB)
#define COLOR_BORDER    0xCD5C  // Card borders and dividers (#CBD5E1)
#define COLOR_ACCENT    0x02B5  // Brand & highlights: Royal / Sky Blue (#0284C7)
#define COLOR_TEXT      0x0000  // Main numbers & primary text: Pure Black (#000000)
#define COLOR_MUTED     0x63B1  // Metric labels & secondary text: Slate grey (#64748B)
#define COLOR_ORANGE    0xDBC0  // 12H Time clock & High temp: Warm Amber (#D97706)
#define COLOR_GREEN     0x1529  // Location (Gwalior) & status: Forest Green (#16A34A)
#define COLOR_BLUE      0x0374  // Rain probability & dew point: Ocean Blue (#0369A1)
#define COLOR_RED       0xD945  // Weather alerts & API errors: Crimson Red (#DC2626)
#define COLOR_PURPLE    0x79D5  // UV Index badge: Royal Purple (#7C3AED)
#define COLOR_CLOUD     0x9536  // Cloud icons fill: Slate Cloud (#94A3B8)
#define COLOR_CYAN      0x02B5  // Royal Blue (#0284C7)
#define COLOR_YELLOW    0xCA00  // Amber / Dark Yellow (#CA8A04)

#endif
