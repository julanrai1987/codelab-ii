#include "ofApp.h"
#include <algorithm>
#ifdef TARGET_WIN32
#include <windows.h>
#endif

namespace {
    const float MENU_BAR_HEIGHT = 28.0f;
    const float MENU_TAB_WIDTH = 56.0f;
    const float DROPDOWN_WIDTH = 164.0f;
    const float DROPDOWN_ITEM_HEIGHT = 28.0f;
    const float STATUS_BAR_HEIGHT = 26.0f;
}

void ofApp::setup() {
    ofSetWindowTitle("Country Facts");
    ofBackground(24, 28, 36);
    logoImage.load("images/logo.png");
    titleFont.load("fonts/segoeuib.ttf", 19, true, true);
    bodyFont.load("fonts/segoeui.ttf", 12, true, true);
    labelFont.load("fonts/segoeui.ttf", 10, true, true);
    updateLayout();

#ifdef TARGET_WIN32
    HWND hwnd = ofGetWin32Window();
    HICON hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(102));
    if (hwnd && hIcon) {
        SendMessage(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIcon));
        SendMessage(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIcon));
    }
#endif
}

void ofApp::update() {
}

void ofApp::draw() {
    updateLayout();

    const float marginX = 60.0f;
    const float cardWidth = ofGetWidth() - (marginX * 2.0f);
    const float inputWidth = searchButtonRect.x - marginX - 12.0f;

    // Header with optional app logo
    float titleX = marginX;
    if (logoImage.isAllocated()) {
        ofSetColor(255);
        logoImage.draw(marginX, 50, 34, 34);
        titleX += 44.0f;
    }
    ofSetColor(240, 244, 250);
    drawText(titleFont, "COUNTRY FACTS", titleX, 76);
    ofSetColor(160, 170, 185);
    drawText(labelFont, "Type a country name and press ENTER or click Search", marginX, 102);

    // Search input box
    ofSetColor(40, 46, 58);
    ofDrawRectRounded(marginX, 124, inputWidth, 44, 6);
    ofNoFill();
    ofSetColor(90, 140, 220);
    ofDrawRectRounded(marginX, 124, inputWidth, 44, 6);
    ofFill();

    // Blinking cursor every 0.5 seconds
    bool showCursor = !showAboutModal && (static_cast<int>(ofGetElapsedTimef() * 2.0f) % 2) == 0;
    std::string displayInput = searchInput + (showCursor ? "|" : "");
    ofSetColor(255);
    drawText(bodyFont, displayInput, marginX + 16, 152);

    // Action buttons
    drawButton(searchButtonRect, "Search", ofColor(62, 124, 214));
    drawButton(resetButtonRect, "Reset", ofColor(72, 80, 96));

    drawQuickChips();

    // Results / status card
    const float cardY = 228.0f;
    const float cardHeight = 260.0f;
    ofSetColor(34, 39, 50);
    ofDrawRectRounded(marginX, cardY, cardWidth, cardHeight, 8);

    if (!hasSearched) {
        ofSetColor(160, 170, 185);
        drawText(bodyFont, "Try searching for a country above or click a quick-pick chip.", marginX + 24, cardY + 52);
    } else if (currentCountry.isValid) {
        ofSetColor(145, 158, 178);
        drawText(labelFont, "COUNTRY OVERVIEW", marginX + 24, cardY + 34);
        ofSetColor(110, 210, 160);
        drawText(titleFont, currentCountry.countryName, marginX + 24, cardY + 66);

        if (flagImage.isAllocated()) {
            const float flagW = 92.0f;
            const float flagH = 56.0f;
            const float flagX = marginX + cardWidth - flagW - 24.0f;
            const float flagY = cardY + 20.0f;

            ofSetColor(255);
            flagImage.draw(flagX, flagY, flagW, flagH);
            ofNoFill();
            ofSetColor(75, 84, 102);
            ofDrawRectangle(flagX, flagY, flagW, flagH);
            ofFill();
        }

        ofSetColor(52, 60, 76);
        ofDrawLine(marginX + 24, cardY + 92, marginX + cardWidth - 24, cardY + 92);

        const float tileGap = 16.0f;
        const float innerWidth = cardWidth - 48.0f;
        const float tileWidth = (innerWidth - tileGap * 2.0f) / 3.0f;
        const float tileY = cardY + 112.0f;
        const float tileHeight = 124.0f;

        drawStatTile(marginX + 24.0f, tileY, tileWidth, tileHeight,
            "CAPITAL CITY", currentCountry.capitalCity);
        drawStatTile(marginX + 24.0f + tileWidth + tileGap, tileY, tileWidth, tileHeight,
            "POPULATION", formatPopulation(currentCountry.population));
        drawStatTile(marginX + 24.0f + (tileWidth + tileGap) * 2.0f, tileY, tileWidth, tileHeight,
            "CURRENCY", currentCountry.currencyName, currentCountry.currencyCode);
    } else {
        ofSetColor(255, 110, 110);
        drawText(titleFont, "Error", marginX + 24, cardY + 52);
        ofSetColor(235, 190, 190);
        drawText(bodyFont, currentCountry.errorMessage, marginX + 24, cardY + 94);
    }

    drawStatusBar();

    // Draw top menu bar and modal last so they layer above main content
    drawMenuBar();
    if (showAboutModal) {
        drawAboutModal();
    }
}

