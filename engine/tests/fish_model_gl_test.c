/*
 * Exercise the production herring renderer inside a real compatibility
 * OpenGL context. A local low-poly sphere helper supplies the model's eyes,
 * keeping this target focused on the production fish renderer.
 */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/fish_model.h"

#define FISH_TEST_PI 3.14159265358979323846
#define PREVIEW_WIDTH 640
#define PREVIEW_HEIGHT 480

void draw_sphere(int divisions)
{
    int stacks = divisions * 2;
    int slices = divisions * 4;
    int stack, slice;

    if (stacks < 4) stacks = 4;
    if (slices < 8) slices = 8;

    for (stack = 0; stack < stacks; ++stack) {
        double phi0 = -0.5 * FISH_TEST_PI + FISH_TEST_PI *
                      (double)stack / (double)stacks;
        double phi1 = -0.5 * FISH_TEST_PI + FISH_TEST_PI *
                      (double)(stack + 1) / (double)stacks;
        glBegin(GL_TRIANGLE_STRIP);
        for (slice = 0; slice <= slices; ++slice) {
            double theta = 2.0 * FISH_TEST_PI *
                           (double)slice / (double)slices;
            double x = cos(phi0) * cos(theta);
            double y = cos(phi0) * sin(theta);
            double z = sin(phi0);
            glNormal3d(x, y, z);
            glVertex3d(x, y, z);

            x = cos(phi1) * cos(theta);
            y = cos(phi1) * sin(theta);
            z = sin(phi1);
            glNormal3d(x, y, z);
            glVertex3d(x, y, z);
        }
        glEnd();
    }
}

static int write_ppm(const char *path, const GLubyte *rgba,
                     int width, int height)
{
    FILE *file = fopen(path, "wb");
    int y, x;
    if (!file) {
        fprintf(stderr, "Cannot write preview %s\n", path);
        return 0;
    }
    if (fprintf(file, "P6\n%d %d\n255\n", width, height) < 0) {
        fclose(file);
        return 0;
    }
    /* OpenGL returns rows bottom-up; PPM image rows are written top-down. */
    for (y = height - 1; y >= 0; --y) {
        for (x = 0; x < width; ++x) {
            const GLubyte *pixel = rgba +
                ((size_t)y * (size_t)width + (size_t)x) * 4U;
            if (fwrite(pixel, 1, 3, file) != 3) {
                fclose(file);
                return 0;
            }
        }
    }
    return fclose(file) == 0;
}

static int is_software_mesa(const char *renderer)
{
    return renderer && (strstr(renderer, "llvmpipe") != NULL ||
                        strstr(renderer, "softpipe") != NULL ||
                        strstr(renderer, "swr") != NULL);
}

static int close_enough(GLfloat actual, GLfloat expected)
{
    return fabs((double)actual - (double)expected) < 0.0001;
}

