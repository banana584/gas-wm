#include "../../../include/rendering/gl/drawing.h"

void gas_gl_draw(size_t start, size_t count) {
    glDrawArrays(GL_TRIANGLES, start, count);
}

void gas_gl_draw_indexed(size_t count, size_t offset) {
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, (void*)offset);
}
