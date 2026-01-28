#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm.hpp>
#include <gtc/matrix_transform.hpp>
#include <vector>
#include <iostream>
#include <shader.hpp> // Assure-toi que ce header est bien présent dans ton projet

#define M_PI 3.14159265358979323846f
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace glm;

// --- CONFIGURATION & ÉTATS ---
vec3 cameraPos(0.0f, 10.0f, 40.0f);
vec3 cameraFront(0.0f, 0.0f, -1.0f);
vec3 cameraUp(0.0f, 1.0f, 0.0f);

float yaw = -90.0f;
float pitch = 0.0f;
float lastX = 512, lastY = 384;
float fov = 45.0f;
float sensitivity = 0.1f;
bool firstMouse = true;

enum CameraMode { MODE_FREE, MODE_FOLLOW_EARTH, MODE_FOLLOW_MOON };
CameraMode currentMode = MODE_FREE;

// --- GESTION DES ENTRÉES ---
void moveCamera(GLFWwindow* window, float deltaTime, vec3 posTerre, vec3 posLune) {
    float cameraSpeed = 20.0f * deltaTime;

    // Switch de mode caméra
    if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) currentMode = MODE_FOLLOW_EARTH;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) currentMode = MODE_FOLLOW_MOON;

    // Reset caméra
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        currentMode = MODE_FREE;
        cameraPos = vec3(0.0f, 10.0f, 40.0f);
        cameraFront = vec3(0.0f, 0.0f, -1.0f);
        yaw = -90.0f; pitch = 0.0f; fov = 45.0f;
    }

    // Sortie du mode automatique si mouvement manuel
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        currentMode = MODE_FREE;
    }

    if (currentMode == MODE_FOLLOW_EARTH) {
        cameraPos = posTerre + vec3(5.0f, 1.5f, 5.0f);
        cameraFront = normalize(posTerre - cameraPos);
    }
    else if (currentMode == MODE_FOLLOW_MOON) {
        cameraPos = posLune + vec3(1.2f, 0.4f, 1.2f);
        cameraFront = normalize(posLune - cameraPos);
    }
    else {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += cameraSpeed * cameraFront;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= cameraSpeed * cameraFront;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= normalize(cross(cameraFront, cameraUp)) * cameraSpeed;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += normalize(cross(cameraFront, cameraUp)) * cameraSpeed;
    }

    // Zoom dynamique (touche Z)
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        fov -= 35.0f * deltaTime;
        if (fov < 2.0f) fov = 2.0f;
    }
    else {
        if (fov < 45.0f) fov += 35.0f * deltaTime;
        if (fov > 45.0f) fov = 45.0f;
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;

    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    cameraFront = normalize(vec3(
        cos(radians(yaw)) * cos(radians(pitch)),
        sin(radians(pitch)),
        sin(radians(yaw)) * cos(radians(pitch))
    ));
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset * 2.0f;
    if (fov < 1.0f) fov = 1.0f;
    if (fov > 45.0f) fov = 45.0f;
}

// --- GÉNÉRATION DE LA SPHÈRE ---
void createSphere(std::vector<float>& vertices, std::vector<unsigned int>& indices, float radius, unsigned int slices, unsigned int stacks) {
    for (unsigned int stack = 0; stack <= stacks; ++stack) {
        float phi = M_PI * stack / stacks;
        for (unsigned int slice = 0; slice <= slices; ++slice) {
            float theta = 2.0f * M_PI * slice / slices;
            float x = cos(theta) * sin(phi);
            float y = cos(phi);
            float z = sin(theta) * sin(phi);

            // Positions
            vertices.push_back(radius * x);
            vertices.push_back(radius * y);
            vertices.push_back(radius * z);
            // Normales (pour l'éclairage)
            vertices.push_back(x);
            vertices.push_back(y);
            vertices.push_back(z);
            // Coordonnées de texture
            vertices.push_back((float)slice / slices);
            vertices.push_back((float)stack / stacks);
        }
    }

    for (unsigned int stack = 0; stack < stacks; ++stack) {
        for (unsigned int slice = 0; slice < slices; ++slice) {
            unsigned int top = stack * (slices + 1) + slice;
            unsigned int bottom = (stack + 1) * (slices + 1) + slice;

            indices.push_back(top);
            indices.push_back(bottom);
            indices.push_back(top + 1);

            indices.push_back(top + 1);
            indices.push_back(bottom);
            indices.push_back(bottom + 1);
        }
    }
}

