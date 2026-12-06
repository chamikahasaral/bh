
#define GLFW_INCLUDE_NONE

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include <epoxy/gl.h>
#include <GLFW/glfw3.h>

#ifndef BH_SHADER_DIR
#define BH_SHADER_DIR "shaders"
#endif

#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720
#define PI 3.14159265358979323846f

/* -------------------------------------------------- */
/* Application state                                  */
/* -------------------------------------------------- */

static GLFWwindow *window;

static GLuint computeProgram;
static GLuint screenProgram;
static GLuint outputTexture;
static GLuint fullscreenVAO;

static int framebufferWidth;
static int framebufferHeight;

static int renderWidth;
static int renderHeight;

static const float qualityScales[] = {
    0.45f,
    0.60f,
    0.78f
};

static int qualityLevel = 0;

static float cameraYaw = 0.0f;
static float cameraPitch = 0.22f;
static float cameraDistance = 8.5f;

static float simulationTime = 0.0f;

static int showGrid = 0;
static int paused = 0;
static int autoOrbit = 1;

static int dragging = 0;
static double lastMouseX;
static double lastMouseY;

static double fpsTimer = 0.0;
static int fpsFrames = 0;
static float currentFPS = 0.0f;

/* -------------------------------------------------- */
/* Shader file loading                                */
/* -------------------------------------------------- */

static char *loadFile(const char *path)
{
    FILE *file = fopen(path, "rb");

    if (!file) {
        fprintf(stderr, "Cannot open shader: %s\n", path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long size = ftell(file);

    if (size < 0) {
        fclose(file);
        return NULL;
    }

    rewind(file);

    char *buffer = malloc((size_t)size + 1);

    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t readSize = fread(buffer, 1, (size_t)size, file);

    buffer[readSize] = '\0';

    fclose(file);

    return buffer;
}

/* -------------------------------------------------- */
/* Shader compilation                                 */
/* -------------------------------------------------- */

static GLuint compileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint success = GL_FALSE;

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        GLint length = 0;

        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

        char *log = calloc((size_t)length + 1, 1);

        if (log) {
            glGetShaderInfoLog(shader, length, NULL, log);
            fprintf(stderr, "\nSHADER COMPILATION ERROR:\n%s\n", log);
            free(log);
        }

        glDeleteShader(shader);

        return 0;
    }

    return shader;
}

static GLuint createComputeProgram(void)
{
    char path[1024];

    snprintf(
        path,
        sizeof(path),
        "%s/geodesic.comp",
        BH_SHADER_DIR
    );

    char *source = loadFile(path);

    if (!source)
        return 0;

    GLuint shader = compileShader(
        GL_COMPUTE_SHADER,
        source
    );

    free(source);

    if (!shader)
        return 0;

    GLuint program = glCreateProgram();

    glAttachShader(program, shader);
    glLinkProgram(program);

    glDeleteShader(shader);

    GLint success = GL_FALSE;

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char log[4096] = {0};

        glGetProgramInfoLog(
            program,
            sizeof(log),
            NULL,
            log
        );

        fprintf(stderr, "\nCOMPUTE PROGRAM LINK ERROR:\n%s\n", log);

        glDeleteProgram(program);

        return 0;
    }

    return program;
}

static GLuint createScreenProgram(void)
{
    char vertexPath[1024];
    char fragmentPath[1024];

    snprintf(
        vertexPath,
        sizeof(vertexPath),
        "%s/screen.vert",
        BH_SHADER_DIR
    );

    snprintf(
        fragmentPath,
        sizeof(fragmentPath),
        "%s/screen.frag",
        BH_SHADER_DIR
    );

    char *vertexSource = loadFile(vertexPath);
    char *fragmentSource = loadFile(fragmentPath);

    if (!vertexSource || !fragmentSource) {
        free(vertexSource);
        free(fragmentSource);
        return 0;
    }

    GLuint vertex = compileShader(
        GL_VERTEX_SHADER,
        vertexSource
    );

    GLuint fragment = compileShader(
        GL_FRAGMENT_SHADER,
        fragmentSource
    );

    free(vertexSource);
    free(fragmentSource);

    if (!vertex || !fragment) {
        if (vertex)
            glDeleteShader(vertex);

        if (fragment)
            glDeleteShader(fragment);

        return 0;
    }

    GLuint program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);

    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char log[4096] = {0};

        glGetProgramInfoLog(
            program,
            sizeof(log),
            NULL,
            log
        );

        fprintf(stderr, "\nSCREEN PROGRAM LINK ERROR:\n%s\n", log);

        glDeleteProgram(program);

        return 0;
    }

    return program;
}

