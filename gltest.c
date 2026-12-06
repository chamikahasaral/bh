#include <stdio.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

int main(void) {
    if (!glfwInit()) {
        puts("GLFW INIT FAILED");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow *window = glfwCreateWindow(
        640, 480, "GL Test", NULL, NULL
    );

    if (!window) {
        puts("OPENGL CONTEXT FAILED");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    printf("GLFW context created.\n");
    printf("OpenGL: %s\n", glGetString(GL_VERSION));

    glewExperimental = GL_TRUE;

    GLenum result = glewInit();

    printf("GLEW result: %u\n", result);
    printf("GLEW message: %s\n", glewGetErrorString(result));

    printf("GPU: %s\n", glGetString(GL_RENDERER));

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
