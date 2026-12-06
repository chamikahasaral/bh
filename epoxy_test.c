#include <stdio.h>
#include <epoxy/gl.h>
#include <GLFW/glfw3.h>

int main(void)
{
    if (!glfwInit()) {
        puts("GLFW initialization failed");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(
        640, 480, "Epoxy Test", NULL, NULL
    );

    if (!window) {
        puts("OpenGL context creation failed");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);

    printf("OpenGL: %s\n", glGetString(GL_VERSION));
    printf("Renderer: %s\n", glGetString(GL_RENDERER));

    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);

    printf("Compute shader support: %s\n",
           shader ? "YES" : "NO");

    if (shader)
        glDeleteShader(shader);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}