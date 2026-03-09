/******************************************************************************
 *
 * Computer Graphics Programming 2025 Project Template v1.0 (1/11/2025)
 *
 * Based on: Animation Controller v1.0 (11/04/2021)
 *
 * Name: Davor      Last Name: Georgiev     ID: 23210954
 * This template provides a basic FPS-limited render loop for an animated scene,
 * plus keyboard handling for smooth game-like control of an object such as a
 * character or vehicle.
 *
 * A simple static lighting setup is provided via initLights(), which is not
 * included in the animationalcontrol.c template. There are no other changes.
 *
 ******************************************************************************/

#define _CRT_SECURE_NO_DEPRECATE

#include <Windows.h>
#include <freeglut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// Used for materials
GLfloat ambient[4];
GLfloat diffuse[4];
GLfloat specular[4];
GLfloat shininess;

/******************************************************************************
 * Animation & Timing Setup
 ******************************************************************************/

#define TARGET_FPS 60
const unsigned int FRAME_TIME = 1000 / TARGET_FPS;
const float FRAME_TIME_SEC = (1000 / TARGET_FPS) / 1000.0f;
unsigned int frameStartTime = 0;

// Determine the size of the grid and gaps between squares
int gridSize = 200;
float gridSpace = 1.0f;

// Determine the speed and angle of both the main and back rotors on helicopter
float mainRotorAngle = 0.0f;
float backRotorAngle = 0.0f;
float mainRotorSpeed = 0.0f;
float backRotorSpeed = 0.0f;

// Determine the rate of acceleration of both rotors on helicopter and caps the max speed they can spin at
const float ROTOR_ACCEL = 10.0f;
const float ROTOR_MAX_SPEED = 2500.0f;

// Determine the angle of lighthouse's light and speed of rotating the light
float lighthouseLightAngle = 0.0f;     
const float LIGHTHOUSE_ROT_SPEED = 45.0f;  

// Determine the angle of windmill's blades and the speed they rotate
float windmillAngle = 0.0f;
const float WINDMILL_ROT_SPEED = 60.0f; 

// Determine the offest of river's texture and move it at a constant speed
float riverMoveOffset = 0.0f;
const float RIVER_MOVE_SPEED = 0.1f; 

/******************************************************************************
 * Some Simple Definitions of Motion
 ******************************************************************************/

#define MOTION_NONE 0
#define MOTION_CLOCKWISE -1
#define MOTION_ANTICLOCKWISE 1
#define MOTION_BACKWARD -1
#define MOTION_FORWARD 1
#define MOTION_LEFT -1
#define MOTION_RIGHT 1
#define MOTION_DOWN -1
#define MOTION_UP 1

typedef struct {
    int Yaw;
    int Surge;
    int Sway;
    int Heave;
} motionstate4_t;

/******************************************************************************
 * Keyboard Input Handling Setup
 ******************************************************************************/

typedef enum {
    KEYSTATE_UP = 0,
    KEYSTATE_DOWN
} keystate_t;

typedef struct {
    keystate_t MoveForward;
    keystate_t MoveBackward;
    keystate_t MoveLeft;
    keystate_t MoveRight;
    keystate_t MoveUp;
    keystate_t MoveDown;
    keystate_t TurnLeft;
    keystate_t TurnRight;
} motionkeys_t;

motionkeys_t motionKeyStates = { KEYSTATE_UP, KEYSTATE_UP, KEYSTATE_UP, KEYSTATE_UP,
                                 KEYSTATE_UP, KEYSTATE_UP, KEYSTATE_UP, KEYSTATE_UP };

motionstate4_t keyboardMotion = { MOTION_NONE, MOTION_NONE, MOTION_NONE, MOTION_NONE };

#define KEY_MOVE_FORWARD 'w'
#define KEY_MOVE_BACKWARD 's'
#define KEY_MOVE_LEFT 'a'
#define KEY_MOVE_RIGHT 'd'
#define KEY_RENDER_FILL 'l'
#define KEY_EXIT 27

#define SP_KEY_MOVE_UP GLUT_KEY_UP
#define SP_KEY_MOVE_DOWN GLUT_KEY_DOWN
#define SP_KEY_TURN_LEFT GLUT_KEY_LEFT
#define SP_KEY_TURN_RIGHT GLUT_KEY_RIGHT

/******************************************************************************
 * GLUT Callback Prototypes
 ******************************************************************************/

void display(void);
void reshape(int width, int h);
void keyPressed(unsigned char key, int x, int y);
void specialKeyPressed(int key, int x, int y);
void keyReleased(unsigned char key, int x, int y);
void specialKeyReleased(int key, int x, int y);
void idle(void);

/******************************************************************************
 * Animation-Specific Function Prototypes
 ******************************************************************************/

void main(int argc, char **argv);
void init(void);
void think(void);
void initLights(void);
void drawGrid(void);
void drawHelicopter(void);
void drawMainBody(void);
void drawCockpit(void);
void drawTopRotor(float mainRotorAngle);
void drawRotorShaft(void);
void drawBackTail(void);
void drawBackRotor(float backRotorAngle);
void drawLandingGear(void);
void drawLightHouse(void);
void drawLightHouseBase(void);
void drawLightHouseRoof(void);
void drawLightHouseLightbulb(void);
void loadImage(void);
void drawTrees(void);
void drawLeaves(void);
void drawBark(void);
void drawWindmill(void);
void drawWindmillBase(void);
void drawWindmillBlades(float rotation);
void drawHelipad(void);
void drawHeliLetter(void);
void drawHeliBase(void);
void drawRock(void);
void scatterRocks(void);
void drawRiver();


