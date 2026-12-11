#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <nfd.h>
#include <nfd_glfw3.h>
#include <lua.hpp>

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

core::Camera camera(glm::vec3(0.0f, 0.0f, 10.0f), glm::vec2(g_width, g_height));

core::LightObj light1(glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(-2.0f, 0.0f, 0.0f), 1, 256, 0);

core::LightObj light2(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(2.0f, 0.0f, 0.0f), 1, 256, 0);

core::LightObj light3(glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, 2.0f, 0.0f), 1, 256, 0);

float ambientIntensity = 0.1f;

std::vector<core::LightObj*> lights;
std::vector<core::Material*> materials;


void set_native_window(GLFWwindow* glfwWindow, nfdwindowhandle_t* nativeWindow) {
    if (!NFD_GetNativeWindowFromGLFWWindow(glfwWindow, nativeWindow)) {
        printf("NFD_GetNativeWindowFromGLFWWindow failed\n");
    }
}

std::string ReadFilePath(GLFWwindow* window) {
    std::string outPath;
    char* path;
    nfdopendialogu8args_t args = {0};
    set_native_window(window, &args.parentWindow);
    const nfdresult_t res = NFD_OpenDialogU8_With(&path, &args);
    switch (res) {
        case NFD_OKAY:
            printf("NFD_OpenDialogU8_With success: %s\n", path);
            outPath = path;
            NFD_FreePathU8(path);
            break;
        case NFD_CANCEL:
            printf("NFD_OpenDialogU8_With cancelled\n");
            break;
        case NFD_ERROR:
            printf("NFD_OpenDialogU8_With error: %s\n", NFD_GetError());
            break;
        default:
            break;
    }
    return outPath;
}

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
void CreateImGui(core::Model* object) {
    if (ImGui::CollapsingHeader(object->GetName().c_str())) {
        if (ImGui::InputFloat3("Scale", &object->transform.scale[0])) {
            object->transform.Scale(object->transform.scale);
        }
        if (ImGui::InputFloat3("Position", &object->transform.position[0])) {
            object->transform.Translate(object->transform.position);
        }
        if (ImGui::InputFloat3("Rotation", &object->transform.rotation[0])) {
            object->transform.Rotate(object->transform.rotation);
        }
        ImGui::Checkbox("enabled", &object->enabled);

        core::Material current_materal = object->GetCurrentMaterial(); //found the code for the dropdown box from https://github.com/ocornut/imgui/issues/1658
        if (ImGui::BeginCombo("##combo", current_materal.name.c_str())) // The second parameter is the label previewed before opening the combo.
        {
            for (int n = 0; n < materials.size(); n++)
            {
                bool is_selected = (&current_materal == materials[n]); // You can store your selection however you want, outside or inside your objects
                if (ImGui::Selectable(materials[n]->name.c_str(), is_selected))
                    object->SetMaterial(*materials[n]);
                if (is_selected)
                ImGui::SetItemDefaultFocus();   // You may set the initial focus when opening the combo (scrolling + for keyboard navigation support)
        }
            ImGui::EndCombo();
        }
    }
}

void CreateImGui(core::LightObj* light, int i) {
    ImGui::PushID(i);
    glm::vec4 lightColor = light->GetColor();
    float lightIntensity = light->GetIntensity();
    float lightSpecInt = light->GetSpecularIntensity();
    float lightType = light->GetType();

    std::string lightGuiName = "Light" + std::to_string(i+1);
    if (ImGui::CollapsingHeader(lightGuiName.c_str())) {
        if (lightType == 0) {
            // glm::vec3 lightPos = lights[i]->transform.GetPosition();
            if (ImGui::InputFloat3("LightPos", &light->transform.position[0])) {
                light->transform.Translate(light->transform.position);
            }
        }
        else if (lightType == 1) {
            // glm::vec3 lightDir = lights[i]->transform.GetRotation();
            if (ImGui::InputFloat3("LightDir", &light->transform.rotation[0])) {
                light->transform.Rotate(light->transform.rotation);
            }
        }
        if (ImGui::InputFloat("Intensity", &lightIntensity, 1)) {
            light->SetIntensity(lightIntensity);
        }
        if (ImGui::InputFloat("Specular Intensity", &lightSpecInt)) {
            light->SetSpecularIntensity(lightSpecInt);
        }
        if (ImGui::ColorEdit4("LightColor", &lightColor[0])) {
            light->SetColor(lightColor);
        }
        if ( ImGui::InputFloat("LightType", &lightType)) {
            light->SetType(lightType);
        }
    }
}