void ofApp::keyPressed(int key) {
    if (key == OF_KEY_ESC) {
        if (showAboutModal) {
            showAboutModal = false;
        } else if (activeMenu != ActiveMenu::None) {
            activeMenu = ActiveMenu::None;
        }
        return;
    }

    if (showAboutModal) {
        return;
    }

    if (key == OF_KEY_RETURN) {
        activeMenu = ActiveMenu::None;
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

    float fx = static_cast<float>(x);
    float fy = static_cast<float>(y);

    if (showAboutModal) {
        if (aboutCloseRect.inside(fx, fy)) {
            showAboutModal = false;
        }
        return;
    }

    if (handleMenuClick(fx, fy)) {
        return;
    }

    if (searchButtonRect.inside(fx, fy)) {
        performSearch();
        return;
    }

    if (resetButtonRect.inside(fx, fy)) {
        resetSearch();
        return;
    }

    for (std::size_t i = 0; i < quickChipRects.size() && i < quickCountries.size(); ++i) {
        if (quickChipRects[i].inside(fx, fy)) {
            searchInput = quickCountries[i];
            performSearch();
            return;
        }
    }
}

void ofApp::updateLayout() {
    const float marginX = 60.0f;
    const float buttonY = 124.0f;
    const float buttonWidth = 104.0f;
    const float buttonHeight = 44.0f;
    const float gap = 12.0f;

    float rightEdge = ofGetWidth() - marginX;
    resetButtonRect.set(rightEdge - buttonWidth, buttonY, buttonWidth, buttonHeight);
    searchButtonRect.set(resetButtonRect.x - gap - buttonWidth, buttonY, buttonWidth, buttonHeight);

    quickChipRects.clear();
    float chipX = marginX + 54.0f;
    const float chipY = 184.0f;
    const float chipHeight = 26.0f;
    for (const std::string& country : quickCountries) {
        float chipWidth = getTextWidth(labelFont, country) + 22.0f;
        if (chipX + chipWidth > rightEdge) {
            break;
        }
        quickChipRects.emplace_back(chipX, chipY, chipWidth, chipHeight);
        chipX += chipWidth + 8.0f;
    }

    float modalWidth = 420.0f;
    float modalHeight = 185.0f;
    float modalX = (ofGetWidth() - modalWidth) * 0.5f;
    float modalY = (ofGetHeight() - modalHeight) * 0.5f;
    aboutCloseRect.set(modalX + modalWidth - 104.0f, modalY + modalHeight - 48.0f, 84.0f, 32.0f);
}

void ofApp::drawButton(const ofRectangle& rect, const std::string& label, const ofColor& baseColor) const {
    bool isHovered = !showAboutModal && activeMenu == ActiveMenu::None
        && rect.inside(static_cast<float>(ofGetMouseX()), static_cast<float>(ofGetMouseY()));
    ofColor fillColor = isHovered ? baseColor.getLerped(ofColor(255), 0.18f) : baseColor;

    ofSetColor(fillColor);
    ofDrawRectRounded(rect, 6);

    float textX = rect.x + (rect.width - getTextWidth(bodyFont, label)) * 0.5f;
    float textY = rect.y + (rect.height + 10.0f) * 0.5f;
    ofSetColor(255);
    drawText(bodyFont, label, textX, textY);
}

void ofApp::drawStatTile(float x, float y, float width, float height,
    const std::string& label, const std::string& value, const std::string& badge) const {
    ofSetColor(42, 48, 62);
    ofDrawRectRounded(x, y, width, height, 6);

    // Subtle top accent bar
    ofSetColor(62, 124, 214);
    ofDrawRectangle(x, y, width, 3.0f);

    ofSetColor(145, 158, 178);
    drawText(labelFont, label, x + 16.0f, y + 30.0f);

    ofSetColor(240, 244, 250);
    drawText(bodyFont, value, x + 16.0f, y + 66.0f);

    if (!badge.empty()) {
        float badgeWidth = getTextWidth(labelFont, badge) + 18.0f;
        ofSetColor(55, 76, 112);
        ofDrawRectRounded(x + 16.0f, y + 84.0f, badgeWidth, 24.0f, 4);
        ofSetColor(160, 205, 255);
        drawText(labelFont, badge, x + 25.0f, y + 100.0f);
    }
}

void ofApp::drawQuickChips() const {
    ofSetColor(145, 158, 178);
    drawText(labelFont, "Quick:", 60.0f, 201.0f);

    float mx = static_cast<float>(ofGetMouseX());
    float my = static_cast<float>(ofGetMouseY());

    for (std::size_t i = 0; i < quickChipRects.size() && i < quickCountries.size(); ++i) {
        const ofRectangle& rect = quickChipRects[i];
        bool isHovered = !showAboutModal && activeMenu == ActiveMenu::None && rect.inside(mx, my);

        ofSetColor(isHovered ? ofColor(58, 70, 92) : ofColor(40, 46, 58));
        ofDrawRectRounded(rect, 12);
        ofNoFill();
        ofSetColor(isHovered ? ofColor(100, 150, 230) : ofColor(65, 74, 92));
        ofDrawRectRounded(rect, 12);
        ofFill();

        ofSetColor(225);
        drawText(labelFont, quickCountries[i], rect.x + 11.0f, rect.y + 17.0f);
    }
}

void ofApp::drawStatusBar() const {
    float barY = ofGetHeight() - STATUS_BAR_HEIGHT;
    ofSetColor(32, 37, 48);
    ofDrawRectangle(0, barY, ofGetWidth(), STATUS_BAR_HEIGHT);
    ofSetColor(55, 62, 78);
    ofDrawLine(0, barY, ofGetWidth(), barY);

    ofSetColor(175, 185, 200);
    drawText(labelFont, statusMessage, 16.0f, barY + 17.0f);

    const std::string apiTag = "REST Countries v5";
    float tagX = ofGetWidth() - getTextWidth(labelFont, apiTag) - 16.0f;
    ofSetColor(130, 140, 158);
    drawText(labelFont, apiTag, tagX, barY + 17.0f);
}

void ofApp::drawMenuBar() const {
    // Top bar background and subtle bottom divider
    ofSetColor(32, 37, 48);
    ofDrawRectangle(0, 0, ofGetWidth(), MENU_BAR_HEIGHT);
    ofSetColor(55, 62, 78);
    ofDrawLine(0, MENU_BAR_HEIGHT, ofGetWidth(), MENU_BAR_HEIGHT);

    const ActiveMenu menus[] = { ActiveMenu::File, ActiveMenu::Edit, ActiveMenu::Help };
    const std::string labels[] = { "File", "Edit", "Help" };
    float mx = static_cast<float>(ofGetMouseX());
    float my = static_cast<float>(ofGetMouseY());

    for (int i = 0; i < 3; ++i) {
        ofRectangle tab = getMenuTabRect(menus[i]);
        bool isActive = (activeMenu == menus[i]);
        bool isHovered = !showAboutModal && tab.inside(mx, my);

        if (isActive || isHovered) {
            ofSetColor(isActive ? ofColor(62, 124, 214) : ofColor(50, 57, 72));
            ofDrawRectangle(tab);
        }

        float textX = tab.x + (tab.width - getTextWidth(labelFont, labels[i])) * 0.5f;
        ofSetColor(235);
        drawText(labelFont, labels[i], textX, 19);
    }

    if (activeMenu == ActiveMenu::None) {
        return;
    }

    // Draw open dropdown menu
    ofRectangle activeTab = getMenuTabRect(activeMenu);
    std::vector<std::string> items = getMenuItems(activeMenu);
    float dropHeight = static_cast<float>(items.size()) * DROPDOWN_ITEM_HEIGHT;

    ofSetColor(38, 44, 56);
    ofDrawRectangle(activeTab.x, MENU_BAR_HEIGHT, DROPDOWN_WIDTH, dropHeight);

    for (std::size_t i = 0; i < items.size(); ++i) {
        float itemY = MENU_BAR_HEIGHT + static_cast<float>(i) * DROPDOWN_ITEM_HEIGHT;
        ofRectangle itemRect(activeTab.x, itemY, DROPDOWN_WIDTH, DROPDOWN_ITEM_HEIGHT);

        if (itemRect.inside(mx, my)) {
            ofSetColor(62, 124, 214);
            ofDrawRectangle(itemRect);
        }

        ofSetColor(235);
        drawText(labelFont, items[i], itemRect.x + 12.0f, itemY + 19.0f);
    }

    ofNoFill();
    ofSetColor(75, 84, 102);
    ofDrawRectangle(activeTab.x, MENU_BAR_HEIGHT, DROPDOWN_WIDTH, dropHeight);
    ofFill();
}

void ofApp::drawAboutModal() const {
    // Dimmed backdrop
    ofSetColor(0, 0, 0, 150);
    ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());

    float modalWidth = 420.0f;
    float modalHeight = 185.0f;
    float modalX = (ofGetWidth() - modalWidth) * 0.5f;
    float modalY = (ofGetHeight() - modalHeight) * 0.5f;

    ofSetColor(36, 42, 54);
    ofDrawRectRounded(modalX, modalY, modalWidth, modalHeight, 8);
    ofNoFill();
    ofSetColor(90, 140, 220);
    ofDrawRectRounded(modalX, modalY, modalWidth, modalHeight, 8);
    ofFill();

    if (logoImage.isAllocated()) {
        ofSetColor(255);
        logoImage.draw(modalX + modalWidth - 58, modalY + 20, 38, 38);
    }

    ofSetColor(240);
    drawText(bodyFont, "About Country Facts", modalX + 20, modalY + 36);
    ofSetColor(110, 210, 160);
    drawText(labelFont, "Version 1.0.0", modalX + 20, modalY + 62);
    ofSetColor(180, 190, 205);
    drawText(labelFont, "CodeLab II - Data Driven App (openFrameworks)", modalX + 20, modalY + 88);
    drawText(labelFont, "Data source: REST Countries API v5", modalX + 20, modalY + 112);

    bool okHovered = aboutCloseRect.inside(static_cast<float>(ofGetMouseX()), static_cast<float>(ofGetMouseY()));
    ofSetColor(okHovered ? ofColor(85, 145, 230) : ofColor(62, 124, 214));
    ofDrawRectRounded(aboutCloseRect, 6);
    ofSetColor(255);
    float okTextX = aboutCloseRect.x + (aboutCloseRect.width - getTextWidth(labelFont, "OK")) * 0.5f;
    drawText(labelFont, "OK", okTextX, aboutCloseRect.y + 21);
}