/* -------------------------------------------------- */
/* GPU output texture                                 */
/* -------------------------------------------------- */

static void createOutputTexture(int width, int height)
{
    if (width < 1 || height < 1)
        return;

    if (!outputTexture)
        glGenTextures(1, &outputTexture);

    glBindTexture(GL_TEXTURE_2D, outputTexture);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA16F,
        width,
        height,
        0,
        GL_RGBA,
        GL_HALF_FLOAT,
        NULL
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    renderWidth = width;
    renderHeight = height;
}

/* -------------------------------------------------- */
/* Vector mathematics                                 */
/* -------------------------------------------------- */

static float dot3(const float a[3], const float b[3])
{
    return a[0] * b[0]
         + a[1] * b[1]
         + a[2] * b[2];
}

static void normalize3(float v[3])
{
    float length = sqrtf(dot3(v, v));

    if (length > 0.00001f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

static void cross3(
    const float a[3],
    const float b[3],
    float result[3]
)
{
    result[0] = a[1] * b[2] - a[2] * b[1];
    result[1] = a[2] * b[0] - a[0] * b[2];
    result[2] = a[0] * b[1] - a[1] * b[0];
}

/* -------------------------------------------------- */
/* Camera                                             */
/* -------------------------------------------------- */

static void getCamera(
    float position[3],
    float right[3],
    float up[3],
    float forward[3]
)
{
    float cp = cosf(cameraPitch);
    float sp = sinf(cameraPitch);

    float cy = cosf(cameraYaw);
    float sy = sinf(cameraYaw);

    position[0] = sy * cp * cameraDistance;
    position[1] = sp * cameraDistance;
    position[2] = cy * cp * cameraDistance;

    forward[0] = -position[0];
    forward[1] = -position[1];
    forward[2] = -position[2];

    normalize3(forward);

    const float worldUp[3] = {
        0.0f, 1.0f, 0.0f
    };

    cross3(forward, worldUp, right);
    normalize3(right);

    cross3(right, forward, up);
    normalize3(up);
}

/* -------------------------------------------------- */
/* Input callbacks                                    */
/* -------------------------------------------------- */

static void mouseButtonCallback(
    GLFWwindow *w,
    int button,
    int action,
    int mods
)
{
    (void)mods;

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        dragging = (action == GLFW_PRESS);

        if (dragging) {
            glfwGetCursorPos(
                w,
                &lastMouseX,
                &lastMouseY
            );
        }
    }
}

static void cursorCallback(
    GLFWwindow *w,
    double x,
    double y
)
{
    (void)w;

    if (!dragging)
        return;

    double dx = x - lastMouseX;
    double dy = y - lastMouseY;

    lastMouseX = x;
    lastMouseY = y;

    cameraYaw -= (float)dx * 0.006f;
    cameraPitch += (float)dy * 0.006f;

    if (cameraPitch > 1.35f)
        cameraPitch = 1.35f;

    if (cameraPitch < -1.35f)
        cameraPitch = -1.35f;
}

static void scrollCallback(
    GLFWwindow *w,
    double x,
    double y
)
{
    (void)w;
    (void)x;

    cameraDistance -= (float)y * 0.45f;

    if (cameraDistance < 3.0f)
        cameraDistance = 3.0f;

    if (cameraDistance > 20.0f)
        cameraDistance = 20.0f;
}

/* -------------------------------------------------- */
/* Keyboard input                                     */
/* -------------------------------------------------- */

static void processInput(void)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    static int gridWasPressed = 0;

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
        if (!gridWasPressed)
            showGrid = !showGrid;

        gridWasPressed = 1;
    } else {
        gridWasPressed = 0;
    }

    static int spaceWasPressed = 0;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!spaceWasPressed)
            paused = !paused;

        spaceWasPressed = 1;
    } else {
        spaceWasPressed = 0;
    }

    static int resetWasPressed = 0;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        if (!resetWasPressed) {
            cameraYaw = 0.0f;
            cameraPitch = 0.22f;
            cameraDistance = 8.5f;
        }

        resetWasPressed = 1;
    } else {
        resetWasPressed = 0;
    }

    static int orbitWasPressed = 0;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        if (!orbitWasPressed)
            autoOrbit = !autoOrbit;

        orbitWasPressed = 1;
    } else {
        orbitWasPressed = 0;
    }

    static int key1WasPressed = 0;
    static int key2WasPressed = 0;
    static int key3WasPressed = 0;

    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
        if (!key1WasPressed)
            qualityLevel = 0;

        key1WasPressed = 1;
    } else {
        key1WasPressed = 0;
    }

    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
        if (!key2WasPressed)
            qualityLevel = 1;

        key2WasPressed = 1;
    } else {
        key2WasPressed = 0;
    }

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) {
        if (!key3WasPressed)
            qualityLevel = 2;

        key3WasPressed = 1;
    } else {
        key3WasPressed = 0;
    }
}

