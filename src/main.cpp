#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <openglErrorReporting.h>
#include <iostream>
#include <fstream>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image/stb_image.h>

#pragma region CubeVertexData

float CubeVertexData[] = {
    // positions         // colors          // UV
    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,  0.0f, 0.0f, // 0 left-bottom-back
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,  1.0f, 0.0f, // 1 right-bottom-back
     0.5f,  0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  1.0f, 1.0f, // 2 right-top-back
    -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 0.0f,  0.0f, 1.0f, // 3 left-top-back

    -0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 1.0f,  0.0f, 0.0f, // 4 left-bottom-front
     0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 1.0f,  1.0f, 0.0f, // 5 right-bottom-front
     0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 1.0f,  1.0f, 1.0f, // 6 right-top-front
    -0.5f,  0.5f,  0.5f,  0.5f, 0.5f, 0.5f,  0.0f, 1.0f  // 7 left-top-front
};

unsigned short indices[] = {
    // Back face
    0, 1, 2,
    2, 3, 0,
    // Front face
    4, 5, 6,
    6, 7, 4,
    // Left face
    0, 3, 7,
    7, 4, 0,
    // Right face
    1, 5, 6,
    6, 2, 1,
    // Bottom face
    0, 1, 5,
    5, 4, 0,
    // Top face
    3, 2, 6,
    6, 7, 3
};

#pragma endregion

struct Shader {

    GLuint id = 0;

    bool loadShaderProgramFromFile(const char *vertexShaderPath, const char *fragmentShaderPath);

    bool loadShaderProgramFromData(const char *vertexShaderData, const char *fragmentShaderData);

    void bind() const;

    void clear() const;

    GLint getUniformLocation(const char *name) const;
};

//this allocates memory
char* readEntireFile(const char *source) {
    std::ifstream file;
    file.open(source);

    if (!file.is_open()) {
        std::cout << "Error openning file: " << source << "\n";
        return nullptr;
    }

    GLint size = 0;
    file.seekg(0, file.end);
    size = file. tellg() ;
    file.seekg(0, file.beg);

    char *fileContent = new char[size + 1] {} ;

    file.read(fileContent, size);

    file.close();

    return fileContent;
}

bool Shader::loadShaderProgramFromFile(const char *vertexShaderPath,const char *fragmentShaderPath) {

    char *vertexData = readEntireFile(vertexShaderPath);
    char *fragmentData = readEntireFile(fragmentShaderPath);

    if (vertexData == nullptr || fragmentData == nullptr) {
        delete[] vertexData;
        delete[] fragmentData;

        return false;
    }

    bool res = loadShaderProgramFromData(vertexData, fragmentData);

    delete[] vertexData;
    delete[] fragmentData;

    return res;

}

GLint createShaderFromData(const char *data, GLenum shaderType) {

    GLuint shaderId = glCreateShader(shaderType);
    glShaderSource(shaderId, 1, &data, nullptr);
    glCompileShader(shaderId);

    GLint result = 0;
    glGetShaderiv(shaderId, GL_COMPILE_STATUS, &result);

    if (!result) {
        char *message = 0;
        int l = 0;

        glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &l);

        if (l) {
            message = new char[l];

            glGetShaderInfoLog(shaderId, l, &l, message);

            message[l - 1] = 0;

            std:: cout << data << ":\n" << message << "\n";

            delete[] message;
        } else {
            std:: cout << data << ":\n" << "unknown error" << "\n";
        }

        glDeleteShader(shaderId);

        shaderId = 0;
        return shaderId;
    }

    return shaderId;

}

bool Shader::loadShaderProgramFromData(const char *vertexShaderData, const char *fragmentShaderData)
{
    auto vertexId = createShaderFromData(vertexShaderData, GL_VERTEX_SHADER);

    if (vertexId == 0) { return 0; }

    auto fragmentId = createShaderFromData(fragmentShaderData, GL_FRAGMENT_SHADER);

    if (fragmentId == 0)
    {
        glDeleteShader(vertexId);
        return 0;
    }

    id = glCreateProgram();

    glAttachShader(id, vertexId);
    glAttachShader(id, fragmentId);

    glLinkProgram(id);

    glDeleteShader(vertexId);
    glDeleteShader(fragmentId);

    GLint info = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &info);

    if (info != GL_TRUE)
    {
        char *message = 0;
        int l = 0;

        glGetProgramiv(id, GL_INFO_LOG_LENGTH, &l);

        message = new char[l];

        glGetProgramInfoLog(id, l, &l, message);

        message[l - 1] = 0;

        std::cout << "Link error: " << message << "\n";

        delete[] message;

        glDeleteProgram(id);
        id = 0;
        return 0;
    }

    glValidateProgram(id);

    return true;
}

GLint Shader::getUniformLocation(const char *name) const
{
    GLint res = glGetUniformLocation(id, name);

    if (res == -1)
    {
        std::cout << "Uniform error: " << name << "\n";
    }

    return res;
}