bool ofApp::handleMenuClick(float x, float y) {
    const ActiveMenu menus[] = { ActiveMenu::File, ActiveMenu::Edit, ActiveMenu::Help };

    for (ActiveMenu menu : menus) {
        if (getMenuTabRect(menu).inside(x, y)) {
            activeMenu = (activeMenu == menu) ? ActiveMenu::None : menu;
            return true;
        }
    }

    if (activeMenu != ActiveMenu::None) {
        ofRectangle activeTab = getMenuTabRect(activeMenu);
        std::vector<std::string> items = getMenuItems(activeMenu);

        for (std::size_t i = 0; i < items.size(); ++i) {
            float itemY = MENU_BAR_HEIGHT + static_cast<float>(i) * DROPDOWN_ITEM_HEIGHT;
            ofRectangle itemRect(activeTab.x, itemY, DROPDOWN_WIDTH, DROPDOWN_ITEM_HEIGHT);

            if (itemRect.inside(x, y)) {
                ActiveMenu selectedMenu = activeMenu;
                activeMenu = ActiveMenu::None;
                executeMenuAction(selectedMenu, static_cast<int>(i));
                return true;
            }
        }

        // Click outside closes the open dropdown
        activeMenu = ActiveMenu::None;
        return true;
    }

    return false;
}

