#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

#include "imgui_internal.h"
#include "core/mesh.h"
#include "core/assimpLoader.h"
#include "core/texture.h"
#include "core/Camera.h"
#include "core/LightObj.h"
#include "core/Transform.h"
#include "core/Material.h"
// #define MAC_CLION
#define VSTUDIO

#ifdef MAC_CLION
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#endif

#ifdef VSTUDIO
// Note: install imgui with:
//     ./vcpkg.exe install imgui[glfw-binding,opengl3-binding]
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#endif

int g_width = 800;
int g_height = 600;

float cameraSpeed = 1.0f;

double currentTime = glfwGetTime();
double finishFrameTime = 0.0;
float deltaTime = 0.0f;
bool holdingRMB = false;

GLenum drawMode = GL_TRIANGLES;

Core::Camera camera(glm::vec3(0.0f, 0.0f, 10.0f), glm::vec2(g_width, g_height));

core::LightObj light1(glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(-2.0f, 0.0f, 0.0f), 1, 256, 0);

core::LightObj light2(glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(2.0f, 0.0f, 0.0f), 1, 256, 0);

core::LightObj light3(glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, 2.0f, 0.0f), 1, 256, 0);

float ambientIntensity = 0.1f;

std::vector<core::LightObj*> lights;



void CameraCallBack(GLFWwindow *window, double xpos, double ypos) {
    if (holdingRMB) {
        camera.MouseInput(window, xpos, ypos);
    }
    else
        camera.SetFirstMouse(true);
}

void MouseButtonCallBack(GLFWwindow *window, int button, int action, int mods);

void ScrollCallBack(GLFWwindow *window, double xoffset, double yoffset) {
    camera.ScrollInput(window, xoffset, yoffset);
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
    else
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
   camera.Input(window, cameraSpeed * deltaTime);

}

unsigned int framebuffer;
unsigned int textureColorbuffer;
unsigned int rbo;

void CreateFrameBuffer() {
    //start - framebuffer setup
    //creating the framebuffer
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

    //create the color buffer attachment

    glGenTextures(1, &textureColorbuffer);
    glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, g_width, g_height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    // attach it to currently bound framebuffer object
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorbuffer, 0);

    //create the render buffer attachment

    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, g_width, g_height);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    //the actual attachment to the framebuffer
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    //check to see if everything worked
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        printf("ERROR::FRAMEBUFFER:: Framebuffer is not complete!\n");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


void framebufferSizeCallback(GLFWwindow *window,
                             int width, int height) {
    g_width = width;
    g_height = height;
    glViewport(0, 0, width, height);
    camera.ChangeAspectRatio(glm::vec2(g_width, g_height));

    CreateFrameBuffer();
}

std::string readFileToString(const std::string &filePath) {
    std::ifstream fileStream(filePath, std::ios::in);
    if (!fileStream.is_open()) {
        printf("Could not open file: %s\n", filePath.c_str());
        return "";
    }
    std::stringstream buffer;
    buffer << fileStream.rdbuf();
    return buffer.str();
}

GLuint generateShader(const std::string &shaderPath, GLuint shaderType) {
    printf("Loading shader: %s\n", shaderPath.c_str());
    const std::string shaderText = readFileToString(shaderPath);
    const GLuint shader = glCreateShader(shaderType);
    const char *s_str = shaderText.c_str();
    glShaderSource(shader, 1, &s_str, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        printf("Error! Shader issue [%s]: %s\n", shaderPath.c_str(), infoLog);
    }
    return shader;
}


void LoadTextures(const unsigned int shaderProgram, core::Texture &difTexture, core::Texture &normalTexture ) {
    GLint difTextureUniform = glGetUniformLocation(shaderProgram, "difTex");
    GLint normalTextureUniform = glGetUniformLocation(shaderProgram, "normalTex");
    // glUseProgram(shaderProgram);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(difTextureUniform, 0);
    glBindTexture(GL_TEXTURE_2D, difTexture.getId());
    glActiveTexture(GL_TEXTURE1);
    glUniform1i(normalTextureUniform, 1);
    glBindTexture(GL_TEXTURE_2D, normalTexture.getId());
    // glBindVertexArray(0);
}

