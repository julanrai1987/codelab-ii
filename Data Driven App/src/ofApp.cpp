#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("Country Facts");
    ofBackground(24, 28, 36);
    updateButtonLayout();
}

void ofApp::update() {
}

void ofApp::draw() {
    updateButtonLayout();

    const float marginX = 60.0f;
    const float cardWidth = ofGetWidth() - (marginX * 2.0f);
    const float inputWidth = searchButtonRect.x - marginX - 12.0f;

    // Header
    ofSetColor(240, 244, 250);
    ofDrawBitmapString("COUNTRY FACTS", marginX, 60);
    ofSetColor(160, 170, 185);
    ofDrawBitmapString("Type a country name and press ENTER or click Search", marginX, 85);

    // Search input box
    ofSetColor(40, 46, 58);
    ofDrawRectRounded(marginX, 110, inputWidth, 44, 6);
    ofNoFill();
    ofSetColor(90, 140, 220);
    ofDrawRectRounded(marginX, 110, inputWidth, 44, 6);
    ofFill();

    // Blinking cursor every 0.5 seconds
    bool showCursor = (static_cast<int>(ofGetElapsedTimef() * 2.0f) % 2) == 0;
    std::string displayInput = searchInput + (showCursor ? "|" : "");
    ofSetColor(255);
    ofDrawBitmapString(displayInput, marginX + 16, 137);

    // Action buttons
    drawButton(searchButtonRect, "Search", ofColor(62, 124, 214));
    drawButton(resetButtonRect, "Reset", ofColor(72, 80, 96));

    // Results / status card
    const float cardY = 185.0f;
    const float cardHeight = 250.0f;
    ofSetColor(34, 39, 50);
    ofDrawRectRounded(marginX, cardY, cardWidth, cardHeight, 8);

    if (!hasSearched) {
        ofSetColor(160, 170, 185);
        ofDrawBitmapString("Try searching for Japan, Brazil, or New Zealand.", marginX + 24, cardY + 50);
        return;
    }

    if (currentCountry.isValid) {
        ofSetColor(110, 210, 160);
        ofDrawBitmapString("Country: " + currentCountry.countryName, marginX + 24, cardY + 50);

        ofSetColor(235);
        ofDrawBitmapString("Capital City:  " + currentCountry.capitalCity, marginX + 24, cardY + 100);
        ofDrawBitmapString("Population:    " + formatPopulation(currentCountry.population), marginX + 24, cardY + 135);

        std::string currencyDisplay = currentCountry.currencyName;
        if (!currentCountry.currencyCode.empty()) {
            currencyDisplay += " (" + currentCountry.currencyCode + ")";
        }
        ofDrawBitmapString("Currency:      " + currencyDisplay, marginX + 24, cardY + 170);
    } else {
        ofSetColor(255, 110, 110);
        ofDrawBitmapString("Error", marginX + 24, cardY + 50);
        ofSetColor(235, 190, 190);
        ofDrawBitmapString(currentCountry.errorMessage, marginX + 24, cardY + 90);
    }
}

void ofApp::keyPressed(int key) {
    if (key == OF_KEY_RETURN) {
        performSearch();
        return;
    }

    if (key == OF_KEY_BACKSPACE || key == OF_KEY_DEL) {
        if (!searchInput.empty()) {
            searchInput.pop_back();
        }
        return;
    }

    // Accept printable ASCII characters within the input box width
    if (key >= 32 && key <= 126 && searchInput.size() < 48) {
        searchInput += static_cast<char>(key);
    }
}

void ofApp::mousePressed(int x, int y, int button) {
    if (button != OF_MOUSE_BUTTON_LEFT) {
        return;
    }

    if (searchButtonRect.inside(static_cast<float>(x), static_cast<float>(y))) {
        performSearch();
    } else if (resetButtonRect.inside(static_cast<float>(x), static_cast<float>(y))) {
        resetSearch();
    }
}

void ofApp::updateButtonLayout() {
    const float marginX = 60.0f;
    const float buttonY = 110.0f;
    const float buttonWidth = 104.0f;
    const float buttonHeight = 44.0f;
    const float gap = 12.0f;

    float rightEdge = ofGetWidth() - marginX;
    resetButtonRect.set(rightEdge - buttonWidth, buttonY, buttonWidth, buttonHeight);
    searchButtonRect.set(resetButtonRect.x - gap - buttonWidth, buttonY, buttonWidth, buttonHeight);
}

void ofApp::drawButton(const ofRectangle& rect, const std::string& label, const ofColor& baseColor) const {
    bool isHovered = rect.inside(static_cast<float>(ofGetMouseX()), static_cast<float>(ofGetMouseY()));
    ofColor fillColor = isHovered ? baseColor.getLerped(ofColor(255), 0.18f) : baseColor;

    ofSetColor(fillColor);
    ofDrawRectRounded(rect, 6);

    // Center bitmap text (each character is ~8px wide)
    float textX = rect.x + (rect.width - static_cast<float>(label.size()) * 8.0f) * 0.5f;
    float textY = rect.y + (rect.height + 8.0f) * 0.5f;
    ofSetColor(255);
    ofDrawBitmapString(label, textX, textY);
}

void ofApp::performSearch() {
    hasSearched = true;
    currentCountry = apiHandler.fetchCountry(searchInput);
}

void ofApp::resetSearch() {
    searchInput.clear();
    hasSearched = false;
    currentCountry = CountryData();
}

std::string ofApp::formatPopulation(long long population) const {
    std::string digits = std::to_string(population);
    int insertPosition = static_cast<int>(digits.length()) - 3;

    while (insertPosition > 0) {
        digits.insert(static_cast<std::size_t>(insertPosition), ",");
        insertPosition -= 3;
    }

    return digits;
}
