#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 900;

enum ProjectionMode { PERSPECTIVE, ORTOHOGRAPHIC };
ProjectionMode currMode = PERSPECTIVE;
float fov = 45.0f;

glm::vec3 cameraPos = glm::vec3(0.0f,0.0f,3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f,0.0f,-1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f,1.0f,0.0f);

bool firstMouse = true;
bool uiMode = false;
bool tabPressed = false;
float yaw = -90.0f;
float pitch = 0.0f;
float lastX = (float)SCR_WIDTH/2.0;
float lastY = (float)SCR_HEIGHT/2.0;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

struct Vertex{
    glm::vec3 Position;
    glm::vec2 TexCoords;
    glm::vec3 Normal;
};

class Mesh{
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices){
        this->vertices = vertices;
        this->indices = indices;
        setupMesh();
    }

    void Draw(unsigned int shaderProgram){
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void cleanup(){
        glDeleteVertexArrays(1,&VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }

private:
    unsigned int VBO, EBO;
    void setupMesh(){
        glGenVertexArrays(1,&VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
        
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
            
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
    }
};

bool loadObj(const char* path, std::vector<Vertex> &out_vert, std::vector<unsigned int> &out_ind){
    std::cout <<"Loading Obj File: " << path << "...\n";
    std:: vector<glm::vec3>tmp_positions;
    std:: vector<glm::vec2>tmp_texcoords;
    std:: vector<glm::vec3>tmp_normals;

    std::ifstream file(path);
    if(!file.is_open()){
        std::cout << "Error Loading Obj File: " << path << "\n";
        return false;
    }
    std::string line;
    unsigned int vertexIdxCount = 0;
    while (std::getline(file,line)){
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;
        if (prefix == "v"){
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tmp_positions.push_back(pos);
        }
        else if (prefix == "vt"){
            glm::vec2 tex;
            iss >> tex.x >> tex.y;
            tmp_texcoords.push_back(tex);
        }
        else if (prefix == "vn"){
            glm::vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            tmp_normals.push_back(norm);
        }
        else if (prefix == "f"){
            std::vector<Vertex> faceVertices;
            std::string token;

            while (iss >> token) {
                std::istringstream viss(token);
                std::string vidStr, vtidStr, vnidStr;

                std::getline(viss, vidStr, '/');
                std::getline(viss, vtidStr, '/');
                std::getline(viss, vnidStr, '/');

                Vertex vertx{};
                vertx.Position = glm::vec3(0.0f);
                vertx.TexCoords = glm::vec2(0.0f);
                vertx.Normal = glm::vec3(0.0f);

                if (!vidStr.empty() && !tmp_positions.empty()) {
                    int idx = std::stoi(vidStr);
                    idx = (idx < 0) ? static_cast<int>(tmp_positions.size()) + idx : idx - 1;
                    if (idx >= 0 && idx < static_cast<int>(tmp_positions.size()))
                        vertx.Position = tmp_positions[idx];
                }

                if (!vtidStr.empty() && !tmp_texcoords.empty()) {
                    int idx = std::stoi(vtidStr);
                    idx = (idx < 0) ? static_cast<int>(tmp_texcoords.size()) + idx : idx - 1;
                    if (idx >= 0 && idx < static_cast<int>(tmp_texcoords.size()))
                        vertx.TexCoords = tmp_texcoords[idx];
                }

                if (!vnidStr.empty() && !tmp_normals.empty()) {
                    int idx = std::stoi(vnidStr);
                    idx = (idx < 0) ? static_cast<int>(tmp_normals.size()) + idx : idx - 1;
                    if (idx >= 0 && idx < static_cast<int>(tmp_normals.size()))
                        vertx.Normal = tmp_normals[idx];
                }

                faceVertices.push_back(vertx);
            }

            // Pecah quad / poligon menjadi segitiga (triangle fan)
            for (size_t i = 1; i + 1 < faceVertices.size(); i++) {
                out_vert.push_back(faceVertices[0]);
                out_ind.push_back(vertexIdxCount++);

                out_vert.push_back(faceVertices[i]);
                out_ind.push_back(vertexIdxCount++);

                out_vert.push_back(faceVertices[i + 1]);
                out_ind.push_back(vertexIdxCount++);
            }
        }
    }
    file.close();
    std::cout << "Model berhasil dimuat, Total Vertices: " << out_vert.size() << "\n";
    return true;
}

const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;

    out vec2 TexCoord;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;

    void main()
    {
        gl_Position = projection * view * model * vec4(aPos, 1.0);
        TexCoord = aTexCoord;
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec2 TexCoord;

    uniform sampler2D texture1;

    void main()
    {
        FragColor = texture(texture1, TexCoord);
    }
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
        if (!tabPressed) {
            uiMode = !uiMode;
            tabPressed = true;

            if (uiMode) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                firstMouse = true; // supaya kamera tidak loncat saat kembali dari UI
            }
        }
    } else {
        tabPressed = false;
    }

    if (uiMode) return; // pas di mode UI, tombol WASD/P/O tidak jalan
    float cameraSpeed = static_cast<float>(10.0 * deltaTime);
    
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS && currMode != PERSPECTIVE)
        currMode = PERSPECTIVE;

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS && currMode != ORTOHOGRAPHIC)
        currMode = ORTOHOGRAPHIC;
    
    if (currMode == PERSPECTIVE)
    {
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS){
            fov -= 0.05f;
            if(fov<1.0f) fov = 1.0f;
        }

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS){
            fov += 0.05f;
            if(fov>170.0f) fov = 170.0f;
        }

    }

}