/* -------------------------------------------------- */
/* GPU rendering                                      */
/* -------------------------------------------------- */

static void renderBlackHole(void)
{
    float cameraPos[3];
    float cameraRight[3];
    float cameraUp[3];
    float cameraForward[3];

    getCamera(
        cameraPos,
        cameraRight,
        cameraUp,
        cameraForward
    );

    glUseProgram(computeProgram);

    glUniform3fv(
        glGetUniformLocation(computeProgram, "uCameraPos"),
        1,
        cameraPos
    );

    glUniform3fv(
        glGetUniformLocation(computeProgram, "uCameraRight"),
        1,
        cameraRight
    );

    glUniform3fv(
        glGetUniformLocation(computeProgram, "uCameraUp"),
        1,
        cameraUp
    );

    glUniform3fv(
        glGetUniformLocation(computeProgram, "uCameraForward"),
        1,
        cameraForward
    );

    glUniform1f(
        glGetUniformLocation(computeProgram, "uAspectRatio"),
        (float)renderWidth / (float)renderHeight
    );

    glUniform1f(
        glGetUniformLocation(computeProgram, "uTanHalfFov"),
        tanf(45.0f * PI / 360.0f)
    );

    glUniform1f(
        glGetUniformLocation(computeProgram, "uTime"),
        simulationTime
    );

    glUniform1i(
        glGetUniformLocation(computeProgram, "uShowGrid"),
        showGrid
    );

    glBindImageTexture(
        0,
        outputTexture,
        0,
        GL_FALSE,
        0,
        GL_WRITE_ONLY,
        GL_RGBA16F
    );

    glDispatchCompute(
        (GLuint)(renderWidth + 7) / 8,
        (GLuint)(renderHeight + 7) / 8,
        1
    );

    glMemoryBarrier(
        GL_SHADER_IMAGE_ACCESS_BARRIER_BIT |
        GL_TEXTURE_FETCH_BARRIER_BIT
    );
}

/* -------------------------------------------------- */
/* Fullscreen display                                 */
/* -------------------------------------------------- */

static void displayTexture(void)
{
    glViewport(
        0,
        0,
        framebufferWidth,
        framebufferHeight
    );

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(screenProgram);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, outputTexture);

    glUniform1i(
        glGetUniformLocation(screenProgram, "screenTexture"),
        0
    );

    glBindVertexArray(fullscreenVAO);

    glDrawArrays(GL_TRIANGLES, 0, 3);
}

/* -------------------------------------------------- */
/* FPS and window title                               */
/* -------------------------------------------------- */

static void updateWindowTitle(void)
{
    double now = glfwGetTime();

    fpsFrames++;

    if (now - fpsTimer >= 1.0) {
        currentFPS = (float)fpsFrames / (float)(now - fpsTimer);

        fpsFrames = 0;
        fpsTimer = now;

        const char *qualityNames[] = {
            "LOW",
            "MEDIUM",
            "HIGH"
        };

        char title[256];

        snprintf(
            title,
            sizeof(title),
            "Black Hole Simulator | GPU | %.1f FPS | %s | %s",
            currentFPS,
            qualityNames[qualityLevel],
            paused ? "PAUSED" : "RUNNING"
        );

        glfwSetWindowTitle(window, title);
    }
}

/* -------------------------------------------------- */
/* Cleanup                                            */
/* -------------------------------------------------- */

