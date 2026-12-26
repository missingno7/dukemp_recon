// The functions and constants of OpenGL 3.3, OpenGL ES 3.0 and OpenGL ES 2.0 that render.cpp uses: PORT_GL_FUNCTIONS are in all three, PORT_GL_FUNCTIONS_3 only
// in the first two. Written for the port, so that the renderer needs no header of the system beside those of the game.
#ifndef PORT_GL_API_H
#define PORT_GL_API_H
#include <stddef.h>

typedef unsigned int GLuint;
typedef int GLint;

enum {
	GL_POINTS = 0, GL_LINES = 1, GL_LINE_STRIP = 3, GL_TRIANGLES = 4, GL_TRIANGLE_STRIP = 5, GL_TRIANGLE_FAN = 6,
	GL_ZERO = 0, GL_ONE = 1, GL_SRC_COLOR = 0x300, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA,
	GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR,
	GL_NEVER = 0x200, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL, GL_GEQUAL, GL_ALWAYS,
	GL_FRONT = 0x404, GL_BACK = 0x405, GL_CW = 0x900,
	GL_CULL_FACE = 0xb44, GL_DEPTH_TEST = 0xb71, GL_BLEND = 0xbe2, GL_POLYGON_OFFSET_FILL = 0x8037,
	GL_UNPACK_ALIGNMENT = 0xcf5, GL_PACK_ALIGNMENT = 0xd05, GL_MAX_TEXTURE_SIZE = 0xd33,
	GL_TEXTURE_2D = 0xde1, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_SHORT = 0x1403, GL_FLOAT = 0x1406, GL_RGBA = 0x1908, GL_RGBA8 = 0x8058,
	GL_VENDOR = 0x1f00, GL_RENDERER, GL_VERSION, GL_EXTENSIONS, GL_NUM_EXTENSIONS = 0x821d,
	GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_NEAREST_MIPMAP_NEAREST = 0x2700, GL_LINEAR_MIPMAP_NEAREST, GL_NEAREST_MIPMAP_LINEAR, GL_LINEAR_MIPMAP_LINEAR,
	GL_TEXTURE_MAX_ANISOTROPY = 0x84fe, GL_MAX_TEXTURE_MAX_ANISOTROPY, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_REPEAT = 0x2901, GL_CLAMP_TO_EDGE = 0x812f,
	GL_TEXTURE0 = 0x84c0, GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER = 0x8893, GL_STREAM_DRAW = 0x88e0,
	GL_MAP_WRITE_BIT = 2, GL_MAP_INVALIDATE_RANGE_BIT = 4, GL_MAP_UNSYNCHRONIZED_BIT = 0x20,
	GL_FRAGMENT_SHADER = 0x8b30, GL_VERTEX_SHADER = 0x8b31, GL_COMPILE_STATUS = 0x8b81, GL_LINK_STATUS = 0x8b82,
	GL_FRAMEBUFFER = 0x8d40, GL_READ_FRAMEBUFFER = 0x8ca8, GL_DRAW_FRAMEBUFFER = 0x8ca9, GL_RENDERBUFFER = 0x8d41, GL_COLOR_ATTACHMENT0 = 0x8ce0, GL_DEPTH_STENCIL_ATTACHMENT = 0x821a, GL_DEPTH24_STENCIL8 = 0x88f0,
	GL_DEPTH_ATTACHMENT = 0x8d00, GL_DEPTH_COMPONENT16 = 0x81a5, GL_DEPTH_COMPONENT24 = 0x81a6,
	GL_FRAMEBUFFER_COMPLETE = 0x8cd5, GL_DEPTH_BITS = 0xd56, GL_STENCIL_BITS = 0xd57,
	GL_DEPTH_BUFFER_BIT = 0x100, GL_STENCIL_BUFFER_BIT = 0x400, GL_COLOR_BUFFER_BIT = 0x4000,
};

