#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const char *vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "void main()\n"
    "{\n"
    "   gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
    "}\0";
const char *fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "void main()\n"
    "{\n"
    "   FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);\n"
    "}\n\0";

struct Point {
    float x, y, z;
};

struct Point2D
{
    int x, y;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0,0,width,height);
}
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

std::vector<Point> generateDDALine (int x0, int y0, int x1, int y1, int screenWidth, int screenHeight)
{
    std::vector<Point> linePixels;

    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = std::max(std::abs(dx), std::abs(dy));
    float xInc = dx / (float)steps;
    float yInc = dy / (float)steps;
    float x = (float)x0;
    float y = (float)y0;

    for(int i = 0; i <= steps; i++)
    {
        int pixelX = std::round(x);
        int pixelY = std::round(y);
        float ndcX = (2.0f * pixelX) / screenWidth - 1.0f;
        float ndcY = (2.0f * pixelY) / screenHeight - 1.0f;

        linePixels.push_back({ndcX, ndcY, 0.0f});
        x+= xInc;
        y+= yInc;
    }
    return linePixels;
}

std::vector<Point> generateBresenhamLine(int x0, int y0, int x1, int y1, int screenWidth, int screenHeight)
{
    std::vector<Point> linePixels;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        float ndcX = (2.0f * x0) / screenWidth - 1.0f;
        float ndcY = (2.0f * y0) / screenHeight - 1.0f;
        linePixels.push_back({ndcX, ndcY, 0.0f});

        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
    return linePixels;
}


std::vector<Point> generateRectangle (Point2D v0, Point2D v1, Point2D v2, Point2D v3, int w, int h, bool useBresenham)
{
    std::vector<Point> rectanglePixels;
    auto lineFunc = useBresenham ? generateBresenhamLine : generateDDALine;
    auto edge1 = lineFunc(v0.x, v0.y, v1.x, v1.y, w, h);
    auto edge2 = lineFunc(v1.x, v1.y, v2.x, v2.y, w, h);
    auto edge3 = lineFunc(v2.x, v2.y, v3.x, v3.y, w, h);
    auto edge4 = lineFunc(v3.x, v3.y, v0.x, v0.y, w, h);
    
    rectanglePixels.insert(rectanglePixels.end(), edge1.begin(), edge1.end());
    rectanglePixels.insert(rectanglePixels.end(), edge2.begin(), edge2.end());
    rectanglePixels.insert(rectanglePixels.end(), edge3.begin(), edge3.end());
    rectanglePixels.insert(rectanglePixels.end(), edge4.begin(), edge4.end());

    return rectanglePixels;
}

int main()
{
    std::cout << "==================================================" << std::endl;
    std::cout << "DRAWING RECTANGLE USING DDA OR BRESENHAM" << std::endl;
    std::cout << "==================================================" << std::endl;

    std::cout << "CHOOSE LINE DRAWING ALGORITHM:" << std::endl;
    std::cout << "1. DDA" << std::endl;
    std::cout << "2. BRESENHAM" << std::endl;
    std::cout << "Enter your choice (1 or 2): ";
    int choice;
    std::cin >> choice;
    bool useBresenham = (choice == 2);
    
    if(!glfwInit()){
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "DDA Line ALgorithm", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    Point2D t0;
    int width, height;
    std::cout << "Enter coordinates for rectangle vertices:" << std::endl;
    std::cout << "Vertex 0 (x y): ";
    std::cin >> t0.x >> t0.y;
    std::cout << "Width : ";
    std::cin >> width;
    std::cout << "Height : ";
    std::cin >> height;

    Point2D t1 = {t0.x + width, t0.y};
    Point2D t2 = {t0.x + width, t0.y + height};
    Point2D t3 = {t0.x, t0.y + height};

    std::vector<Point> rectanglePixels = generateRectangle(t0, t1, t2, t3, SCR_WIDTH, SCR_HEIGHT, useBresenham);
    //std::vector<Point> ddaPixels = generateDDALine(1,599,799,1,SCR_WIDTH,SCR_HEIGHT);
    //std::vector<Point> bresenhamPixels = generateBresenhamLine(1,1,799,599,SCR_WIDTH,SCR_HEIGHT);

    unsigned int triVBO, triVAO;
    glGenVertexArrays(1, &triVAO);
    glGenBuffers(1, &triVBO);
    glBindVertexArray(triVAO);
    glBindBuffer(GL_ARRAY_BUFFER, triVBO);
    glBufferData(GL_ARRAY_BUFFER, rectanglePixels.size() * sizeof(Point), rectanglePixels.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)0);
    glEnableVertexAttribArray(0);

    //unsigned int ddaVBO, ddaVAO;
    //glGenVertexArrays(1, &ddaVAO);
    //glGenBuffers(1, &ddaVBO);
    //glBindVertexArray(ddaVAO);
    //glBindBuffer(GL_ARRAY_BUFFER, ddaVBO);
    //glBufferData(GL_ARRAY_BUFFER, ddaPixels.size() * sizeof(Point), ddaPixels.data(), GL_STATIC_DRAW);
    //glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)0);
    //glEnableVertexAttribArray(0);
    
    //bresenham
    //unsigned int bresenhamVBO, bresenhamVAO;
    //glGenVertexArrays(1, &bresenhamVAO);
    //glGenBuffers(1, &bresenhamVBO);
    //glBindVertexArray(bresenhamVAO);
    //glBindBuffer(GL_ARRAY_BUFFER, bresenhamVBO);
    //glBufferData(GL_ARRAY_BUFFER, bresenhamPixels.size() * sizeof(Point), bresenhamPixels.data(), GL_STATIC_DRAW);
    //glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)0);
    //glEnableVertexAttribArray(0);
    
    int colorLoc = glGetUniformLocation(shaderProgram, "lineColor");

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glPointSize(3.0f);

        glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);
        glBindVertexArray(triVAO);
        glUniform4f(colorLoc, 0.0f, 1.0f, 1.0f, 0.0f);
        //glBindVertexArray(bresenhamVAO);

        //glDrawArrays(GL_POINTS, 0, bresenhamPixels.size());
        glDrawArrays(GL_POINTS, 0, rectanglePixels.size());
       
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glDeleteVertexArrays(1, &triVAO);
    glDeleteBuffers(1, &triVBO);
    //glDeleteVertexArrays(1, &bresenhamVAO);
    //glDeleteBuffers(1, &bresenhamVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;

}