void CreateImGui(core::Material* material, GLFWwindow* window) {
    if (ImGui::CollapsingHeader(material->name.c_str())) {
        if (ImGui::ImageButton("Diffuse", material->GetDiffuseTexture().getId(), ImVec2(40, 40))) {
            std::string filepath = ReadFilePath(window);
            if (!filepath.empty()) {
                material->SetDiffuseTexture(filepath);
            }
        } ImGui::SameLine();
        if (ImGui::ImageButton("Normal", material->GetNormalTexture().getId(), ImVec2(40, 40))) {
            std::string filepath = ReadFilePath(window);
            if (!filepath.empty()) {material->SetNormalTexture(filepath);}
        }
    }
}

int main() {
    // lua_State *lua = luaL_newstate();
    // luaL_openlibs(lua);
    // luaL_loadfile(lua, "helloworld.lua");
    // lua_call(lua, 0, 0);
    //
    //
    // // lua_getglobal(lua, "grade");
    // // if (lua_isnumber(lua, -1)) {
    // //     int grade = lua_tonumber(lua, -1);
    // //     printf("The Grade is %d\n", grade);
    // // }
    //
    // lua_getglobal(lua, "MouseClick");
    // lua_pushinteger(lua, 20);
    // lua_pushinteger(lua, 30);
    // lua_pushstring(lua, "Middle Button");
    //
    // lua_call(lua, 3, 4);
    //
    // int top = lua_gettop(lua);
    // for (int i = 1; i <= top; i++) {
    //     if (!lua_isnil(lua, -1)) {
    //         float value = lua_tonumber(lua, -1);
    //         printf("[%d] = %f\n", i, value);
    //         lua_pop(lua, 1);
    //     }
    // }
    //
    // lua_close(lua);
    //
    // return 0;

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

    // initialize NFD
    if (NFD_Init() != NFD_OKAY) {
        printf("NFD_Init failed: %s\n", NFD_GetError());
        return 0;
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
    const GLuint lightObjShader = generateShader("shaders/lightObj.frag", GL_FRAGMENT_SHADER);
    const GLuint fbFragmentShader = generateShader("shaders/fbFragment.fs", GL_FRAGMENT_SHADER);
    const GLuint fbVertexShader = generateShader("shaders/vertex.vs", GL_VERTEX_SHADER);

    int success;
    char infoLog[512];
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
    glDeleteShader(lightObjShader);
    glDeleteShader(fbFragmentShader);
    glDeleteShader(fbVertexShader);




    core::Model suzanne = core::AssimpLoader::loadModel("models/nonormalmonkey.obj");
    suzanne.SetName("suzanne");

    core::Model sphere = core::AssimpLoader::loadModel("models/BlenderSphere.obj");
    sphere.SetName("sphere");

    core::Model donquixoteplush = core::AssimpLoader::loadModel("models/donquixoteplush.obj");
    donquixoteplush.SetName("DonQuixotePlush");

    core::Model lightSphere = core::AssimpLoader::loadModel("models/BlenderSphere.obj");
    core::Mesh quad = core::Mesh::generateQuad();
    core::Model quadModel({quad});
    quadModel.SetName("quadmodel");

    quadModel.transform.Translate(glm::vec3(0,0,-2.5));
    quadModel.transform.Rotate(glm::vec3(0, 0, 180));
    quadModel.transform.Scale(glm::vec3(5, 5, 1));

    core::Material lit("lit");
    core::Material brick("brick");
    core::Material cmgato("cmgato");
    lit.CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
    lit.SetDiffuseTexture("textures/donplush.png");
    // lit.SetNormalTexture("textures/red_brick_nor_4k.png");

    brick.CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
    brick.SetBothTextures("textures/WhiteSquare.png", "textures/red_brick_nor_gl_4k.png");

    cmgato.CreateShaderProgram("shaders/modelVertex.vs", "shaders/fragment.fs");
    cmgato.SetDiffuseTexture("textures/CMGaTo_crop.png");

    donquixoteplush.SetMaterial(lit);
    suzanne.SetMaterial(lit);
    sphere.SetMaterial(brick);
    sphere.transform.Translate(glm::vec3(0, 4, 0));
    quadModel.SetMaterial(brick);

    std::vector<core::Model> models;
    models.push_back(quadModel);
    models.push_back(sphere);
    models.push_back(donquixoteplush);
    models.push_back(suzanne);


    materials.push_back(&lit);
    materials.push_back(&cmgato);
    materials.push_back(&brick);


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


    for (int i = 0; i < static_cast<int>(materials.size()); i++) {
        GLint objectLightAmountUniform = glGetUniformLocation(materials[i]->GetShaderProgram(), "lightsAmount");
        glUseProgram(materials[i]->GetShaderProgram());
        glUniform1i(objectLightAmountUniform, lights.size());
        glBindVertexArray(0);
    }

    GLint lightVpMatrixUniform = glGetUniformLocation(lightObjShaderProgram, "vpMatrix");
    GLint lightMMatrixUniform = glGetUniformLocation(lightObjShaderProgram, "mMatrix");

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
        ImGui::Text("Scene settings");
        if (ImGui::Button("Switch Draw Mode")) {
            if (drawMode == GL_TRIANGLES) {
                drawMode = GL_LINES;
            }
            else {
                drawMode = GL_TRIANGLES;
            }
        }
        ImGui::InputFloat("Speed", &cameraSpeed, 1);
        ImGui::SliderFloat("Ambient Intensity", &ambientIntensity, 0, 1);
        ImGui::InputInt("fbType", &fbType);
        ImGui::Text("Hierarchy");
        ImGui::BeginTabBar("Hierarchy");
        if (ImGui::BeginTabItem("Objects")) {
            for (int i = 0; i < static_cast<int>(models.size()); i++) {
                ImGui::PushID(i);
                CreateImGui(&models[i]);
                ImGui::PopID();
            }
            // CreateImGui(&sphere);
            // CreateImGui(&suzanne);
            // CreateImGui(&donquixoteplush);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Lights")) {
            for (int i = 0; i < static_cast<int>(lights.size()); i++) {
                CreateImGui(lights[i], i);

                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Materials")) {
            for (int i = 0; i < static_cast<int>(materials.size()); i++) {
                ImGui::PushID(i);
                CreateImGui(materials[i], window);
                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();

        ImGui::End();

        for (int i = 0; i < static_cast<int>(lights.size()); i++) {

            lit.SetLight(lights[i], i);

            brick.SetLight(lights[i], i);

            cmgato.SetLight(lights[i], i);

            glUseProgram(lightObjShaderProgram);
            GLint lightDebugColUniform = glGetUniformLocation(lightObjShaderProgram, "lightColor");
            lightSphere.transform.Translate(lights[i]->transform.position);
            lightSphere.transform.Scale(glm::vec3(lights[i]->GetIntensity() * 0.2f));
            glUniformMatrix4fv(lightVpMatrixUniform, 1, GL_FALSE, glm::value_ptr(camera.GetViewProjection()));
            glUniformMatrix4fv(lightMMatrixUniform, 1, GL_FALSE, glm::value_ptr(lightSphere.transform.getModelMatrix()));
            glUniform4fv(lightDebugColUniform, 1, &lights[i]->GetColor()[0]);
            float lightType = lights[i]->GetType();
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


        lit.SetCamUniforms(&camera);
        brick.SetCamUniforms(&camera);
        cmgato.SetCamUniforms(&camera);

        for (core::Model& model: models) {
            model.SetMaterialTextures();
            model.SetMaterialMatrixUniform();
            model.render(drawMode);
        }

        for (int i = 0; i < static_cast<int>(materials.size()); i++) {
            GLint lightAI0Uniform = glGetUniformLocation(materials[i]->GetShaderProgram(), "ambientIntensity");
            glUseProgram(materials[i]->GetShaderProgram());
            glUniform1f(lightAI0Uniform, ambientIntensity);
            glBindVertexArray(0);
        }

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
    
    glDeleteProgram(lightObjShaderProgram);
    // lit.DeleteShaderProgram();
    // brick.DeleteShaderProgram();
    // cmgato.DeleteShaderProgram();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    NFD_Quit();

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