#define PORT_GL_FUNCTIONS(F) \
	F(void, ActiveTexture, (GLuint)) F(void, AttachShader, (GLuint, GLuint)) F(void, BindAttribLocation, (GLuint, GLuint, const char *)) \
	F(void, BindBuffer, (GLuint, GLuint)) F(void, BindFramebuffer, (GLuint, GLuint)) F(void, BindRenderbuffer, (GLuint, GLuint)) \
	F(void, BindTexture, (GLuint, GLuint)) F(void, BlendFunc, (GLuint, GLuint)) \
	F(void, BufferData, (GLuint, ptrdiff_t, const void *, GLuint)) F(GLuint, CheckFramebufferStatus, (GLuint)) F(void, Clear, (GLuint)) \
	F(void, ClearColor, (float, float, float, float)) F(void, CompileShader, (GLuint)) F(GLuint, CreateProgram, ()) F(GLuint, CreateShader, (GLuint)) \
	F(void, CullFace, (GLuint)) F(void, DeleteFramebuffers, (GLint, const GLuint *)) F(void, DeleteRenderbuffers, (GLint, const GLuint *)) \
	F(void, DeleteShader, (GLuint)) F(void, DeleteTextures, (GLint, const GLuint *)) F(void, DepthFunc, (GLuint)) F(void, DepthMask, (unsigned char)) \
	F(void, DepthRangef, (float, float)) F(void, Disable, (GLuint)) F(void, DisableVertexAttribArray, (GLuint)) F(void, DrawArrays, (GLuint, GLint, GLint)) \
	F(void, DrawElements, (GLuint, GLint, GLuint, const void *)) F(void, Enable, (GLuint)) F(void, EnableVertexAttribArray, (GLuint)) \
	F(void, FramebufferRenderbuffer, (GLuint, GLuint, GLuint, GLuint)) F(void, FramebufferTexture2D, (GLuint, GLuint, GLuint, GLuint, GLint)) \
	F(void, FrontFace, (GLuint)) F(void, GenBuffers, (GLint, GLuint *)) F(void, GenFramebuffers, (GLint, GLuint *)) F(void, GenRenderbuffers, (GLint, GLuint *)) \
	F(void, GenTextures, (GLint, GLuint *)) F(void, GenerateMipmap, (GLuint)) F(GLuint, GetError, ()) \
	F(void, GetIntegerv, (GLuint, GLint *)) F(void, GetProgramInfoLog, (GLuint, GLint, GLint *, char *)) F(void, GetProgramiv, (GLuint, GLuint, GLint *)) \
	F(void, GetShaderInfoLog, (GLuint, GLint, GLint *, char *)) F(void, GetShaderiv, (GLuint, GLuint, GLint *)) F(const unsigned char *, GetString, (GLuint)) \
	F(GLint, GetUniformLocation, (GLuint, const char *)) F(void, LinkProgram, (GLuint)) \
	F(void, PixelStorei, (GLuint, GLint)) F(void, PolygonOffset, (float, float)) \
	F(void, ReadPixels, (GLint, GLint, GLint, GLint, GLuint, GLuint, void *)) F(void, RenderbufferStorage, (GLuint, GLuint, GLint, GLint)) \
	F(void, ShaderSource, (GLuint, GLint, const char *const *, const GLint *)) \
	F(void, TexImage2D, (GLuint, GLint, GLint, GLint, GLint, GLint, GLuint, GLuint, const void *)) F(void, TexParameteri, (GLuint, GLuint, GLint)) \
	F(void, TexSubImage2D, (GLuint, GLint, GLint, GLint, GLint, GLint, GLuint, GLuint, const void *)) F(void, Uniform1f, (GLint, float)) \
	F(void, Uniform1i, (GLint, GLint)) F(void, Uniform4f, (GLint, float, float, float, float)) F(void, Uniform4fv, (GLint, GLint, const float *)) F(void, UniformMatrix4fv, (GLint, GLint, unsigned char, const float *)) \
	F(void, UseProgram, (GLuint)) F(void, VertexAttrib4f, (GLuint, float, float, float, float)) \
	F(void, VertexAttribPointer, (GLuint, GLint, GLuint, unsigned char, GLint, const void *)) F(void, Viewport, (GLint, GLint, GLint, GLint))

#define PORT_GL_FUNCTIONS_3(F) \
	F(void, BindVertexArray, (GLuint)) F(void, BlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLuint, GLuint)) \
	F(void, GenVertexArrays, (GLint, GLuint *)) F(const unsigned char *, GetStringi, (GLuint, GLuint)) \
	F(void, DrawRangeElements, (GLuint, GLuint, GLuint, GLint, GLuint, const void *)) F(void *, MapBufferRange, (GLuint, ptrdiff_t, ptrdiff_t, GLuint)) F(unsigned char, UnmapBuffer, (GLuint))

#ifdef _WIN32  // APIENTRY: with 32 bits the function takes its arguments off the stack
#define PORT_GL_CALL __stdcall
#else
#define PORT_GL_CALL
#endif

struct port_gl_t {
#define PORT_GL_MEMBER(result, name, args) result (PORT_GL_CALL *name) args;
	PORT_GL_FUNCTIONS(PORT_GL_MEMBER)
	PORT_GL_FUNCTIONS_3(PORT_GL_MEMBER)  // 0 with OpenGL ES 2.0
#undef PORT_GL_MEMBER
};

#endif