/**
 * make sure to put this between ImGui::Begin and End.
 */
void ChangeObjectTransforms(core::Model* object,const std::string name) {
    if (ImGui::CollapsingHeader((name + "Input").c_str())) {
        if (ImGui::InputFloat3((name + "Scale").c_str(), &object->transform.scale[0])) {
            object->transform.Scale(object->transform.scale);
        }
        if (ImGui::InputFloat3((name + "Position").c_str(), &object->transform.position[0])) {
            object->transform.Translate(object->transform.position);
        }
        if (ImGui::InputFloat3((name + "Rotation").c_str(), &object->transform.rotation[0])) {
            object->transform.Rotate(object->transform.rotation);
        }
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow *window = glfwCreateWindow(g_width, g_height, "LearnOpenGL", NULL, NULL);
    if (window == NULL) {
        printf("Failed to create GLFW window\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, CameraCallBack);
    glfwSetMouseButtonCallback(window, MouseButtonCallBack);
    glfwSetScrollCallback(window, ScrollCallBack);

    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    //Setup platforms
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 400");

    glEnable(GL_DEPTH_TEST);
    glFrontFace(GL_CCW);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);



    const GLuint modelVertexShader = generateShader("shaders/modelVertex.vs", GL_VERTEX_SHADER);
    const GLuint fragmentShader = generateShader("shaders/fragment.fs", GL_FRAGMENT_SHADER);
    const GLuint lightObjShader = generateShader("shaders/lightObj.frag", GL_FRAGMENT_SHADER);
    const GLuint fbFragmentShader = generateShader("shaders/fbFragment.fs", GL_FRAGMENT_SHADER);
    const GLuint fbVertexShader = generateShader("shaders/vertex.vs", GL_VERTEX_SHADER);

    int success;
    char infoLog[512];
    const unsigned int modelShaderProgram = glCreateProgram();
    glAttachShader(modelShaderProgram, modelVertexShader);
    glAttachShader(modelShaderProgram, fragmentShader);
    glLinkProgram(modelShaderProgram);
    glGetProgramiv(modelShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(modelShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }
    const unsigned int lightObjShaderProgram = glCreateProgram();
    glAttachShader(lightObjShaderProgram, modelVertexShader);
    glAttachShader(lightObjShaderProgram, lightObjShader);
    glLinkProgram(lightObjShaderProgram);
    glGetProgramiv(lightObjShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(lightObjShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }

    const unsigned int fbShaderProgram = glCreateProgram();
    glAttachShader(fbShaderProgram, fbVertexShader);
    glAttachShader(fbShaderProgram, fbFragmentShader);
    glLinkProgram(fbShaderProgram);
    glGetProgramiv(fbShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(fbShaderProgram, 512, NULL, infoLog);
        printf("Error! Making Shader Program: %s\n", infoLog);
    }


    glDeleteShader(modelVertexShader);
    glDeleteShader(fragmentShader);
    glDeleteShader(lightObjShader);
    glDeleteShader(fbFragmentShader);
    glDeleteShader(fbVertexShader);




    core::Model suzanne = core::AssimpLoader::loadModel("models/nonormalmonkey.obj");
    core::Model sphere = core::AssimpLoader::loadModel("models/BlenderSphere.obj");
    core::Model donquixoteplush = core::AssimpLoader::loadModel("models/donquixoteplush.obj");
    core::Model lightSphere = core::AssimpLoader::loadModel("models/BlenderSphere.obj");
    core::Mesh quad = core::Mesh::generateQuad();
    core::Model quadModel({quad});

    quadModel.transform.Translate(glm::vec3(0,0,-2.5));
    quadModel.transform.Rotate(glm::vec3(0, 0, 180));
    quadModel.transform.Scale(glm::vec3(5, 5, 1));

    core::Material lit;
    core::Material brick;
    lit.CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
    lit.SetDiffuseTexture("textures/donplush.png");
    brick.CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
    brick.SetBothTextures("textures/red_brick_diff_4k.png", "textures/red_brick_nor_gl_4k.png");
    donquixoteplush.SetMaterial(lit);
    suzanne.SetMaterial(lit);
    sphere.SetMaterial(brick);
    sphere.transform.Translate(glm::vec3(0, 4, 0));

    core::Mesh screenQuad = core::Mesh::generateQuad();
    core::Model screenQuadModel({ screenQuad });

    core::Texture brickNormalTexture("Textures/red_brick_nor_gl_4k.png");
    core::Texture whiteSquare("textures/WhiteSquare.png");

    glm::vec4 clearColor = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);
    glClearColor(clearColor.r,
                 clearColor.g, clearColor.b, clearColor.a);

    lights.push_back(&light1);
    lights.push_back(&light2);
    lights.push_back(&light3);

    GLint objectLightAmountUniform = glGetUniformLocation(modelShaderProgram, "lightsAmount");
    glUseProgram(modelShaderProgram);
    glUniform1i(objectLightAmountUniform, lights.size());
    glBindVertexArray(0);
    objectLightAmountUniform = glGetUniformLocation(lit.GetShaderProgram(), "lightsAmount");
    glUseProgram(lit.GetShaderProgram());
    glUniform1i(objectLightAmountUniform, lights.size());
    glBindVertexArray(0);
    objectLightAmountUniform = glGetUniformLocation(brick.GetShaderProgram(), "lightsAmount");
    glUseProgram(brick.GetShaderProgram());
    glUniform1i(objectLightAmountUniform, lights.size());
    glBindVertexArray(0);

    GLint vpMatrixUniform = glGetUniformLocation(modelShaderProgram, "vpMatrix");
    GLint mMatrixUniform = glGetUniformLocation(modelShaderProgram, "mMatrix");
    GLint lightVpMatrixUniform = glGetUniformLocation(lightObjShaderProgram, "vpMatrix");
    GLint lightMMatrixUniform = glGetUniformLocation(lightObjShaderProgram, "mMatrix");
    GLint camPosUniform = glGetUniformLocation(modelShaderProgram, "camPos");

    GLint sceneTextureUniform = glGetUniformLocation(fbShaderProgram, "scene");
    GLint fbTypeUniform = glGetUniformLocation(fbShaderProgram, "type");
    int fbType = 0;

    CreateFrameBuffer();

    while (!glfwWindowShouldClose(window)) {
        //first pass
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Raw Engine v2");
        if (ImGui::CollapsingHeader("test")) {
            ImGui::Text("Hello :)");
        }
        if (ImGui::Button("Switch Draw Mode")) {
            if (drawMode == GL_TRIANGLES) {
                drawMode = GL_LINES;
            }
            else {
                drawMode = GL_TRIANGLES;
            }
        }
        // if (ImGui::InputFloat3("LightPos", &lightPos[0])) {
        //     light1.SetPos(lightPos);
        // }
        // if (ImGui::ColorPicker4("LightColor", &lightColor[0])) {
        //     light1.SetColor(lightColor);
        // }
        ImGui::InputFloat("Speed", &cameraSpeed, 1);
        ImGui::SliderFloat("Ambient Intensity", &ambientIntensity, 0, 1);
        ImGui::InputInt("fbType", &fbType);
        ImGui::BeginTabBar("Stuff");
        if (ImGui::BeginTabItem("Objects")) {
            ChangeObjectTransforms(&sphere, "Sphere");
            ChangeObjectTransforms(&suzanne, "Suzanne");
            ChangeObjectTransforms(&donquixoteplush, "Donplush");
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Lights")) {
            for (int i = 0; i < static_cast<int>(lights.size()); i++) {
                ImGui::PushID(i);

                glm::vec4 lightColor = lights[i]->GetColor();
                float lightIntensity = lights[i]->GetIntensity();
                float lightSpecInt = lights[i]->GetSpecularIntensity();
                float lightType = lights[i]->GetType();

                std::string lightGuiName = "Light" + std::to_string(i+1);
                if (ImGui::CollapsingHeader(lightGuiName.c_str())) {
                    if (lightType == 0) {
                        // glm::vec3 lightPos = lights[i]->transform.GetPosition();
                        if (ImGui::InputFloat3("LightPos", &lights[i]->transform.position[0])) {
                            lights[i]->transform.Translate(lights[i]->transform.position);
                        }
                    }
                    else if (lightType == 1) {
                        // glm::vec3 lightDir = lights[i]->transform.GetRotation();
                        if (ImGui::InputFloat3("LightDir", &lights[i]->transform.rotation[0])) {
                            lights[i]->transform.Rotate(lights[i]->transform.rotation);
                        }
                    }
                    if (ImGui::InputFloat("Intensity", &lightIntensity, 1)) {
                        lights[i]->SetIntensity(lightIntensity);
                    }
                    if (ImGui::InputFloat("Specular Intensity", &lightSpecInt)) {
                        lights[i]->SetSpecularIntensity(lightSpecInt);
                    }
                    if (ImGui::ColorEdit4("LightColor", &lightColor[0])) {
                        lights[i]->SetColor(lightColor);
                    }
                    if ( ImGui::InputFloat("LightType", &lightType)) {
                        lights[i]->SetType(lightType);
                    }
                }



                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();

        ImGui::End();

        for (int i = 0; i < static_cast<int>(lights.size()); i++) {
            float lightType = lights[i]->GetType();
            std::string lightUniformString = "lights[" + std::to_string(i) + "].";
            glUseProgram(modelShaderProgram);
            GLint lightColorUniform = glGetUniformLocation(modelShaderProgram, (lightUniformString + "color").c_str());
            GLint lightPositionUniform = glGetUniformLocation(modelShaderProgram, (lightUniformString + "position").c_str());
            GLint lightIntensityUniform = glGetUniformLocation(modelShaderProgram, (lightUniformString + "intensity").c_str());
            GLint lightSpecIntensityUniform = glGetUniformLocation(modelShaderProgram, (lightUniformString + "specularIntensity").c_str());
            GLint lightTypeUniform = glGetUniformLocation(modelShaderProgram, (lightUniformString + "type").c_str());
            glUniform1f(lightTypeUniform, lightType);
            glUniform4fv(lightColorUniform, 1, &lights[i]->GetColor()[0]);
            if (lightType == 0) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.position[0]);
            }
            else if (lightType == 1) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.GetFowDir()[0]);
            }
            glUniform1f(lightIntensityUniform, lights[i]->GetIntensity());
            glUniform1f(lightSpecIntensityUniform, lights[i]->GetSpecularIntensity());
            glBindVertexArray(0);

            const unsigned int litShaderProgram = lit.GetShaderProgram();
            glUseProgram(litShaderProgram);
            lightColorUniform = glGetUniformLocation(litShaderProgram, (lightUniformString + "color").c_str());
            lightPositionUniform = glGetUniformLocation(litShaderProgram, (lightUniformString + "position").c_str());
            lightIntensityUniform = glGetUniformLocation(litShaderProgram, (lightUniformString + "intensity").c_str());
            lightSpecIntensityUniform = glGetUniformLocation(litShaderProgram, (lightUniformString + "specularIntensity").c_str());
            lightTypeUniform = glGetUniformLocation(litShaderProgram, (lightUniformString + "type").c_str());
            glUniform1f(lightTypeUniform, lightType);
            glUniform4fv(lightColorUniform, 1, &lights[i]->GetColor()[0]);
            if (lightType == 0) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.position[0]);
            }
            else if (lightType == 1) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.GetFowDir()[0]);
            }
            glUniform1f(lightIntensityUniform, lights[i]->GetIntensity());
            glUniform1f(lightSpecIntensityUniform, lights[i]->GetSpecularIntensity());
            glBindVertexArray(0);

            const unsigned int brickShaderProgram = brick.GetShaderProgram();
            glUseProgram(brickShaderProgram);
            lightColorUniform = glGetUniformLocation(brickShaderProgram, (lightUniformString + "color").c_str());
            lightPositionUniform = glGetUniformLocation(brickShaderProgram, (lightUniformString + "position").c_str());
            lightIntensityUniform = glGetUniformLocation(brickShaderProgram, (lightUniformString + "intensity").c_str());
            lightSpecIntensityUniform = glGetUniformLocation(brickShaderProgram, (lightUniformString + "specularIntensity").c_str());
            lightTypeUniform = glGetUniformLocation(brickShaderProgram, (lightUniformString + "type").c_str());
            glUniform1f(lightTypeUniform, lightType);
            glUniform4fv(lightColorUniform, 1, &lights[i]->GetColor()[0]);
            if (lightType == 0) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.position[0]);
            }
            else if (lightType == 1) {
                glUniform3fv(lightPositionUniform, 1, &lights[i]->transform.GetFowDir()[0]);
            }
            glUniform1f(lightIntensityUniform, lights[i]->GetIntensity());
            glUniform1f(lightSpecIntensityUniform, lights[i]->GetSpecularIntensity());
            glBindVertexArray(0);

            glUseProgram(lightObjShaderProgram);
            GLint lightDebugColUniform = glGetUniformLocation(lightObjShaderProgram, "lightColor");
            lightSphere.transform.Translate(lights[i]->transform.position);
            lightSphere.transform.Scale(glm::vec3(lights[i]->GetIntensity() * 0.2f));
            glUniformMatrix4fv(lightVpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera.GetViewProjection()));
            glUniformMatrix4fv(lightMMatrixUniform, 1, GL_FALSE, glm::value_ptr(lightSphere.transform.getModelMatrix()));
            glUniform4fv(lightDebugColUniform, 1, &lights[i]->GetColor()[0]);
            if (lightType != 1) {
                lightSphere.render(GL_LINES);
            }
            else {
                suzanne.render(GL_LINES);
            }
            glBindVertexArray(0);
        }
        processInput(window);

        camera.ControlCamera();
        glUseProgram(modelShaderProgram);
        glUniformMatrix4fv(vpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera.GetViewProjection()));
        glUniformMatrix4fv(mMatrixUniform, 1, GL_FALSE, glm::value_ptr(quadModel.transform.getModelMatrix()));
        LoadTextures(modelShaderProgram,whiteSquare, brickNormalTexture);
        quadModel.render(drawMode);
        glBindVertexArray(0);


        lit.SetCamUniforms(&camera);
        brick.SetCamUniforms(&camera);

        donquixoteplush.SetMaterialTextures();
        donquixoteplush.SetMaterialMatrixUniform();
        donquixoteplush.render(drawMode);

        suzanne.SetMaterialTextures();
        suzanne.SetMaterialMatrixUniform();
        suzanne.render(drawMode);

        sphere.SetMaterialTextures();
        sphere.SetMaterialMatrixUniform();
        sphere.render(drawMode);



        GLint lightAI0Uniform = glGetUniformLocation(modelShaderProgram, "ambientIntensity");
        glUseProgram(modelShaderProgram);
        glUniform1f(lightAI0Uniform, ambientIntensity);
        glBindVertexArray(0);
        lightAI0Uniform = glGetUniformLocation(lit.GetShaderProgram(), "ambientIntensity");
        glUseProgram(lit.GetShaderProgram());
        glUniform1f(lightAI0Uniform, ambientIntensity);
        glBindVertexArray(0);
        lightAI0Uniform = glGetUniformLocation(brick.GetShaderProgram(), "ambientIntensity");
        glUseProgram(brick.GetShaderProgram());
        glUniform1f(lightAI0Uniform, ambientIntensity);
        glBindVertexArray(0);


        // second pass
        glBindFramebuffer(GL_FRAMEBUFFER, 0); // back to default
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(fbShaderProgram);
        //tell shader program to use the framebuffer texture
        glActiveTexture(GL_TEXTURE0);
        glUniform1i(sceneTextureUniform, 0);
        glBindTexture(GL_TEXTURE_2D, textureColorbuffer);
        glUniform1i(fbTypeUniform, fbType);
        glDisable(GL_DEPTH_TEST);
        screenQuadModel.render(GL_TRIANGLES);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
        finishFrameTime = glfwGetTime();
        deltaTime = static_cast<float>(finishFrameTime - currentTime);
        currentTime = finishFrameTime;
    }

    glDeleteProgram(modelShaderProgram);
    glDeleteProgram(lightObjShaderProgram);
    lit.DeleteShaderProgram();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}

    void MouseButtonCallBack(GLFWwindow *window, int button, int action, int mods) {
        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
            holdingRMB = true;
        }
        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE) {
            holdingRMB = false;
        }
    }