/******************************************************************************
 * Animation-Specific Setup
 ******************************************************************************/

int renderFillEnabled = 1;
float copterX = 0.0f;
float copterY = 0.0f;
float copterZ = 0.0f;
float copterYaw = 0.0f;

const float movementSpeed = 10.0f;
const float turnSpeed = 60.0f;

// Image/texture size
int imageWidth, imageHeight;
// The current image/texture being used
GLubyte* imageData;
// Initialise texture IDs for every texture
GLuint grassTextureID;
GLuint leavesTextureID;
GLuint woodTextureID;
GLuint rockTextureID;
GLuint riverTextureID;

/******************************************************************************
 * Entry Point
 ******************************************************************************/

void main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1000, 800);
    glutCreateWindow("Animation");

    init();
    glutSetKeyRepeat(GLUT_KEY_REPEAT_OFF);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyPressed);
    glutSpecialFunc(specialKeyPressed);
    glutKeyboardUpFunc(keyReleased);
    glutSpecialUpFunc(specialKeyReleased);
    glutIdleFunc(idle);

    frameStartTime = (unsigned int)glutGet(GLUT_ELAPSED_TIME);
    glutMainLoop();
}

/******************************************************************************
 * GLUT Callbacks
 ******************************************************************************/

void display(void)
{
    glEnable(GL_DEPTH_TEST);
    glClearDepth(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Determine camera offest positions
    const float CAMERA_BACK_OFFSET = 15.0f;
    const float CAMERA_UP_OFFSET = 5.0f;
    const float CAMERA_SIDE_OFFSET = 0.0f;

    // Convert degrees to radians
    float yawRad = copterYaw * (3.14159265f / 180.0f);

    // Position camera behind and a little above the helicopter
    double camX = copterX - sin(yawRad) * CAMERA_BACK_OFFSET;
    double camY = copterY + CAMERA_UP_OFFSET;
    double camZ = copterZ - cos(yawRad) * CAMERA_BACK_OFFSET;

    // Position camera to always look directly at helicopter at all times
    float lookX = copterX;
    float lookY = copterY;
    float lookZ = copterZ;

    // Apply parameters defined above
    gluLookAt(camX, camY, camZ, lookX, lookY, lookZ, 0, 1, 0);

    // Draw all objects onto scene
    drawGrid();
    drawHelicopter();
    drawLightHouse();
    drawTrees();
    drawWindmill();
    drawHelipad();
    scatterRocks();
    drawRiver();

    // Set direction for ambient lighting
    GLfloat sunDirection[] = { -1.0f, 0.2f, -0.2f, 0.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);

    glutSwapBuffers();
}

void reshape(int width, int h)
{
    float aspect = (float)width / (float)h;
    glViewport(0, 0, width, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, aspect, 0.1, 1000.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyPressed(unsigned char key, int x, int y)
{
    switch (tolower(key)) {
    case KEY_MOVE_FORWARD:
        motionKeyStates.MoveForward = KEYSTATE_DOWN;
        keyboardMotion.Surge = MOTION_FORWARD;
        break;
    case KEY_MOVE_BACKWARD:
        motionKeyStates.MoveBackward = KEYSTATE_DOWN;
        keyboardMotion.Surge = MOTION_BACKWARD;
        break;
    case KEY_MOVE_LEFT:
        motionKeyStates.MoveLeft = KEYSTATE_DOWN;
        keyboardMotion.Sway = MOTION_LEFT;
        break;
    case KEY_MOVE_RIGHT:
        motionKeyStates.MoveRight = KEYSTATE_DOWN;
        keyboardMotion.Sway = MOTION_RIGHT;
        break;
    case KEY_RENDER_FILL:
        renderFillEnabled = !renderFillEnabled;
        break;
    case KEY_EXIT:
        exit(0);
        break;
    }
}

void specialKeyPressed(int key, int x, int y)
{
    switch (key) {
    case SP_KEY_MOVE_UP:
        motionKeyStates.MoveUp = KEYSTATE_DOWN;
        keyboardMotion.Heave = MOTION_UP;
        break;
    case SP_KEY_MOVE_DOWN:
        motionKeyStates.MoveDown = KEYSTATE_DOWN;
        keyboardMotion.Heave = MOTION_DOWN;
        break;
    case SP_KEY_TURN_LEFT:
        motionKeyStates.TurnLeft = KEYSTATE_DOWN;
        keyboardMotion.Yaw = MOTION_ANTICLOCKWISE;
        break;
    case SP_KEY_TURN_RIGHT:
        motionKeyStates.TurnRight = KEYSTATE_DOWN;
        keyboardMotion.Yaw = MOTION_CLOCKWISE;
        break;
    }
}

void keyReleased(unsigned char key, int x, int y)
{
    switch (tolower(key)) {
    case KEY_MOVE_FORWARD:
        motionKeyStates.MoveForward = KEYSTATE_UP;
        keyboardMotion.Surge = (motionKeyStates.MoveBackward == KEYSTATE_DOWN) ? MOTION_BACKWARD : MOTION_NONE;
        break;
    case KEY_MOVE_BACKWARD:
        motionKeyStates.MoveBackward = KEYSTATE_UP;
        keyboardMotion.Surge = (motionKeyStates.MoveForward == KEYSTATE_DOWN) ? MOTION_FORWARD : MOTION_NONE;
        break;
    case KEY_MOVE_LEFT:
        motionKeyStates.MoveLeft = KEYSTATE_UP;
        keyboardMotion.Sway = (motionKeyStates.MoveRight == KEYSTATE_DOWN) ? MOTION_RIGHT : MOTION_NONE;
        break;
    case KEY_MOVE_RIGHT:
        motionKeyStates.MoveRight = KEYSTATE_UP;
        keyboardMotion.Sway = (motionKeyStates.MoveLeft == KEYSTATE_DOWN) ? MOTION_LEFT : MOTION_NONE;
        break;
    }
}

void specialKeyReleased(int key, int x, int y)
{
    switch (key) {
    case SP_KEY_MOVE_UP:
        motionKeyStates.MoveUp = KEYSTATE_UP;
        keyboardMotion.Heave = (motionKeyStates.MoveDown == KEYSTATE_DOWN) ? MOTION_DOWN : MOTION_NONE;
        break;
    case SP_KEY_MOVE_DOWN:
        motionKeyStates.MoveDown = KEYSTATE_UP;
        keyboardMotion.Heave = (motionKeyStates.MoveUp == KEYSTATE_DOWN) ? MOTION_UP : MOTION_NONE;
        break;
    case SP_KEY_TURN_LEFT:
        motionKeyStates.TurnLeft = KEYSTATE_UP;
        keyboardMotion.Yaw = (motionKeyStates.TurnRight == KEYSTATE_DOWN) ? MOTION_CLOCKWISE : MOTION_NONE;
        break;
    case SP_KEY_TURN_RIGHT:
        motionKeyStates.TurnRight = KEYSTATE_UP;
        keyboardMotion.Yaw = (motionKeyStates.TurnLeft == KEYSTATE_DOWN) ? MOTION_ANTICLOCKWISE : MOTION_NONE;
        break;
    }
}

void idle(void)
{
    unsigned int frameTimeElapsed = (unsigned int)glutGet(GLUT_ELAPSED_TIME) - frameStartTime;
    if (frameTimeElapsed < FRAME_TIME) {
        unsigned int timeLeft = FRAME_TIME - frameTimeElapsed;
        Sleep(timeLeft);
    }
    frameStartTime = glutGet(GLUT_ELAPSED_TIME);
    think();
    glutPostRedisplay();
}

/******************************************************************************
 * Animation-Specific Functions
 ******************************************************************************/

void drawGrid(void)
{
    int halfGrid = gridSize / 2;

    // Enable and apply grass texture
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, grassTextureID);

    // Toggle between wireframe and normal mode
    if (renderFillEnabled) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    // Draw grid using quads
    glBegin(GL_QUADS);
    for (int i = -halfGrid; i < halfGrid; i++) {
        for (int j = -halfGrid; j < halfGrid; j++) {
            // Convert grid position to scene coordinates
            float x = i * gridSpace;
            float z = j * gridSpace;

            // Setup material so light reflects on texture
            GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
            GLfloat shininess = 2.0f;

            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
            glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

            // Calculate texture coords for tiles to repeat texture across grid
            float s0 = ((float)(i + halfGrid) / gridSize) * 10.0f;
            float t0 = ((float)(j + halfGrid) / gridSize) * 10.0f;
            float s1 = ((float)(i + 1 + halfGrid) / gridSize) * 10.0f;
            float t1 = ((float)(j + 1 + halfGrid) / gridSize) * 10.0f;

            // Draw 1 quad
            glNormal3f(0, 1, 0);
            glTexCoord2f(s0, t0); glVertex3f(x, 0, z);
            glTexCoord2f(s1, t0); glVertex3f(x + gridSpace, 0, z);
            glTexCoord2f(s1, t1); glVertex3f(x + gridSpace, 0, z + gridSpace);
            glTexCoord2f(s0, t1); glVertex3f(x, 0, z + gridSpace);
        }
    }
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

// Call all helicopter functions to form a hierarchal model
void drawHelicopter()
{
    glPushMatrix();

        glTranslatef(copterX, copterY, copterZ);
        glTranslatef(0.0f, 1.5f, 0.0f);
        glRotatef(-90, 0, 1, 0);
        glRotatef(copterYaw, 0, 1, 0);
       
        drawMainBody();
        drawCockpit();
        drawTopRotor(mainRotorAngle);
        drawRotorShaft();
        drawBackTail();
        drawBackRotor(backRotorAngle);
        drawLandingGear();

    glPopMatrix();
}

// Draw main body/chasis of helicopter
void drawMainBody()
{
    glPushMatrix();

        GLfloat ambient[] = { 0.05f, 0.00f, 0.00f, 1.0f };
        GLfloat diffuse[] = { 0.7f, 0.1f, 0.1f, 1.0f };
        GLfloat specular[] = { 0.5f, 0.25f, 0.25f, 1.0f };
        GLfloat shininess = 64.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glScalef(1.7f, 1.0f, 1.0f);
        glutSolidSphere(1.2f, 40, 20);

    glPopMatrix();
}

// Draw cockpit of helicopter
void drawCockpit()
{
    glPushMatrix();

        GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glTranslatef(1.2f, 0.3f, 0.0f);
        glutSolidSphere(0.8f, 20, 50);

    glPopMatrix();
}

// Draw Main/Top rotor of helicopter
void drawTopRotor(float mainRotorAngle)
{
    glPushMatrix();

        GLfloat ambient[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat diffuse[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat specular[] = { 0.0f, 0.0f, 0.0f, 0.0f };

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glTranslatef(0.0f, 1.3f, 0.0f);
    
        glRotatef(mainRotorAngle, 0, 1, 0);
        glScalef(0.1f, 0.05f, 7.0f);
        glutSolidCube(1.0f);

    glPopMatrix();
}

// Draw ball to hold main/top rotors
void drawRotorShaft()
{
    glPushMatrix();

        glTranslatef(0.0f, 1.2f, 0.0f);
        glScalef(0.2f, 0.1f, 0.4f);
        glutSolidSphere(1.0f, 20, 20);

    glPopMatrix();
}

// Draw back/small rotor of helicopter
void drawBackRotor(float backRotorAngle)
{
    glPushMatrix();

        GLfloat ambient[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat diffuse[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat specular[] = { 0.0f, 0.0f, 0.0f, 0.0f };

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);

        glTranslatef(-4.5f, 0.0f, 0.3f);
        glRotatef(90, 0, 1, 0);
        glRotatef(backRotorAngle, 1, 0, 0);
        glScalef(0.1f, 0.1f, 1.0f);
        glutSolidCube(1.0);

    glPopMatrix();
}

// Draw back tail of helicopter
void drawBackTail()
{
    glPushMatrix();

        GLfloat ambient[] = { 0.05f, 0.00f, 0.00f, 1.0f };
        GLfloat diffuse[] = { 0.7f, 0.1f, 0.1f, 1.0f };
        GLfloat specular[] = { 0.5f, 0.25f, 0.25f, 1.0f };
        GLfloat shininess = 64.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glTranslatef(-2.5f, 0.0f, 0.0f);
        glScalef(4.0f, 0.5f, 0.5f);
        glutSolidCube(1.0f);

    glPopMatrix();
}

// Draw landing gear/legs of helicopter
void drawLandingGear()
{
    glPushMatrix();
        glTranslatef(0.0f, -1.4f, 0.0f);

        GLfloat ambient[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat diffuse[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat specular[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        GLfloat shininess = 2.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        // Left skid
        glPushMatrix();
            glTranslatef(-0.8f, 0.0f, 0.6f);
            glScalef(1.8f, 0.1f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

        // Right skid
        glPushMatrix();
            glTranslatef(-0.8f, 0.0f, -0.6f);
            glScalef(1.8f, 0.1f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

        // Front vertical supports
        glPushMatrix();
            glTranslatef(-0.4f, 0.5f, 0.6f);
            glScalef(0.1f, 1.0f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
            glTranslatef(-0.4f, 0.5f, -0.6f);
            glScalef(0.1f, 1.0f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

        // Back vertical supports
        glPushMatrix();
            glTranslatef(-1.1f, 0.5f, 0.6f);
            glScalef(0.1f, 1.0f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
            glTranslatef(-1.1f, 0.5f, -0.6f);
            glScalef(0.1f, 1.0f, 0.1f);
            glutSolidCube(1.0);
        glPopMatrix();

    glPopMatrix();
}

// Call all lighthouse functions to form a hierarchal model
void drawLightHouse() 
{
    glPushMatrix();

        glTranslatef(50.0f, 0.0f, 20.0f);
        drawLightHouseBase();
        drawLightHouseRoof();
        drawLightHouseLightbulb();

    glPopMatrix();
}

// Draw lighthouse base building
void drawLightHouseBase() 
{
    glPushMatrix();

        GLfloat ambient[]  = { 0.20f, 0.10f, 0.05f, 1.0f };
        GLfloat diffuse[]  = { 0.35f, 0.25f, 0.10f, 1.0f };
        GLfloat specular[] = { 0.15f, 0.10f, 0.05f, 1.0f };
        GLfloat shininess  = 20.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);


        glTranslatef(2.0f, 0.0f, 2.0f);
        glRotatef(270, 1, 0, 0);
        glutSolidCylinder(3.5f, 40.0f, 100, 20);

    glPopMatrix();

}

// Draw lighthouse roof
void drawLightHouseRoof() 
{
    glPushMatrix();

        GLfloat ambient[] = { 0.35f, 0.25f, 0.15f, 1.0f };
        GLfloat diffuse[] = { 0.70f, 0.50f, 0.25f, 1.0f };
        GLfloat specular[] = { 0.40f, 0.30f, 0.20f, 1.0f };
        GLfloat shininess = 32.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glTranslatef(2.0f, 41.0f, 2.0f);
        glRotatef(270, 1, 0, 0);
        glutSolidCone(3.5f, 10.0f, 50, 20);

    glPopMatrix();

}

// Draw and calculate lighthouse's lightbulb and its lighting
void drawLightHouseLightbulb() 
{
    glPushMatrix();

        glTranslatef(2.0f, 41.0f, 2.0f);

        GLfloat ambient[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 0.9f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 0.8f, 1.0f };
        GLfloat shininess = 32.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glutSolidSphere(1.5f, 50, 20);

        // Put lightsource at bulb's position
        GLfloat lightPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        // Calculate light direction using angle
        GLfloat lightDir[] = { cosf(lighthouseLightAngle * 3.14159f / 180.0f), -0.2f, sinf(lighthouseLightAngle * 3.14159f / 180.0f) };

        // Apply all light parameters
        glLightfv(GL_LIGHT1, GL_POSITION, lightPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, lightDir);
        glLightfv(GL_LIGHT1, GL_AMBIENT, ambient);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, diffuse);
        glLightfv(GL_LIGHT1, GL_SPECULAR, specular);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 50.0f);     
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 10.0f);    
        glEnable(GL_LIGHT1);

    glPopMatrix();
}


// Call all tree related functions to form hierarchal model
void drawTrees() 
{
    // Constant seed for tree placements
    srand(12345);  

    // Determine total amount of trees and area to spawn in
    int treeCount = 75;
    float treeSpawnRange = 195.0f;

    // Loop through and place treeCount amount of trees
    for (int i = 0; i < treeCount; i++) {
        // Random x and z position for each tree in range
        float x = ((float)rand() / RAND_MAX) * treeSpawnRange - treeSpawnRange / 2;
        float z = ((float)rand() / RAND_MAX) * treeSpawnRange - treeSpawnRange / 2;

        // Skip trees in river coords
        if (x > -65 && x < -35 && z > -100 && z < 100)
            continue;

        glPushMatrix();

            glTranslatef(x, 0.0f, z);

            // Vary size of trees
            float treeSizeRandom = 0.8f + (float)(i % 5) * 0.3f;
            glScalef(treeSizeRandom, treeSizeRandom, treeSizeRandom);

            drawBark();
            drawLeaves();

        glPopMatrix();
    }
}


// Draw the base/wood/bark of the tree and apply wood texture
void drawBark() 
{
    glPushMatrix();

        GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat shininess = 2.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, woodTextureID);
        

        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        GLfloat sPlane[] = { 0.3f, 0.0f, 0.3f, 0.0f };
        GLfloat tPlane[] = { 0.0f, 0.3f, 0.0f, 0.0f };
        glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
        glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);

        glRotatef(-90, 1, 0, 0);
        glutSolidCylinder(0.8f, 6.0f, 20, 20);

        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

// Draw the leaves of the tree and apply leaves texture
void drawLeaves() 
{
    glPushMatrix();

        GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat shininess = 2.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, leavesTextureID);
        
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        GLfloat sPlane[] = { 0.25f, 0.0f, 0.25f, 0.0f };
        GLfloat tPlane[] = { 0.0f, 0.25f, 0.0f, 0.0f };
        glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
        glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);

        // Bottom cone
        glTranslatef(0.0f, 6.0f, 0.0f);
        glRotatef(-90, 1, 0, 0);
        glutSolidCone(3.0f, 4.0f, 30, 20);

        // Middle cone
        glTranslatef(0.0f, 0.0f, 2.8f);
        glutSolidCone(2.3f, 3.0f, 30, 20);

        // Top Cone
        glTranslatef(0.0f, 0.0f, 2.2f);
        glutSolidCone(1.6f, 2.5f, 30, 20);

        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

// Call all windmill related functions to form a hierarchal model
void drawWindmill(void)
{
    glPushMatrix();
        glTranslatef(-70.0f, 0.0f, 30.0f);

        drawWindmillBase();
        drawWindmillBlades(windmillAngle);

    glPopMatrix();
}

// Draw base of the windmill and apply materials
void drawWindmillBase(void)
{
    glPushMatrix();

        GLfloat ambient[] = { 0.15f, 0.10f, 0.05f, 1.0f };
        GLfloat diffuse[] = { 0.5f, 0.3f, 0.2f, 1.0f };
        GLfloat specular[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        GLfloat shininess = 32.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
        
        glRotatef(-90, 1, 0, 0);
        glutSolidCylinder(2.0f, 30.0f, 30, 30);

    glPopMatrix();
}

// Draw 4 of the windmill's blades  
void drawWindmillBlades(float rotation)
{
    glPushMatrix();

    GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat shininess = 2.0f;

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

    // Move to the top of tower
    glTranslatef(2.0f, 28.0f, 0.0f);

    // Rotate to face helipad
    glRotatef(90, 0, 1, 0);

    // Apply rotation to blades
    glRotatef(rotation, 0, 0, 1);

    // Connecting sphere
    glutSolidSphere(1.0f, 20, 20);

    // Create 4 blades
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
            glRotatef(i * 90.0f, 0, 0, 1);
            glTranslatef(0.0f, 7.0f, 0.0f);
            glScalef(1.0f, 12.0f, 0.3f);
            glutSolidCube(1.0f);
        glPopMatrix();
    }

    glPopMatrix();
}

// Call all helipad functions to form a hierarchal model
void drawHelipad(void)
{
    glPushMatrix();

        glTranslatef(0.0f, 0.01f, 0.0f); // It bugged at Y = 0.0
        drawHeliLetter();
        drawHeliBase();
   
    glPopMatrix();
}

// Draw the letter "H" for the helipad
void drawHeliLetter() {

    GLfloat ambient[] = { 0.95f, 0.95f, 0.95f, 1.0f };
    GLfloat diffuse[] = { 0.9f, 0.9f, 0.9f, 1.0f };
    GLfloat specular[] = { 0.9f, 0.9f, 0.9f, 1.0f };
    GLfloat shininess = 8.0f;

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

    // Left line
    glPushMatrix();
        glTranslatef(-3.0f, 0.2f, 0.0f);
        glScalef(1.0f, 0.1f, 6.0f);
        glutSolidCube(1.0f);
    glPopMatrix();

    // Right line
    glPushMatrix();
        glTranslatef(3.0f, 0.2f, 0.0f);
        glScalef(1.0f, 0.1f, 6.0f);
        glutSolidCube(1.0f);
    glPopMatrix();

    // Middle line
    glPushMatrix();
        glTranslatef(0.0f, 0.2f, 0.0f);
        glScalef(6.0f, 0.1f, 1.0f);
        glutSolidCube(1.0f);
    glPopMatrix();

}

// Draw the base of the helipad on which "H" is placed on and where the helicopter will land on
void drawHeliBase() 
{
    glPushMatrix();

        GLfloat ambient[] = { 0.15f, 0.15f, 0.15f, 1.0f };
        GLfloat diffuse[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        GLfloat specular[] = { 0.3f, 0.3f, 0.3f, 1.0f };
        GLfloat shininess = 8.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glScalef(12.0f, 0.2f, 12.0f);
        glutSolidCube(1.0f);

    glPopMatrix();
}

// Draw rock and apply its texture
void drawRock()
{
    glPushMatrix();

        GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat shininess = 2.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        // Enable and apply rock texture
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, rockTextureID);

        // Enable and use TexGeni for better texture wrapping
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        GLfloat sPlane[] = { 0.25f, 0.0f, 0.25f, 0.0f };
        GLfloat tPlane[] = { 0.0f, 0.25f, 0.0f, 0.0f };
        glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
        glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);

        // Create rock
        glutSolidSphere(1.0f, 20, 20);

        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

// Spawn rocks in different positions across screen based on seed
void scatterRocks() 
{
    // Consistant seed for rock placements
    srand(12121);  
    // Number of rocks in scene
    int rockCount = 25; 
    // Spawn range of rocks from 0,0
    float rockSpawnRange = 180.0f; 
    // Randomize position of rocks
    for (int i = 0; i < rockCount; i++) {
        float x = ((float)rand() / RAND_MAX) * rockSpawnRange - rockSpawnRange / 2;
        float z = ((float)rand() / RAND_MAX) * rockSpawnRange - rockSpawnRange / 2;
        // Vary sizes of rocks
        float scale = 0.6f + ((float)(i % 5) * 0.3f); 
        // Call earlier function to create rocks with all parameters
        glPushMatrix();
            glTranslatef(x, 0.0f, z);
            glScalef(scale, scale, scale);
            drawRock();
        glPopMatrix();
    }

}

// Draw river on scene, apply texture and offset texture
void drawRiver(void)
{
    glPushMatrix();

        GLfloat ambient[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat shininess = 2.0f;

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, riverTextureID);

        // Position river in the scene
        glTranslatef(-50.0f, 0.01f, 0.0f); // It bugged when at Y = 0.0
        glScalef(1.0f, 1.0f, 1.0f);

        // Determine the width and length of the river
        float width = 15.0f;
        float length = 100.0f;

        // Texture scrolls along axis using offset variable to create motion
        glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glTexCoord2f(0.0f, 0.0f + riverMoveOffset); glVertex3f(-width, 0, -length);
        glTexCoord2f(5.0f, 0.0f + riverMoveOffset); glVertex3f(width, 0, -length);
        glTexCoord2f(5.0f, 5.0f + riverMoveOffset); glVertex3f(width, 0, length);
        glTexCoord2f(0.0f, 5.0f + riverMoveOffset); glVertex3f(-width, 0, length);

        glEnd();
        glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}


void init(void)
{
    initLights();
    // Night sky
    glClearColor(0.02f, 0.02f, 0.06f, 1.0f); 
    // Enable lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glDisable(GL_COLOR_MATERIAL);
    // Enable textures
    glEnable(GL_TEXTURE_2D);
    // Load texture for grass
    loadImage("GrassTex.ppm");
    grassTextureID = createTexture();
    // Load texture for leaves
    loadImage("LeavesTex.ppm");
    leavesTextureID = createTexture();
    // Load texture for wood
    loadImage("WoodTex.ppm");
    woodTextureID = createTexture();
    // Load texture for rocks
    loadImage("RockTex.ppm");
    rockTextureID = createTexture();
    // Load texture for river
    loadImage("RiverTex.ppm");
    riverTextureID = createTexture();

    // Enable fog
    glEnable(GL_FOG);
    {
        // Night sky coloured
        GLfloat fogColor[] = { 0.02f, 0.02f, 0.06f, 1.0f }; 
        glFogfv(GL_FOG_COLOR, fogColor);

        // Set fog mode to exponential
        glFogi(GL_FOG_MODE, GL_EXP2);
        glFogf(GL_FOG_DENSITY, 0.02f);

    }
}

void think(void)
{
    /* Keyboard motion handler: complete this section to make your "player-controlled" object respond to keyboard input. */

    if (keyboardMotion.Yaw != MOTION_NONE) {
        /* TEMPLATE: Turn your object right (clockwise) if .Yaw < 0, or left (anticlockwise) if .Yaw > 0 */
        // Turn right if at max rotor speeds
        if (keyboardMotion.Yaw < 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterYaw -= turnSpeed * FRAME_TIME_SEC;
        }
        // Turn left if at max rotor speeds
        else if (keyboardMotion.Yaw > 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterYaw += turnSpeed * FRAME_TIME_SEC;
        }
    }

    if (keyboardMotion.Surge != MOTION_NONE) {
        /* TEMPLATE: Move your object backward if .Surge < 0, or forward if .Surge > 0 */
        // Move backwards if at max rotor speeds
        float yawRad = copterYaw * (3.1415926f / 180.0f);
        if (keyboardMotion.Surge < 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterX -= sinf(yawRad) * movementSpeed * FRAME_TIME_SEC;
            copterZ -= cosf(yawRad) * movementSpeed * FRAME_TIME_SEC;
        }
       
        else if (keyboardMotion.Surge > 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterX += sinf(yawRad) * movementSpeed * FRAME_TIME_SEC;
            copterZ += cosf(yawRad) * movementSpeed * FRAME_TIME_SEC;
        }
    }

    if (keyboardMotion.Sway != MOTION_NONE) {
        /* TEMPLATE: Move (strafe) your object left if .Sway < 0, or right if .Sway > 0 */
        // Move left if at max rotor speeds
        float yawRad = copterYaw * (3.1415926f / 180.0f);
        if (keyboardMotion.Sway < 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterX += cosf(yawRad) * movementSpeed * FRAME_TIME_SEC;
            copterZ -= sinf(yawRad) * movementSpeed * FRAME_TIME_SEC;
        }
        // Move right if at max rotor speeds
        else if (keyboardMotion.Sway > 0 && mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
            copterX -= cosf(yawRad) * movementSpeed * FRAME_TIME_SEC;
            copterZ += sinf(yawRad) * movementSpeed * FRAME_TIME_SEC;
        }
    }

    if (keyboardMotion.Heave != MOTION_NONE) {
        /* TEMPLATE: Move your object down if .Heave < 0, or up if .Heave > 0 */
        // Ascend if at max rotor speed
        if (keyboardMotion.Heave > 0) {
            if (mainRotorSpeed >= ROTOR_MAX_SPEED && backRotorSpeed >= ROTOR_MAX_SPEED) {
                copterY += movementSpeed * FRAME_TIME_SEC;
            }
        }
        // Descend
        else if (keyboardMotion.Heave < 0) {
            copterY -= movementSpeed * FRAME_TIME_SEC;
            if (copterY < 0.0f)
                copterY = 0.0f;
        }
    }

    // If helicopter on ground AND holding Up Arrow, accelerate rotors
    if (copterY <= 0.0f) {
        // On the ground
        if (keyboardMotion.Heave > 0) {
            // Spin up
            mainRotorSpeed += ROTOR_ACCEL;
            backRotorSpeed += ROTOR_ACCEL;
            if (mainRotorSpeed > ROTOR_MAX_SPEED)
                mainRotorSpeed = ROTOR_MAX_SPEED;
            if (backRotorSpeed > ROTOR_MAX_SPEED)
                backRotorSpeed = ROTOR_MAX_SPEED;
        }
        else {
            // Decelerate if not holding Up Arrow and on ground
            mainRotorSpeed -= ROTOR_ACCEL;
            backRotorSpeed -= ROTOR_ACCEL;
            if (mainRotorSpeed < 0.0f)
                mainRotorSpeed = 0.0f;
            if (backRotorSpeed < 0.0f)
                backRotorSpeed = 0.0f;
        }
    }
    // If helicopter in air, lock rotors to max speed
    else {
        mainRotorSpeed = ROTOR_MAX_SPEED;
        backRotorSpeed = ROTOR_MAX_SPEED;
    }

    // Decelerate when landed
    if (copterY <= 0.0f && mainRotorSpeed > 0.0f && keyboardMotion.Heave == MOTION_NONE) {
        mainRotorSpeed -= ROTOR_ACCEL;
        backRotorSpeed -= ROTOR_ACCEL;
        if (mainRotorSpeed < 0.0f)
            mainRotorSpeed = 0.0f;
        if (backRotorSpeed < 0.0f)
            backRotorSpeed = 0.0f;
    }

    // Spin rotors
    mainRotorAngle += mainRotorSpeed * FRAME_TIME_SEC;
    backRotorAngle += backRotorSpeed * FRAME_TIME_SEC;
    // Rotate lighthouse light
    lighthouseLightAngle += LIGHTHOUSE_ROT_SPEED * FRAME_TIME_SEC;
    if (lighthouseLightAngle > 360.0f)
        lighthouseLightAngle -= 360.0f;
    // Spin windmill blades
    windmillAngle += WINDMILL_ROT_SPEED * FRAME_TIME_SEC;
    if (windmillAngle > 360.0f)
        windmillAngle -= 360.0f;
    // Move river texture
    riverMoveOffset += RIVER_MOVE_SPEED * FRAME_TIME_SEC;
    if (riverMoveOffset > 1.0f) 
        riverMoveOffset -= 1.0f;

}

// Create and apply directional light, like a sun
void initSunLight(void)
{
    GLfloat sunAmbient[] = { 0.1f, 0.07f, 0.1f, 1.0f };
    GLfloat sunDiffuse[] = { 0.3f, 0.25f, 0.4f, 1.0f };
    GLfloat sunSpecular[] = { 0.4f, 0.3f, 0.5f, 1.0f };
    GLfloat sunDirection[] = { -1.0f, 0.2f, -0.2f, 0.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, sunAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunSpecular);
    glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);
    glEnable(GL_LIGHT0);
}

// Enable OpenGL lighting for scene
void initLights(void)
{
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    initSunLight();

    // Set subtle global ambient light level
    GLfloat globalAmbient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
};

/*
* Loads a PPM image
*/
void loadImage(char filename[])
{
    // the ID of the image file
    FILE* fileID;
    // maxValue
    int maxValue;
    // total number of pixels in the image
    int totalPixels;
    // temporary character
    char tempChar;
    // counter variable for the current pixel in the image
    int i;
    // array for reading in header information
    char headerLine[100];
    // if the original values are larger than 255
    float RGBScaling;
    // temporary variables for reading in the red, green and blue data of each pixel
    
     int red, green, blue;
    // open the image file for reading - note this is hardcoded would be better to provide a parameter which
    
        //is the file name. There are 3 PPM files you can try out mount03, sky08 and sea02.
        
        fileID = fopen(filename, "r");
    // read in the first header line
    // - "%[^\n]" matches a string of all characters not equal to the new line character('\n')
    
        // - so we are just reading everything up to the first line break
        fscanf(fileID, "%[^\n] ", headerLine);
    // make sure that the image begins with 'P3', which signifies a PPM file
    if ((headerLine[0] != 'P') || (headerLine[1] != '3'))
    {
        printf("This is not a PPM file!\n");
        exit(0);
    }
    // we have a PPM file
    printf("This is a PPM file\n");
    // read in the first character of the next line
    fscanf(fileID, "%c", &tempChar);
    // while we still have comment lines (which begin with #)
    while (tempChar == '#')
    {
        // read in the comment
        fscanf(fileID, "%[^\n] ", headerLine);
        // print the comment
        printf("%s\n", headerLine);
        // read in the first character of the next line
        fscanf(fileID, "%c", &tempChar);
    }
    // the last one was not a comment character '#', so we need to put it back into the file stream(undo)
    ungetc(tempChar, fileID);
        
    // read in the image hieght, width and the maximum value
    fscanf(fileID, "%d %d %d", &imageWidth, &imageHeight, &maxValue);
    // print out the information about the image file
    printf("%d rows %d columns max value= %d\n", imageHeight, imageWidth,
        maxValue);
    // compute the total number of pixels in the image
    totalPixels = imageWidth * imageHeight;
    // allocate enough memory for the image (3*) because of the RGB data
    imageData = malloc(3 * sizeof(GLuint) * totalPixels);
    // determine the scaling for RGB values
    RGBScaling = 255.0 / maxValue;
    // if the maxValue is 255 then we do not need to scale the
    // image data values to be in the range or 0 to 255
    if (maxValue == 255)
    {
        for (i = 0; i < totalPixels; i++)
        {
            // read in the current pixel from the file
            fscanf(fileID, "%d %d %d", &red, &green, &blue);
            // store the red, green and blue data of the current pixel in the data array
            
            imageData[3 * totalPixels - 3 * i - 3] = red;
            imageData[3 * totalPixels - 3 * i - 2] = green;
            imageData[3 * totalPixels - 3 * i - 1] = blue;
        }
    }
    else // need to scale up the data values
    {
        for (i = 0; i < totalPixels; i++)
        {
            // read in the current pixel from the file
            fscanf(fileID, "%d %d %d", &red, &green, &blue);
            // store the red, green and blue data of the current pixel in the data array
            
            imageData[3 * totalPixels - 3 * i - 3] = red * RGBScaling;
            imageData[3 * totalPixels - 3 * i - 2] = green * RGBScaling;
            imageData[3 * totalPixels - 3 * i - 1] = blue * RGBScaling;
        }
    }
    // close the image file
    fclose(fileID);
}
/******************************************************************************/

GLuint createTexture(void)
{
    GLuint texID;

    // Generate and bind new texture ID
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    // Upload image data 
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, imageWidth, imageHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, imageData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return texID;
}