void mouse_callback(GLFWwindow* windows, double xPosIn, double yPosIn)
{
    if (uiMode) return;
    
    float xpos = static_cast<float>(xPosIn);
    float ypos = static_cast<float>(yPosIn);

    if (firstMouse){
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xOffset = xpos - lastX;
    float yOffset = lastY - ypos;
    lastX = xpos; lastY = ypos;

    float sensitivity = 0.1f;
    xOffset *= sensitivity; yOffset *= sensitivity;

    yaw += xOffset; pitch += yOffset;
    if (pitch>89.0f)pitch = 89.0f;
    if (pitch<-89.0f)pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void setupVAO(unsigned int& vao, unsigned int& vbo, const float* vertices, size_t sizeByte) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeByte, vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Museum", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    unsigned int objVertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(objVertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(objVertexShader);

    unsigned int objFragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(objFragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(objFragmentShader);

    unsigned int objShaderProgram = glCreateProgram();
    glAttachShader(objShaderProgram, objVertexShader);
    glAttachShader(objShaderProgram, objFragmentShader);
    glLinkProgram(objShaderProgram);
    glDeleteShader(objFragmentShader);
    glDeleteShader(objVertexShader);

    float floorVertices[] = {
        -1.0f, -1.0f, -1.0f, 0.0f, 2.0f,
         1.0f, -1.0f, -1.0f, 2.0f, 2.0f,
         1.0f, -1.0f,  1.0f, 2.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 2.0f, 0.0f,
        -1.0f, -1.0f,  1.0f, 0.0f, 0.0f,
        -1.0f, -1.0f, -1.0f, 0.0f, 2.0f,
    };

    unsigned int sqVAO, sqVBO;
    setupVAO(sqVAO, sqVBO, floorVertices, sizeof(floorVertices));

    // langit-langit
    float ceilVertices[] = {
        -1.0f, -1.0f, -1.0f, 0.0f, 8.0f,
         1.0f, -1.0f, -1.0f, 8.0f, 8.0f,
         1.0f, -1.0f,  1.0f, 8.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 8.0f, 0.0f,
        -1.0f, -1.0f,  1.0f, 0.0f, 0.0f,
        -1.0f, -1.0f, -1.0f, 0.0f, 8.0f,
    };

    unsigned int ceilVAO, ceilVBO;
    setupVAO(ceilVAO, ceilVBO, ceilVertices, sizeof(ceilVertices));

    // wall
    float wallVertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 0.0f, 4.0f, 0.0f,
         1.0f,  1.0f, 0.0f, 4.0f, 2.0f,
         1.0f,  1.0f, 0.0f, 4.0f, 2.0f,
        -1.0f,  1.0f, 0.0f, 0.0f, 2.0f,
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
    };

    unsigned int wallVAO, wallVBO;
    setupVAO(wallVAO, wallVBO, wallVertices, sizeof(wallVertices));

    unsigned int floorTexture;
    glGenTextures(1, &floorTexture);
    glBindTexture(GL_TEXTURE_2D, floorTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    int widthF, heightF, nrChannelsF;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *dataF = stbi_load(R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\floor.jpg)",&widthF,&heightF,&nrChannelsF,0);
    if(dataF)
    {
        GLenum format = (nrChannelsF == 4)? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, widthF, heightF, 0, format, GL_UNSIGNED_BYTE, dataF);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
        std::cout << "Gagal memuat tekstur" << std::endl;
    stbi_image_free(dataF);

    unsigned int ceilingTexture;
    glGenTextures(1, &ceilingTexture);
    glBindTexture(GL_TEXTURE_2D, ceilingTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    int widthC, heightC, nrChannelsC;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *dataC = stbi_load(R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\ceiling.jpg)",&widthC,&heightC,&nrChannelsC,0);
    if(dataC)
    {
        GLenum format = (nrChannelsC == 4)? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, widthC, heightC, 0, format, GL_UNSIGNED_BYTE, dataC);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
        std::cout << "Gagal memuat tekstur" << std::endl;
    stbi_image_free(dataC);

    unsigned int wallTexture;
    glGenTextures(1, &wallTexture);
    glBindTexture(GL_TEXTURE_2D, wallTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    int widthW, heightW, nrChannelsW;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *dataW = stbi_load(R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\wall.jpg)",&widthW,&heightW,&nrChannelsW,0);
    if(dataW)
    {
        GLenum format = (nrChannelsF == 4)? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, widthW, heightW, 0, format, GL_UNSIGNED_BYTE, dataW);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
        std::cout << "Gagal memuat tekstur" << std::endl;
    stbi_image_free(dataW);

    std::vector<Vertex> objVertices;
    std::vector<unsigned int> objIndices;
    if(!loadObj(R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\kris.obj)", objVertices, objIndices)){
        return -1;
    }
    Mesh mdlMesh(objVertices, objIndices);

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\steel.jpg)",&width,&height,&nrChannels,0);
    if(data)
    {
        GLenum format = (nrChannels == 4)? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
        std::cout << "Gagal memuat tekstur" << std::endl;
    stbi_image_free(data);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    
    while (!glfwWindowShouldClose(window)) {
        float currFrame = static_cast<float>(glfwGetTime());
        deltaTime = currFrame - lastFrame;
        lastFrame = currFrame;

        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUseProgram(objShaderProgram);

        float aspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        view = glm::translate(view, glm::vec3(0.0f, 0.0f, -20.0f));
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model,(float)glfwGetTime() * glm::radians(50.0f), glm::vec3(0.5f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(2.0f, 2.0f, 2.0f));

        // lantai
        glm::mat4 modelF = glm::mat4(1.0f);
        modelF = glm::translate(modelF, glm::vec3(0.0f, -10.0f, 0.0f));
        modelF = glm::scale(modelF, glm::vec3(30.0f, 1.0f, 30.0f));

        // langit-langit
        glm::mat4 modelC = glm::mat4(1.0f);
        modelC = glm::translate(modelC, glm::vec3(0.0f, 14.0f, 0.0f));
        modelC = glm::scale(modelC, glm::vec3(30.0f, 1.0f, 30.0f));

        // wall
        glm::mat4 modelW[4];
        modelW[0] = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.0f, -30.0f));
        modelW[0] = glm::scale(modelW[0], glm::vec3(30.0f, 12.0f, 1.0f));

        modelW[1] = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.0f, 30.0f));
        modelW[1] = glm::scale(modelW[1], glm::vec3(30.0f, 12.0f, 1.0f));

        modelW[2] = glm::translate(glm::mat4(1.0f), glm::vec3(-30.0f, 1.0f, 0.0f));
        modelW[2] = glm::rotate(modelW[2], glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        modelW[2] = glm::scale(modelW[2], glm::vec3(30.0f, 12.0f, 1.0f));

        modelW[3] = glm::translate(glm::mat4(1.0f), glm::vec3(30.0f, 1.0f, 0.0f));
        modelW[3] = glm::rotate(modelW[3], glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        modelW[3] = glm::scale(modelW[3], glm::vec3(30.0f, 12.0f, 1.0f));
        
        
        if (currMode == PERSPECTIVE)
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        else
        {
            float orthoScale = 2.0f;
            projection = glm::ortho(-orthoScale * aspect, orthoScale * aspect, -orthoScale, orthoScale, 0.1f, 100.0f);
        }

        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "projection"), 1, GL_FALSE,
            glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "view"), 1, GL_FALSE,
            glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"), 1, GL_FALSE,
            glm::value_ptr(model));
        glBindTexture(GL_TEXTURE_2D, texture);
        mdlMesh.Draw(objShaderProgram);

        // gambar lantai
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"), 1, GL_FALSE,
            glm::value_ptr(modelF));
        glBindVertexArray(sqVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // gambar langit-langit
        glBindTexture(GL_TEXTURE_2D, ceilingTexture);
        glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"), 1, GL_FALSE,
            glm::value_ptr(modelC));
        glBindVertexArray(ceilVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        // gambar wall
        glBindTexture(GL_TEXTURE_2D, wallTexture);
        glBindVertexArray(wallVAO);
        for (int i = 0; i < 4; i++) {
            glUniformMatrix4fv(glGetUniformLocation(objShaderProgram, "model"), 1, GL_FALSE,
                glm::value_ptr(modelW[i]));
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        glBindVertexArray(0);

        if(uiMode == true){
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Settings");
            ImGui::SliderFloat("FOV", &fov, 1.0f, 170.0f);
            ImGui::Text("Camera Mode");
            if (ImGui::RadioButton("Perspective", currMode == PERSPECTIVE)) {
                currMode = PERSPECTIVE;
            }
            ImGui::SameLine();
            if (ImGui::RadioButton("Orthogonal", currMode == ORTOHOGRAPHIC)) {
                currMode = ORTOHOGRAPHIC;
            }
            ImGui::End();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    mdlMesh.cleanup();
    glDeleteVertexArrays(1, &sqVAO);
    glDeleteBuffers(1, &sqVBO);
    glDeleteVertexArrays(1, &ceilVAO);
    glDeleteBuffers(1, &ceilVBO);
    glDeleteVertexArrays(1, &wallVAO);
    glDeleteBuffers(1, &wallVBO);
    glDeleteProgram(objShaderProgram);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}