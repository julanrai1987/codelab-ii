#pragma once

#include "ofMain.h"
#include "CountryApiHandler.h"
#include "CountryData.h"

// Main openFrameworks application class for Country Facts
class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;

private:
    CountryApiHandler apiHandler;
    CountryData currentCountry;
    std::string searchInput = "";
    bool hasSearched = false;

    ofRectangle searchButtonRect;
    ofRectangle resetButtonRect;

    // Updates button positions to match the current window width
    void updateButtonLayout();

    // Draws a rounded button with hover highlight
    void drawButton(const ofRectangle& rect, const std::string& label, const ofColor& baseColor) const;

    // Triggers an API lookup using the current searchInput
    void performSearch();

    // Clears the search input and resets the results card
    void resetSearch();

    // Formats a population integer with thousands separators (e.g. 125,836,021)
    std::string formatPopulation(long long population) const;
};