static void cleanup(void)
{
    if (outputTexture)
        glDeleteTextures(1, &outputTexture);

    if (computeProgram)
        glDeleteProgram(computeProgram);

    if (screenProgram)
        glDeleteProgram(screenProgram);

    if (fullscreenVAO)
        glDeleteVertexArrays(1, &fullscreenVAO);

    if (window)
        glfwDestroyWindow(window);

    glfwTerminate();
}

/* -------------------------------------------------- */
/* Main                                               */
/* -------------------------------------------------- */

int main(void)
{
    glfwSetErrorCallback(NULL);

    if (!glfwInit()) {
        fprintf(stderr, "GLFW initialization failed.\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    glfwWindowHint(GLFW_SAMPLES, 0);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    window = glfwCreateWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        "Black Hole Simulator | GPU",
        NULL,
        NULL
    );

    if (!window) {
        fprintf(stderr, "Could not create OpenGL window.\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    glfwSwapInterval(1);

    printf("\n");
    printf("========================================\n");
    printf("       BLACK HOLE GPU SIMULATOR\n");
    printf("========================================\n");

    printf("OpenGL : %s\n", glGetString(GL_VERSION));
    printf("GPU    : %s\n", glGetString(GL_RENDERER));
    printf("GLSL   : %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));

    if (!epoxy_has_gl_extension("GL_ARB_compute_shader") &&
        epoxy_gl_version() < 43) {
        fprintf(stderr, "OpenGL compute shaders are unavailable.\n");
        cleanup();
        return 1;
    }

    printf("\nInitializing compute shaders...\n");

    computeProgram = createComputeProgram();
    screenProgram = createScreenProgram();

    if (!computeProgram || !screenProgram) {
        fprintf(stderr, "Shader initialization failed.\n");
        cleanup();
        return 1;
    }

    glGenVertexArrays(1, &fullscreenVAO);

    glfwSetMouseButtonCallback(
        window,
        mouseButtonCallback
    );

    glfwSetCursorPosCallback(
        window,
        cursorCallback
    );

    glfwSetScrollCallback(
        window,
        scrollCallback
    );

    glfwGetFramebufferSize(
        window,
        &framebufferWidth,
        &framebufferHeight
    );

    createOutputTexture(
        (int)(framebufferWidth * qualityScales[qualityLevel]),
        (int)(framebufferHeight * qualityScales[qualityLevel])
    );

    printf("\nGPU renderer initialized successfully.\n");
    printf("Resolution: %d x %d\n", renderWidth, renderHeight);

    printf("\nCONTROLS\n");
    printf("----------------------------------------\n");
    printf("Mouse drag  : Rotate camera\n");
    printf("Scroll      : Zoom\n");
    printf("A           : Toggle automatic orbit\n");
    printf("G           : Toggle grid\n");
    printf("SPACE       : Pause / resume\n");
    printf("R           : Reset camera\n");
    printf("1           : Low quality\n");
    printf("2           : Medium quality\n");
    printf("3           : High quality\n");
    printf("ESC         : Exit\n");
    printf("----------------------------------------\n\n");

    double previousTime = glfwGetTime();
    fpsTimer = previousTime;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        processInput();

        double currentTime = glfwGetTime();

        float deltaTime = (float)(currentTime - previousTime);

        previousTime = currentTime;

        if (deltaTime > 0.1f)
            deltaTime = 0.1f;

        if (!paused) {
            simulationTime += deltaTime;

            if (autoOrbit && !dragging)
                cameraYaw += deltaTime * 0.075f;
        }

        glfwGetFramebufferSize(
            window,
            &framebufferWidth,
            &framebufferHeight
        );

        if (framebufferWidth <= 0 || framebufferHeight <= 0) {
            glfwWaitEvents();
            continue;
        }

        int targetWidth = (int)(
            framebufferWidth * qualityScales[qualityLevel]
        );

        int targetHeight = (int)(
            framebufferHeight * qualityScales[qualityLevel]
        );

        if (targetWidth != renderWidth ||
            targetHeight != renderHeight) {
            createOutputTexture(targetWidth, targetHeight);
        }

        renderBlackHole();

        displayTexture();

        updateWindowTitle();

        glfwSwapBuffers(window);
    }

    cleanup();

    return 0;
}
