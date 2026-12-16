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
#include <cstddef>
#include <cmath>
#include <algorithm>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// folder aset
const std::string ASSET_DIR = R"(C:\Users\MyBook Hype AMD\Music\tugas_UAS\)";

// ukuran window
const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 900;

// proyeksi
enum ProjectionMode { PERSPECTIVE, ORTOHOGRAPHIC };
ProjectionMode currMode = PERSPECTIVE;
float fov = 45.0f;

// kamera
glm::vec3 cameraPos   = glm::vec3(0.0f, -1.5f, 12.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);
float yaw   = -90.0f;
float pitch = 0.0f;
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// ui dan toggle tombol
bool uiMode     = false;
bool tabPressed = false;
bool lPressed   = false;

// waktu, animasi, dan vsync
float deltaTime     = 0.0f;
float lastFrame     = 0.0f;
float animTime      = 0.0f;
float angleKris     = 0.0f;
float angleKujang   = 0.0f;
float angleKerambit = 0.0f;
bool vsyncOn        = true;

// lighting
bool lightOn          = true;
glm::vec3 lightPos    = glm::vec3(0.0f, 8.0f, -6.0f);
glm::vec3 lightColor  = glm::vec3(1.0f, 1.0f, 1.0f);
float lightIntensity  = 1.1f;
float ambientStrength = 0.25f;

// struktur satu titik vertex untuk model obj
struct Vertex {
    glm::vec3 Position;
    glm::vec2 TexCoords;
    glm::vec3 Normal;
};

// class mesh untuk simpan vao/vbo/ebo model 3d
class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO = 0;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices) {
        this->vertices = vertices;
        this->indices = indices;
        setupMesh();
    }

    void Draw() {
        if (indices.empty()) return;
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void cleanup() {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
    }

private:
    unsigned int VBO = 0, EBO = 0;

    void setupMesh() {
        if (vertices.empty() || indices.empty()) return;
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        // atribut 0: posisi, 1: uv, 2: normal
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
    }
};

// baca file .obj eksternal (mendukung segitiga maupun quad)
bool loadObj(const char* path, std::vector<Vertex>& out_vert, std::vector<unsigned int>& out_ind) {
    std::cout << "Loading Obj File: " << path << "...\n";
    std::vector<glm::vec3> tmp_positions;
    std::vector<glm::vec2> tmp_texcoords;
    std::vector<glm::vec3> tmp_normals;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Error Loading Obj File: " << path << "\n";
        return false;
    }

    std::string line;
    unsigned int vertexIdxCount = 0;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            glm::vec3 pos;
            iss >> pos.x >> pos.y >> pos.z;
            tmp_positions.push_back(pos);
        } else if (prefix == "vt") {
            glm::vec2 tex;
            iss >> tex.x >> tex.y;
            tmp_texcoords.push_back(tex);
        } else if (prefix == "vn") {
            glm::vec3 norm;
            iss >> norm.x >> norm.y >> norm.z;
            tmp_normals.push_back(norm);
        } else if (prefix == "f") {
            std::vector<Vertex> faceVertices;
            std::string token;

            while (iss >> token) {
                std::istringstream viss(token);
                std::string vidStr, vtidStr, vnidStr;
                std::getline(viss, vidStr, '/');
                std::getline(viss, vtidStr, '/');
                std::getline(viss, vnidStr, '/');

                Vertex vertx{};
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

            // pecah quad/poligon jadi segitiga (triangle fan)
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

// geser titik tengah model ke (0, 0, 0) biar muter rapi di tempat
void centerMeshVertices(std::vector<Vertex>& verts) {
    if (verts.empty()) return;
    glm::vec3 minP = verts[0].Position;
    glm::vec3 maxP = verts[0].Position;
    for (const auto& v : verts) {
        minP = glm::min(minP, v.Position);
        maxP = glm::max(maxP, v.Position);
    }
    glm::vec3 center = (minP + maxP) * 0.5f;
    for (auto& v : verts) {
        v.Position -= center;
    }
}

// helper muat obj langsung jadi mesh
Mesh loadMesh(const std::string& path, bool center = true) {
    std::vector<Vertex> verts;
    std::vector<unsigned int> inds;
    if (!loadObj(path.c_str(), verts, inds)) {
        std::cout << "[WARNING] " << path << " tidak ditemukan.\n";
    }
    if (center) centerMeshVertices(verts);
    return Mesh(verts, inds);
}

// load tekstur 2d (kalau file belum ada pakai warna fallback)
unsigned int loadTexture2D(const char* path, bool flipVertically = true,
                           unsigned char fbR = 200, unsigned char fbG = 200, unsigned char fbB = 200) {
    unsigned int texID = 0;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    stbi_set_flip_vertically_on_load(flipVertically);
    int w, h, channels;
    unsigned char* data = stbi_load(path, &w, &h, &channels, 0);
    if (data) {
        GLenum format = (channels == 4) ? GL_RGBA : (channels == 1 ? GL_RED : GL_RGB);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // cegah crash untuk gambar lebar bukan kelipatan 4
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    } else {
        std::cout << "[INFO] Tekstur belum ada: " << path << " (pakai warna sementara)\n";
        unsigned char fallback[3] = {fbR, fbG, fbB};
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, fallback);
    }
    return texID;
}

// vertex shader: ubah posisi lokal ke layar dan kirim posisi + normal dunia
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;
    layout (location = 2) in vec3 aNormal;

    out vec2 TexCoord;
    out vec3 FragPos;
    out vec3 Normal;

    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    uniform bool useVertexNormal; // true untuk obj, false untuk lantai/dinding
    uniform vec3 uNormal;

    void main()
    {
        vec4 worldPos = model * vec4(aPos, 1.0);
        FragPos = worldPos.xyz;
        mat3 normalMat = mat3(transpose(inverse(model)));
        Normal = normalMat * (useVertexNormal ? aNormal : uNormal);
        TexCoord = aTexCoord;
        gl_Position = projection * view * worldPos;
    }
)";