void ofApp::executeMenuAction(ActiveMenu menu, int itemIndex) {
    if (menu == ActiveMenu::File) {
        if (itemIndex == 0) {
            resetSearch();
        } else if (itemIndex == 1) {
            ofExit();
        }
    } else if (menu == ActiveMenu::Edit) {
        if (itemIndex == 0) {
            std::string pasted = ofGetClipboardString();
            pasted.erase(std::remove(pasted.begin(), pasted.end(), '\n'), pasted.end());
            pasted.erase(std::remove(pasted.begin(), pasted.end(), '\r'), pasted.end());
            if (pasted.size() > 48) {
                pasted.resize(48);
            }
            searchInput = pasted;
            statusMessage = "Pasted from clipboard";
        } else if (itemIndex == 1) {
            copyResultToClipboard();
        } else if (itemIndex == 2) {
            searchInput.clear();
            statusMessage = "Cleared input";
        }
    } else if (menu == ActiveMenu::Help) {
        if (itemIndex == 0) {
            showAboutModal = true;
        }
    }
}

std::vector<std::string> ofApp::getMenuItems(ActiveMenu menu) const {
    if (menu == ActiveMenu::File) {
        return { "Reset Search", "Exit" };
    }
    if (menu == ActiveMenu::Edit) {
        return { "Paste Country", "Copy Result", "Clear Input" };
    }
    if (menu == ActiveMenu::Help) {
        return { "About Country Facts" };
    }
    return {};
}

