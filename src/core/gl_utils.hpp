#pragma once

#include <GL/glew.h>

GLuint compileShader(GLenum type, const char* source);
GLuint linkProgram(GLuint vertexShader, GLuint fragmentShader);
