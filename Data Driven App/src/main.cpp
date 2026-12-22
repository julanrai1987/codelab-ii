#include "ofMain.h"
#include "ofApp.h"

int main() {
    // Set up 800 X 600 window with OpenGL context and run the application
    ofSetupOpenGL(800, 600, OF_WINDOW);
    ofRunApp(new ofApp());
}
