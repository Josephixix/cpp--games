#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

using namespace std;

const int SCR_WIDTH = 800;
const int SCR_HEIGHT = 600;

// ===== Paddle =====
struct Paddle {
    float x, y;
    float width, height;
    float speed;
};

Paddle paddle = { SCR_WIDTH/2 - 60, SCR_HEIGHT - 30, 120, 20, 0.15f }; // super slow

// ===== Ball =====
struct Ball {
    float x, y;
    float radius;
    float vx, vy;
};

// Ball speed 60x slower + 10% faster
Ball ball = { SCR_WIDTH/2, SCR_HEIGHT - 50, 10, (4.0f/60.0f)*1.1f, (-5.0f/60.0f)*1.1f };

// ===== Brick =====
struct Brick {
    float x, y;
    float width, height;
    bool destroyed;
};

vector<Brick> bricks;

// ===== Input =====
bool keys[1024] = {false};

// ===== Game variables =====
int rows = 5, cols = 10;
int lives = 3;
int score = 0;

// ===== Helper functions =====
void drawRect(float x, float y, float width, float height, float r, float g, float b) {
    glColor3f(r,g,b);
    glBegin(GL_QUADS);
        glVertex2f(x,y);
        glVertex2f(x+width,y);
        glVertex2f(x+width,y+height);
        glVertex2f(x,y+height);
    glEnd();
}

void drawCircle(float x, float y, float r, float g, float b, float radius) {
    glColor3f(r,g,b);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x,y);
        for(int i=0;i<=50;i++) {
            float angle = i/50.0f * 2.0f * 3.14159f;
            glVertex2f(x + cos(angle)*radius, y + sin(angle)*radius);
        }
    glEnd();
}

// Draw lives at top-left corner
void drawLives(int lives) {
    for(int i = 0; i < lives; i++) {
        drawCircle(20 + i*30, 20, 1.0f, 1.0f, 0.0f, 10.0f); // yellow circles
    }
}

// ===== Key callback =====
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if(action == GLFW_PRESS) keys[key] = true;
    if(action == GLFW_RELEASE) keys[key] = false;
}

// ===== Initialize bricks =====
void initBricks() {
    float brickWidth = SCR_WIDTH / (float)cols;
    float brickHeight = 25;
    for(int i=0;i<rows;i++) {
        for(int j=0;j<cols;j++) {
            Brick b;
            b.x = j*brickWidth;
            b.y = 50 + i*brickHeight;
            b.width = brickWidth - 2;
            b.height = brickHeight - 2;
            b.destroyed = false;
            bricks.push_back(b);
        }
    }
}

// ===== Input handling =====
void processInput() {
    if(keys[GLFW_KEY_LEFT] && paddle.x > 0) paddle.x -= paddle.speed;
    if(keys[GLFW_KEY_RIGHT] && paddle.x + paddle.width < SCR_WIDTH) paddle.x += paddle.speed;
}

// ===== Game update =====
bool updateGame() {
    ball.x += ball.vx;
    ball.y += ball.vy;

    // Wall collisions
    if(ball.x - ball.radius < 0 || ball.x + ball.radius > SCR_WIDTH) ball.vx = -ball.vx;
    if(ball.y - ball.radius < 0) ball.vy = -ball.vy;

    // Paddle collision
    if(ball.x > paddle.x && ball.x < paddle.x + paddle.width &&
       ball.y + ball.radius > paddle.y && ball.y - ball.radius < paddle.y + paddle.height) {
        ball.vy = -ball.vy;
        float hitPos = (ball.x - paddle.x) / paddle.width - 0.5f;
        ball.vx += hitPos * 0.0667f; 
    }

    // Brick collision
    for(auto &b : bricks) {
        if(!b.destroyed &&
           ball.x + ball.radius > b.x && ball.x - ball.radius < b.x + b.width &&
           ball.y + ball.radius > b.y && ball.y - ball.radius < b.y + b.height) {
            ball.vy = -ball.vy;
            b.destroyed = true;
            score += 10;
            break;
        }
    }

    // Ball falls below paddle
    if(ball.y - ball.radius > SCR_HEIGHT) {
        lives--;
        ball.x = SCR_WIDTH/2;
        ball.y = SCR_HEIGHT - 50;
        ball.vx = (4.0f/60.0f)*1.1f;
        ball.vy = (-5.0f/60.0f)*1.1f;
    }

    // Check win condition
    bool allDestroyed = true;
    for(auto &b: bricks) if(!b.destroyed) allDestroyed = false;
    if(allDestroyed) return false;

    if(lives <= 0) return false;
    return true;
}

// ===== Render =====
void renderGame() {
    glClearColor(0.1f,0.1f,0.2f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Paddle
    drawRect(paddle.x, paddle.y, paddle.width, paddle.height, 0.0f,0.8f,0.0f);

    // Ball
    drawCircle(ball.x, ball.y, 1.0f,0.8f,0.0f, ball.radius);

    // Bricks
    for(auto &b: bricks) {
        if(!b.destroyed)
            drawRect(b.x, b.y, b.width, b.height, 0.8f,0.3f,0.1f);
    }

    // Lives
    drawLives(lives);
}

// ===== Main =====
int main() {
    if(!glfwInit()) { cout << "GLFW init failed\n"; return -1; }

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Wall Breaker Slow Paddle + 60x Slow Ball", NULL, NULL);
    if(!window) { cout << "GLFW window failed\n"; return -1; }
    glfwMakeContextCurrent(window);

    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { cout << "GLAD init failed\n"; return -1; }

    glViewport(0,0,SCR_WIDTH,SCR_HEIGHT);
    glfwSetKeyCallback(window,key_callback);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0,SCR_WIDTH,SCR_HEIGHT,0,-1,1);
    glMatrixMode(GL_MODELVIEW);

    initBricks();

    while(!glfwWindowShouldClose(window)) {
        processInput();
        if(!updateGame()) {
            cout << "Game Over! Score: " << score << endl;
            break;
        }

        renderGame();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}