void Shader::bind() const {
    glUseProgram(id);
}

void Shader::clear() const {
    glDeleteProgram(id);
}

int main() {

    int windowWidth = 640;
    int windowHeight = 480;

    if (!glfwInit()) {
        std:: cout << "GLFW Init Error!\n";
        return 1;
    }

    GLFWwindow *window = glfwCreateWindow(windowWidth, windowHeight, "OpenGL mc", NULL, NULL);
    if (!window) {
        std:: cout << "Window Error!\n";
        return 1;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        return 1;
    }

    enableReportGlErrors();

    #pragma region imgui

    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    #pragma endregion

    #pragma region vao

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    #pragma endregion

    #pragma region buffer

    //create buffer / VBO / set up strides
    GLuint buffer = 0;
    glGenBuffers(1, &buffer);

    //send the data to the buffer
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(CubeVertexData), CubeVertexData, GL_STATIC_DRAW);

    //the attribute representing position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, nullptr);

    //the attribute representing color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, (void *)(sizeof(float) * 3));

    //the attribute representing uv
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 8, (void *)(sizeof(float) * 6));

    #pragma endregion

    #pragma region index buffer

        //create the buffer / EBO
        GLuint indexBuffer = 0;
        glGenBuffers(1, &indexBuffer);

        //send the data to the buffer
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    #pragma endregion

    //its good practice to unbind your vao after you are done
    glBindVertexArray(0);

    #pragma region shader loading

        Shader shader;
        shader.loadShaderProgramFromFile(RESOURCES_PATH "myshader.vert", RESOURCES_PATH "myshader.frag");
        shader.bind();

        const GLint u_time = shader.getUniformLocation("u_time");

    #pragma endregion

    #pragma region texture

    //loading the texture
    stbi_set_flip_vertically_on_load(true);
    int width, height, neChannels;
    const unsigned char* textureData = stbi_load(RESOURCES_PATH "img.png", &width, &height, &neChannels, 4);
    if (!textureData) {
        std::cerr << "Failed to load image!" << std::endl;
        return -1;
    }

    //Generating the texture
    GLuint textureID;
    glGenTextures(1, &textureID);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    //how we want our texture to scale
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    //how we want our texture to repeat
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    //sending pixels to the current texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, textureData);

    #pragma endregion

    while (!glfwWindowShouldClose(window)) {

        //inputs
        glfwPollEvents();

        //keyboard inputs
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) std::cout << "W pressed" << std::endl;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) std::cout << "A pressed" << std::endl;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) std::cout << "S pressed" << std::endl;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) std::cout << "D pressed" << std::endl;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) std::cout << "left shift pressed" << std::endl;


        //mouse inputs
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT ) == GLFW_PRESS) {
            std::cout << "LMB clicked" << std::endl;
        }
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT ) == GLFW_PRESS) {
            std::cout << "RMB clicked" << std::endl;
        }

        int w = 0 , h = 0;
        glfwGetWindowSize(window, &w, &h);
        glViewport(0, 0, w, h);

        glClearColor(0.2, 0.2, 0.2, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        #pragma region imgui

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        #pragma endregion

        // ImGui::Begin("Window");
        // ImGui::Text("Color test");
        // static float color[3] = {0.5,0.5,0.5};
        // ImGui::ColorPicker3("Color: ", color);
        // ImGui::End();

        // ImGui::ShowDemoWindow();

        shader.bind();

        glUniform1f(u_time, (float)(clock()) / 100.f);
        glUniform1i(shader.getUniformLocation("u_texture"), 0);

        glUseProgram(shader.id);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, nullptr);

        #pragma region GLM matrices

        auto model = glm::mat4(1.0f);
        auto view = glm::mat4(1.0f);
        auto proj = glm::mat4(1.0f);

        //This specifies how much we move the camera (but actually moving the world)
        view = glm::translate(view, glm::vec3(1.0f, -0.5f, -2.0f));
        // The fov
        proj = glm::perspective(glm::radians(45.0f), (float) windowWidth / (float) windowHeight, 0.01f, 100.0f);

        GLint u_model = shader.getUniformLocation("u_model");
        glUniformMatrix4fv(u_model, 1, GL_FALSE, glm::value_ptr(model)); //sends the variable to the shader

        GLint u_view = shader.getUniformLocation("u_view");
        glUniformMatrix4fv(u_view, 1, GL_FALSE, glm::value_ptr(view));

        GLint u_proj = shader.getUniformLocation("u_proj");
        glUniformMatrix4fv(u_proj, 1, GL_FALSE, glm::value_ptr(proj));

        #pragma endregion

        #pragma region imgui

        ImGui::Render();
        int display_w = 0, display_h = 0;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        #pragma endregion

        glfwSwapBuffers(window);

    }

    glDeleteBuffers(1, &buffer);
    glfwDestroyWindow(window);
    glfwTerminate();
}