ofRectangle ofApp::getMenuTabRect(ActiveMenu menu) const {
    if (menu == ActiveMenu::File) {
        return ofRectangle(0.0f, 0.0f, MENU_TAB_WIDTH, MENU_BAR_HEIGHT);
    }
    if (menu == ActiveMenu::Edit) {
        return ofRectangle(MENU_TAB_WIDTH, 0.0f, MENU_TAB_WIDTH, MENU_BAR_HEIGHT);
    }
    if (menu == ActiveMenu::Help) {
        return ofRectangle(MENU_TAB_WIDTH * 2.0f, 0.0f, MENU_TAB_WIDTH, MENU_BAR_HEIGHT);
    }
    return ofRectangle();
}

void ofApp::performSearch() {
    hasSearched = true;
    flagImage.clear();
    currentCountry = apiHandler.fetchCountry(searchInput);

    if (currentCountry.isValid) {
        statusMessage = "Loaded: " + currentCountry.countryName;
        recordRecentCountry(currentCountry.countryName);
        if (!currentCountry.flagUrl.empty()) {
            flagImage.load(currentCountry.flagUrl);
        }
    } else {
        statusMessage = "Error: " + currentCountry.errorMessage;
    }
}

void ofApp::resetSearch() {
    searchInput.clear();
    hasSearched = false;
    flagImage.clear();
    currentCountry = CountryData();
    statusMessage = "Ready";
}

void ofApp::recordRecentCountry(const std::string& countryName) {
    auto existing = std::find(quickCountries.begin(), quickCountries.end(), countryName);
    if (existing != quickCountries.end()) {
        quickCountries.erase(existing);
    }
    quickCountries.insert(quickCountries.begin(), countryName);
    if (quickCountries.size() > 4) {
        quickCountries.resize(4);
    }
}

void ofApp::copyResultToClipboard() const {
    if (!currentCountry.isValid) {
        return;
    }

    std::string summary = "Country: " + currentCountry.countryName
        + "\nCapital: " + currentCountry.capitalCity
        + "\nPopulation: " + formatPopulation(currentCountry.population)
        + "\nCurrency: " + currentCountry.currencyName;

    if (!currentCountry.currencyCode.empty()) {
        summary += " (" + currentCountry.currencyCode + ")";
    }

    ofSetClipboardString(summary);
}

void ofApp::drawText(const ofTrueTypeFont& font, const std::string& text, float x, float y) const {
    if (font.isLoaded()) {
        font.drawString(text, x, y);
    } else {
        ofDrawBitmapString(text, x, y);
    }
}

float ofApp::getTextWidth(const ofTrueTypeFont& font, const std::string& text) const {
    if (font.isLoaded()) {
        return font.stringWidth(text);
    }
    return static_cast<float>(text.size()) * 8.0f;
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