// fragment shader: hitung tekstur + phong lighting (ambient, diffuse, specular)
const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec2 TexCoord;
    in vec3 FragPos;
    in vec3 Normal;

    uniform sampler2D texture1;
    uniform bool lightOn;
    uniform vec3 lightPos;
    uniform vec3 lightColor;
    uniform float lightIntensity;
    uniform float ambientStrength;
    uniform vec3 viewPos;

    void main()
    {
        vec4 texColor = texture(texture1, TexCoord);
        if (texColor.a < 0.1) discard; // buang bagian transparan png
        if (!lightOn) {
            FragColor = texColor; // lampu mati -> tampilkan tekstur polos
            return;
        }

        vec3 N = Normal;
        if (length(N) < 0.001)
            N = cross(dFdx(FragPos), dFdy(FragPos));
        N = normalize(N);

        vec3 V = normalize(viewPos - FragPos);
        if (dot(N, V) < 0.0) N = -N; // balik normal kalau dilihat dari sisi belakang

        vec3 L = normalize(lightPos - FragPos);
        float dist = length(lightPos - FragPos);
        float attenuation = 1.0 / (1.0 + 0.014 * dist + 0.0007 * dist * dist);

        // phong lighting: ambient + diffuse + specular
        vec3 ambient  = ambientStrength * lightColor;
        float diff    = max(dot(N, L), 0.0);
        vec3 diffuse  = diff * lightColor * lightIntensity * attenuation;

        vec3 H        = normalize(L + V);
        float spec    = pow(max(dot(N, H), 0.0), 32.0);
        vec3 specular = 0.4 * spec * lightColor * lightIntensity * attenuation;

        vec3 result = (ambient + diffuse) * texColor.rgb + specular;
        FragColor = vec4(result, texColor.a);
    }
)";

// compile shader dan cek error
unsigned int compileShader(GLenum type, const char* src) {
    unsigned int sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    int ok; char log[1024];
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        glGetShaderInfoLog(sh, sizeof(log), NULL, log);
        std::cout << "[ERROR] Shader gagal compile:\n" << log << "\n";
    }
    return sh;
}

// update viewport saat ukuran window berubah
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// input keyboard (gerak kamera, proyeksi, fov, ui, lampu)
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // tombol tab: toggle mode ui / kamera
    if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
        if (!tabPressed) {
            uiMode = !uiMode;
            tabPressed = true;
            if (uiMode) {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            } else {
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                firstMouse = true;
            }
        }
    } else {
        tabPressed = false;
    }

    // tombol l: nyala/matikan lampu
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) {
        if (!lPressed) {
            lightOn = !lightOn;
            lPressed = true;
            std::cout << "Lighting: " << (lightOn ? "ON" : "OFF") << "\n";
        }
    } else {
        lPressed = false;
    }

    if (uiMode) return;

    // gerak kamera wasd berbasis deltaTime
    float cameraSpeed = 10.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    // batas gerak kamera agar tidak tembus tembok
    float margin = 2.0f;
    cameraPos.x = glm::clamp(cameraPos.x, -30.0f + margin, 30.0f - margin);
    cameraPos.y = glm::clamp(cameraPos.y, -11.0f + margin, 13.0f - margin);
    cameraPos.z = glm::clamp(cameraPos.z, -30.0f + margin, 30.0f - margin);

    // ganti mode proyeksi (p = perspective, o = orthographic)
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) currMode = PERSPECTIVE;
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) currMode = ORTOHOGRAPHIC;

    // zoom fov dengan panah atas/bawah
    if (currMode == PERSPECTIVE) {
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)   fov = std::max(1.0f, fov - 40.0f * deltaTime);
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) fov = std::min(170.0f, fov + 40.0f * deltaTime);
    }
}