int main() {
    // Initialisation GLFW
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 768, "Systeme Solaire OpenGL", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glEnable(GL_DEPTH_TEST);

    // Chargement Shaders
    GLuint ShaderProgram = LoadShaders("shader/SimpleVertexShader.vertexshader", "shader/SimpleFragmentShader.fragmentshader");

    // Géométrie de la sphère
    std::vector<float> sphVerts;
    std::vector<unsigned int> sphInds;
    createSphere(sphVerts, sphInds, 1.0f, 64, 32);

    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sphVerts.size() * sizeof(float), sphVerts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphInds.size() * sizeof(unsigned int), sphInds.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // Chargement Textures
    auto loadTex = [](const char* path) {
        GLuint id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        int w, h, ch;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* d = stbi_load(path, &w, &h, &ch, 0);
        if (d) {
            GLenum format = (ch == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, d);
            glGenerateMipmap(GL_TEXTURE_2D);
            stbi_image_free(d);
        }
        else {
            std::cout << "Echec chargement texture : " << path << std::endl;
        }
        return id;
        };

    GLuint earthTex = loadTex("Texture/earth.jpg");
    GLuint earthNightTex = loadTex("Texture/earth2.jpg");
    GLuint sunTex = loadTex("Texture/sun.jpg");
    GLuint moonTex = loadTex("Texture/moon.jpg");
    GLuint skyTex = loadTex("Texture/stars.jpg");

    // Récupération des Uniforms
    GLuint modelID = glGetUniformLocation(ShaderProgram, "modelMatrix");
    GLuint viewID = glGetUniformLocation(ShaderProgram, "viewMatrix");
    GLuint projID = glGetUniformLocation(ShaderProgram, "projectionMatrix");
    GLuint isStarID = glGetUniformLocation(ShaderProgram, "isStar");
    GLuint lightDirID = glGetUniformLocation(ShaderProgram, "lightDirection");
    GLuint lightColID = glGetUniformLocation(ShaderProgram, "lightColor");
    GLuint ambientID = glGetUniformLocation(ShaderProgram, "ambientLightIntensity");
    GLuint viewPosID = glGetUniformLocation(ShaderProgram, "viewPos");
    GLuint timeID = glGetUniformLocation(ShaderProgram, "time");
    GLuint nightLoc = glGetUniformLocation(ShaderProgram, "hasNightTexture");
    GLuint isMoonLoc = glGetUniformLocation(ShaderProgram, "isMoon");

    // --- BOUCLE DE RENDU ---
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        static float lastF = 0;
        float deltaTime = currentFrame - lastF;
        lastF = currentFrame;

        // Calcul des positions orbitales

        vec3 posTerre = vec3(cos(currentFrame * 0.3f) * 25.0f, 0.0f, sin(currentFrame * 0.3f) * 25.0f);
        vec3 posLune = posTerre + vec3(cos(currentFrame * 1.0f) * 4.5f, 0.0f, sin(currentFrame * 0.5f) * 4.5f);

        moveCamera(window, deltaTime, posTerre, posLune);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(ShaderProgram);

        mat4 View = lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        mat4 Proj = perspective(radians(fov), 1024.0f / 768.0f, 0.1f, 1500.0f);
        glUniformMatrix4fv(viewID, 1, GL_FALSE, &View[0][0]);
        glUniformMatrix4fv(projID, 1, GL_FALSE, &Proj[0][0]);
        glUniform3fv(viewPosID, 1, &cameraPos[0]);
        glUniform1f(timeID, currentFrame);

        // 1. SKYBOX (En premier, sans écriture dans le depth buffer)
        glDepthMask(GL_FALSE);
        glUniform1i(isStarID, 1);
        mat4 modelSky = translate(mat4(1.0f), cameraPos);
        modelSky = scale(modelSky, vec3(800.0f));
        glUniformMatrix4fv(modelID, 1, GL_FALSE, &modelSky[0][0]);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, skyTex);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, (GLsizei)sphInds.size(), GL_UNSIGNED_INT, 0);
        glDepthMask(GL_TRUE);

        // 2. SOLEIL
        glUniform1i(isStarID, 1);
        mat4 modelSun = rotate(mat4(1.0f), currentFrame * 0.1f, vec3(0, 1, 0));
        modelSun = scale(modelSun, vec3(5.0f));
        glUniformMatrix4fv(modelID, 1, GL_FALSE, &modelSun[0][0]);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, sunTex);
        glDrawElements(GL_TRIANGLES, (GLsizei)sphInds.size(), GL_UNSIGNED_INT, 0);

        // 3. TERRE
        glUniform1i(isStarID, 0); glUniform1i(isMoonLoc, 0); glUniform1i(nightLoc, 1);
        glUniform3fv(lightDirID, 1, &normalize(posTerre)[0]); // La lumière vient du centre (Soleil)
        glUniform3f(lightColID, 1.0f, 1.0f, 0.9f);
        glUniform1f(ambientID, 0.05f);

        mat4 modelEarth = translate(mat4(1.0f), posTerre);

        modelEarth = rotate(modelEarth, currentFrame * 0.2f, vec3(0, 1, 0));

        modelEarth = scale(modelEarth, vec3(1.5f));
        glUniformMatrix4fv(modelID, 1, GL_FALSE, &modelEarth[0][0]);

        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, earthTex);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, earthNightTex);
        glUniform1i(glGetUniformLocation(ShaderProgram, "textureDay"), 0);
        glUniform1i(glGetUniformLocation(ShaderProgram, "textureNight"), 1);
        glDrawElements(GL_TRIANGLES, (GLsizei)sphInds.size(), GL_UNSIGNED_INT, 0);

        // 4. LUNE
        glUniform1i(nightLoc, 0); glUniform1i(isMoonLoc, 1); glUniform1i(isStarID, 0);
        glUniform3fv(lightDirID, 1, &normalize(posLune)[0]);

        mat4 modelMoon = translate(mat4(1.0f), posLune);
        modelMoon = rotate(modelMoon, currentFrame * 0.5f, vec3(0, 1, 0));
        modelMoon = scale(modelMoon, vec3(0.4f));
        glUniformMatrix4fv(modelID, 1, GL_FALSE, &modelMoon[0][0]);

        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, moonTex);
        glDrawElements(GL_TRIANGLES, (GLsizei)sphInds.size(), GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Nettoyage
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glfwTerminate();
    return 0;
}