int main(int argc, char **argv)
{
    const char *preview_path = argc > 1 ? argv[1] : "fish-model-preview.ppm";
    const GLfloat clear_color[4] = {0.025f, 0.045f, 0.075f, 1.0f};
    const GLfloat initial_color[4] = {0.20f, 0.40f, 0.60f, 1.0f};
    const GLfloat initial_specular[4] = {0.12f, 0.18f, 0.23f, 1.0f};
    const GLfloat global_ambient[4] = {0.22f, 0.25f, 0.30f, 1.0f};
    const GLfloat light_ambient[4] = {0.16f, 0.18f, 0.22f, 1.0f};
    const GLfloat light_diffuse[4] = {1.0f, 0.98f, 0.91f, 1.0f};
    const GLfloat light_position[4] = {-0.4f, 0.8f, 1.7f, 0.0f};
    const GLubyte white_texel[4] = {255, 255, 255, 255};
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    GLubyte *pixels = NULL;
    GLuint texture = 0;
    GLint attrib_depth = -1, modelview_depth = -1, projection_depth = -1;
    GLint texture_binding = 0, color_material_face = 0, color_material_mode = 0;
    GLfloat current_color[4], line_width = 0.0f, specular[4];
    GLsizei changed_pixels = 0;
    GLenum error;
    const char *renderer, *version;
    int result = 1, x, y;

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        goto cleanup;
    }
    if (SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 0) != 0 ||
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24) != 0) {
        fprintf(stderr, "SDL_GL_SetAttribute failed: %s\n", SDL_GetError());
        goto cleanup;
    }
    window = SDL_CreateWindow("Tux Racer herring GL integration test",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              PREVIEW_WIDTH, PREVIEW_HEIGHT,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        goto cleanup;
    }
    context = SDL_GL_CreateContext(window);
    if (!context) {
        fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        goto cleanup;
    }
    if (SDL_GL_MakeCurrent(window, context) != 0) {
        fprintf(stderr, "SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
        goto cleanup;
    }

    renderer = (const char *)glGetString(GL_RENDERER);
    version = (const char *)glGetString(GL_VERSION);
    printf("OpenGL renderer: %s\nOpenGL version: %s\n",
           renderer ? renderer : "(unknown)", version ? version : "(unknown)");
    if (!is_software_mesa(renderer)) {
        fprintf(stderr, "Expected Mesa llvmpipe/softpipe; got: %s\n",
                renderer ? renderer : "(null)");
        goto cleanup;
    }

    glViewport(0, 0, PREVIEW_WIDTH, PREVIEW_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.34, 0.34, -0.255, 0.255, 1.0, 10.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glEnable(GL_LIGHT0);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, white_texel);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_ALWAYS, 0.0f);
    glEnable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, initial_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 9.0f);
    glLineWidth(2.0f);
    glColor4fv(initial_color);
    glClearColor(clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, "OpenGL setup failed with error 0x%04x\n", error);
        goto cleanup;
    }

    /* 3.8 seconds gives a near side-on view with the procedural mouth open. */
    glTranslatef(0.0f, -0.52f, -3.3f);
    draw_herring_model(1.55, 1.00, 3.8, 0U);
    glFinish();

    pixels = (GLubyte *)malloc((size_t)PREVIEW_WIDTH *
                               (size_t)PREVIEW_HEIGHT * 4U);
    if (!pixels) {
        fprintf(stderr, "Could not allocate the OpenGL readback buffer\n");
        goto cleanup;
    }
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, PREVIEW_WIDTH, PREVIEW_HEIGHT,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    error = glGetError();
    if (!write_ppm(preview_path, pixels, PREVIEW_WIDTH, PREVIEW_HEIGHT)) {
        fprintf(stderr, "Failed to save OpenGL preview to %s\n", preview_path);
        goto cleanup;
    }

    for (y = 0; y < PREVIEW_HEIGHT; ++y) {
        for (x = 0; x < PREVIEW_WIDTH; ++x) {
            const GLubyte *pixel = pixels +
                ((size_t)y * (size_t)PREVIEW_WIDTH + (size_t)x) * 4U;
            int difference = abs((int)pixel[0] - (int)(clear_color[0] * 255.0f + 0.5f)) +
                             abs((int)pixel[1] - (int)(clear_color[1] * 255.0f + 0.5f)) +
                             abs((int)pixel[2] - (int)(clear_color[2] * 255.0f + 0.5f));
            if (difference > 15) ++changed_pixels;
        }
    }

    glGetIntegerv(GL_ATTRIB_STACK_DEPTH, &attrib_depth);
    glGetIntegerv(GL_MODELVIEW_STACK_DEPTH, &modelview_depth);
    glGetIntegerv(GL_PROJECTION_STACK_DEPTH, &projection_depth);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture_binding);
    glGetIntegerv(GL_COLOR_MATERIAL_FACE, &color_material_face);
    glGetIntegerv(GL_COLOR_MATERIAL_PARAMETER, &color_material_mode);
    glGetFloatv(GL_CURRENT_COLOR, current_color);
    glGetFloatv(GL_LINE_WIDTH, &line_width);
    glGetMaterialfv(GL_FRONT, GL_SPECULAR, specular);
    if (error == GL_NO_ERROR) error = glGetError();

    if (error != GL_NO_ERROR) {
        fprintf(stderr, "Fish renderer/readback raised OpenGL error 0x%04x\n", error);
        goto cleanup;
    }
    if (changed_pixels < 1000 || changed_pixels >
        (GLsizei)(PREVIEW_WIDTH * PREVIEW_HEIGHT * 3 / 4)) {
        fprintf(stderr, "Unexpected rendered coverage: %d pixels\n", changed_pixels);
        goto cleanup;
    }
    if (attrib_depth != 0 || modelview_depth != 1 || projection_depth != 1) {
        fprintf(stderr, "Unbalanced GL stacks: attrib=%d modelview=%d projection=%d\n",
                attrib_depth, modelview_depth, projection_depth);
        goto cleanup;
    }
    if (glIsEnabled(GL_LIGHTING) || glIsEnabled(GL_COLOR_MATERIAL) ||
        !glIsEnabled(GL_TEXTURE_2D) || !glIsEnabled(GL_BLEND) ||
        !glIsEnabled(GL_ALPHA_TEST) || !glIsEnabled(GL_CULL_FACE) ||
        texture_binding != (GLint)texture || color_material_face != GL_FRONT ||
        color_material_mode != GL_AMBIENT || !close_enough(line_width, 2.0f) ||
        !close_enough(current_color[0], initial_color[0]) ||
        !close_enough(current_color[1], initial_color[1]) ||
        !close_enough(current_color[2], initial_color[2]) ||
        !close_enough(current_color[3], initial_color[3]) ||
        !close_enough(specular[0], initial_specular[0]) ||
        !close_enough(specular[1], initial_specular[1]) ||
        !close_enough(specular[2], initial_specular[2]) ||
        !close_enough(specular[3], initial_specular[3])) {
        fprintf(stderr, "Fish renderer did not restore the OpenGL state\n");
        goto cleanup;
    }

    printf("Fish rendered: %d non-background pixels; preview: %s\n",
           changed_pixels, preview_path);
    result = 0;

cleanup:
    free(pixels);
    if (texture && context) glDeleteTextures(1, &texture);
    if (context) SDL_GL_DeleteContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
