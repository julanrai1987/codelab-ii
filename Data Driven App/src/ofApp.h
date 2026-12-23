#pragma once

#include "ofMain.h"
#include "CountryApiHandler.h"
#include "CountryData.h"
#include <vector>

// Main openFrameworks application class for Country Facts
class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;

private:
    enum class ActiveMenu { None, File, Edit, Help };

    CountryApiHandler apiHandler;
    CountryData currentCountry;
    ofImage logoImage;
    ofImage flagImage;
    ofTrueTypeFont titleFont;
    ofTrueTypeFont bodyFont;
    ofTrueTypeFont labelFont;
    std::string searchInput = "";
    bool hasSearched = false;
    std::string statusMessage = "Ready";
    std::vector<std::string> quickCountries = { "Japan", "Brazil", "New Zealand", "Nepal" };
    std::vector<ofRectangle> quickChipRects;

    ActiveMenu activeMenu = ActiveMenu::None;
    bool showAboutModal = false;

    ofRectangle searchButtonRect;
    ofRectangle resetButtonRect;
    ofRectangle aboutCloseRect;

    // Updates button and modal positions to match the current window size
    void updateLayout();

    // Draws a rounded button with hover highlight
    void drawButton(const ofRectangle& rect, const std::string& label, const ofColor& baseColor) const;

    void drawStatTile(float x, float y, float width, float height,
        const std::string& label, const std::string& value, const std::string& badge = "") const;
    void drawMenuBar() const;
    void drawAboutModal() const;
    void drawQuickChips() const;
    void drawStatusBar() const;
    void recordRecentCountry(const std::string& countryName);
    bool handleMenuClick(float x, float y);
    void executeMenuAction(ActiveMenu menu, int itemIndex);
    std::vector<std::string> getMenuItems(ActiveMenu menu) const;
    ofRectangle getMenuTabRect(ActiveMenu menu) const;
    void performSearch();
    void resetSearch();
    void copyResultToClipboard() const;

    // Draws text using a loaded TrueType font with bitmap fallback
    void drawText(const ofTrueTypeFont& font, const std::string& text, float x, float y) const;

    // Measures text width for centering labels
    float getTextWidth(const ofTrueTypeFont& font, const std::string& text) const;

    std::string formatPopulation(long long population) const;
};