// input mouse untuk rotasi arah pandang kamera (yaw & pitch)
void mouse_callback(GLFWwindow* window, double xPosIn, double yPosIn) {
    if (uiMode) return;

    float xpos = static_cast<float>(xPosIn);
    float ypos = static_cast<float>(yPosIn);

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float sensitivity = 0.1f;
    float xOffset = (xpos - lastX) * sensitivity;
    float yOffset = (lastY - ypos) * sensitivity;
    lastX = xpos;
    lastY = ypos;

    yaw += xOffset;
    pitch = glm::clamp(pitch + yOffset, -89.0f, 89.0f); // batas pitch cegah gimbal lock

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

// setup vao dan vbo untuk quad sederhana (3 posisi + 2 uv)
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
    // inisialisasi glfw dan window
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Museum Artefak Nusantara", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(vsyncOn ? 1 : 0); // 1 = vsync on, 0 = vsync off
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // inisialisasi glad
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    // aktifkan depth test dan alpha blending (untuk png transparan)
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // buat shader program
    unsigned int vertShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fragShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertShader);
    glAttachShader(shaderProgram, fragShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    // geometri lantai dan langit-langit (uv repeat 8x8)
    float floorVertices[] = {
        -1.0f, -1.0f, -1.0f, 0.0f, 8.0f,
         1.0f, -1.0f, -1.0f, 8.0f, 8.0f,
         1.0f, -1.0f,  1.0f, 8.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 8.0f, 0.0f,
        -1.0f, -1.0f,  1.0f, 0.0f, 0.0f,
        -1.0f, -1.0f, -1.0f, 0.0f, 8.0f,
    };
    unsigned int floorVAO, floorVBO;
    setupVAO(floorVAO, floorVBO, floorVertices, sizeof(floorVertices));

    // geometri dinding (uv repeat 6x2)
    float wallVertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 0.0f, 6.0f, 0.0f,
         1.0f,  1.0f, 0.0f, 6.0f, 2.0f,
         1.0f,  1.0f, 0.0f, 6.0f, 2.0f,
        -1.0f,  1.0f, 0.0f, 0.0f, 2.0f,
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
    };
    unsigned int wallVAO, wallVBO;
    setupVAO(wallVAO, wallVBO, wallVertices, sizeof(wallVertices));

    // geometri papan credits (uv 0..1 tidak diulang)
    float creditsVertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
         1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
    };
    unsigned int creditsVAO, creditsVBO;
    setupVAO(creditsVAO, creditsVBO, creditsVertices, sizeof(creditsVertices));

    // load tekstur
    unsigned int floorTexture    = loadTexture2D((ASSET_DIR + "floor.jpg").c_str());
    unsigned int ceilingTexture  = loadTexture2D((ASSET_DIR + "ceiling.jpg").c_str());
    unsigned int wallTexture     = loadTexture2D((ASSET_DIR + "wall.jpg").c_str());
    unsigned int pedestalTexture = loadTexture2D((ASSET_DIR + "wall.jpg").c_str());
    unsigned int steelTexture    = loadTexture2D((ASSET_DIR + "steel.jpg").c_str());
    unsigned int creditsTexture  = loadTexture2D((ASSET_DIR + "credits.png").c_str());
    glBindTexture(GL_TEXTURE_2D, creditsTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // load model 3d obj
    Mesh pedestalMesh = loadMesh(ASSET_DIR + "pedestal.obj", false);
    Mesh krisMesh     = loadMesh(ASSET_DIR + "kris.obj", true);
    Mesh kujangMesh   = loadMesh(ASSET_DIR + "kujang.obj", true);
    Mesh kerambitMesh = loadMesh(ASSET_DIR + "kerambit.obj", true);

    // inisialisasi imgui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // lokasi uniform yang sering dipakai
    GLint locModel  = glGetUniformLocation(shaderProgram, "model");
    GLint locUseVN  = glGetUniformLocation(shaderProgram, "useVertexNormal");
    GLint locNormal = glGetUniformLocation(shaderProgram, "uNormal");

    // render loop utama
    while (!glfwWindowShouldClose(window)) {
        // hitung deltaTime + clamping anti frame spike
        float currFrame = static_cast<float>(glfwGetTime());
        deltaTime = std::min(currFrame - lastFrame, 0.05f);
        lastFrame = currFrame;

        // update animasi otonom berbasis deltaTime
        animTime      += deltaTime;
        angleKris     += 40.0f * deltaTime;
        angleKujang   += 32.0f * deltaTime;
        angleKerambit += 36.0f * deltaTime;

        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(glGetUniformLocation(shaderProgram, "texture1"), 0);

        // hitung view dan projection matrix
        int fbW, fbH;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        float aspect = (fbH > 0) ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0f;
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

        glm::mat4 projection;
        if (currMode == PERSPECTIVE) {
            projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        } else {
            float orthoScale = 12.0f;
            projection = glm::ortho(-orthoScale * aspect, orthoScale * aspect, -orthoScale, orthoScale, 0.1f, 100.0f);
        }

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

        // kirim uniform lighting
        glUniform1i(glGetUniformLocation(shaderProgram, "lightOn"), lightOn ? 1 : 0);
        glUniform3fv(glGetUniformLocation(shaderProgram, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(shaderProgram, "lightColor"), 1, glm::value_ptr(lightColor));
        glUniform1f(glGetUniformLocation(shaderProgram, "lightIntensity"), lightIntensity);
        glUniform1f(glGetUniformLocation(shaderProgram, "ambientStrength"), ambientStrength);
        glUniform3fv(glGetUniformLocation(shaderProgram, "viewPos"), 1, glm::value_ptr(cameraPos));

        // ukuran ruangan
        float roomHalfSize  = 30.0f;
        float floorY        = -10.0f;
        float ceilY         = 14.0f;
        float floorSurfaceY = floorY - 1.0f; // -11.0
        float ceilSurfaceY  = ceilY - 1.0f;  // +13.0
        float wallHeight    = (ceilSurfaceY - floorSurfaceY) * 0.5f;
        float wallCenterY   = (floorSurfaceY + ceilSurfaceY) * 0.5f;

        // gambar lantai
        glm::mat4 modelF = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, floorY, 0.0f));
        modelF = glm::scale(modelF, glm::vec3(roomHalfSize, 1.0f, roomHalfSize));
        glUniform1i(locUseVN, 0);
        glUniform3f(locNormal, 0.0f, 1.0f, 0.0f);
        glBindTexture(GL_TEXTURE_2D, floorTexture);
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelF));
        glBindVertexArray(floorVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // gambar langit-langit
        glm::mat4 modelC = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ceilY, 0.0f));
        modelC = glm::scale(modelC, glm::vec3(roomHalfSize, 1.0f, roomHalfSize));
        glUniform3f(locNormal, 0.0f, -1.0f, 0.0f);
        glBindTexture(GL_TEXTURE_2D, ceilingTexture);
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelC));
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // gambar wall (belakang, depan, kiri, kanan)
        glm::mat4 modelW[4];
        modelW[0] = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, wallCenterY, -roomHalfSize)), glm::vec3(roomHalfSize, wallHeight, 1.0f));
        modelW[1] = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, wallCenterY,  roomHalfSize)), glm::vec3(roomHalfSize, wallHeight, 1.0f));
        modelW[2] = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(-roomHalfSize, wallCenterY, 0.0f)), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)), glm::vec3(roomHalfSize, wallHeight, 1.0f));
        modelW[3] = glm::scale(glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3( roomHalfSize, wallCenterY, 0.0f)), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f)), glm::vec3(roomHalfSize, wallHeight, 1.0f));

        glUniform3f(locNormal, 0.0f, 0.0f, 1.0f);
        glBindTexture(GL_TEXTURE_2D, wallTexture);
        glBindVertexArray(wallVAO);
        for (int i = 0; i < 4; i++) {
            glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelW[i]));
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
        glBindVertexArray(0);

        // posisi 3 pedestal
        float pedestalScale = 0.55f;
        float pedestalTopY  = floorSurfaceY + 11.43f * pedestalScale;
        glm::vec3 pedestalPos[3] = {
            glm::vec3(-8.5f, floorSurfaceY, -11.0f), // kiri: kris
            glm::vec3( 0.0f, floorSurfaceY, -13.0f), // tengah: kujang
            glm::vec3( 8.5f, floorSurfaceY, -11.0f)  // kanan: kerambit
        };

        // gambar 3 pedestal
        glUniform1i(locUseVN, 1);
        glBindTexture(GL_TEXTURE_2D, pedestalTexture);
        for (int i = 0; i < 3; i++) {
            glm::mat4 modelPed = glm::translate(glm::mat4(1.0f), pedestalPos[i]);
            modelPed = glm::scale(modelPed, glm::vec3(pedestalScale));
            glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelPed));
            pedestalMesh.Draw();
        }

        // gambar 3 artefak pakai tekstur baja
        glBindTexture(GL_TEXTURE_2D, steelTexture);

        // gambar kris
        glm::mat4 modelKris = glm::translate(glm::mat4(1.0f), glm::vec3(pedestalPos[0].x, pedestalTopY + 3.0f + 0.25f * std::sin(animTime * 2.0f), pedestalPos[0].z));
        modelKris = glm::rotate(modelKris, glm::radians(angleKris), glm::vec3(0.0f, 1.0f, 0.0f));
        modelKris = glm::rotate(modelKris, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        modelKris = glm::scale(modelKris, glm::vec3(0.45f));
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelKris));
        krisMesh.Draw();

        // gambar kujang
        glm::mat4 modelKujang = glm::translate(glm::mat4(1.0f), glm::vec3(pedestalPos[1].x, pedestalTopY + 2.8f + 0.25f * std::sin(animTime * 2.0f + 1.5f), pedestalPos[1].z));
        modelKujang = glm::rotate(modelKujang, glm::radians(angleKujang), glm::vec3(0.0f, 1.0f, 0.0f));
        modelKujang = glm::scale(modelKujang, glm::vec3(0.85f));
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelKujang));
        kujangMesh.Draw();

        // gambar kerambit
        glm::mat4 modelKerambit = glm::translate(glm::mat4(1.0f), glm::vec3(pedestalPos[2].x, pedestalTopY + 2.3f + 0.25f * std::sin(animTime * 2.0f + 3.0f), pedestalPos[2].z));
        modelKerambit = glm::rotate(modelKerambit, glm::radians(angleKerambit), glm::vec3(0.0f, 1.0f, 0.0f));
        modelKerambit = glm::scale(modelKerambit, glm::vec3(0.30f));
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelKerambit));
        kerambitMesh.Draw();

        // gambar credits di dinding belakang
        float creditsHalfH = 4.5f;
        glm::mat4 modelCredits = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 6.2f, -roomHalfSize + 0.2f));
        modelCredits = glm::scale(modelCredits, glm::vec3(creditsHalfH * (771.0f / 582.0f), creditsHalfH, 1.0f));
        glUniform1i(locUseVN, 0);
        glUniform3f(locNormal, 0.0f, 0.0f, 1.0f);
        glBindTexture(GL_TEXTURE_2D, creditsTexture);
        glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(modelCredits));
        glBindVertexArray(creditsVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        // ui imgui (tekan tab untuk buka/tutup)
        if (uiMode) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            ImGui::Begin("Settings");
            ImGui::SliderFloat("FOV", &fov, 1.0f, 170.0f);
            ImGui::Text("Camera Mode");
            if (ImGui::RadioButton("Perspective", currMode == PERSPECTIVE)) currMode = PERSPECTIVE;
            ImGui::SameLine();
            if (ImGui::RadioButton("Orthogonal", currMode == ORTOHOGRAPHIC)) currMode = ORTOHOGRAPHIC;
            ImGui::Separator();
            ImGui::Text("Lighting (tombol L)");
            ImGui::Checkbox("Lampu ON", &lightOn);
            ImGui::Separator();
            if (ImGui::Checkbox("V-Sync", &vsyncOn)) {
                glfwSwapInterval(vsyncOn ? 1 : 0);
            }
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::End();

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // bersihkan memori gpu
    pedestalMesh.cleanup();
    krisMesh.cleanup();
    kujangMesh.cleanup();
    kerambitMesh.cleanup();
    glDeleteVertexArrays(1, &floorVAO);
    glDeleteBuffers(1, &floorVBO);
    glDeleteVertexArrays(1, &wallVAO);
    glDeleteBuffers(1, &wallVBO);
    glDeleteVertexArrays(1, &creditsVAO);
    glDeleteBuffers(1, &creditsVBO);
    unsigned int allTextures[] = {
        floorTexture, ceilingTexture, wallTexture,
        creditsTexture, pedestalTexture, steelTexture
    };
    glDeleteTextures(6, allTextures);
    glDeleteProgram(shaderProgram);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}