// raylib 5.5 can draw a sprite as a white box. rlSetTexture() flushes a full vertex buffer and then restores the mode of
// the last shape. After a triangle the next rlBegin() sees a change of mode and falls back to the plain white texture.
// Here the buffer is emptied before that can happen. The linker sends every call through this file, see CMakeLists.txt.
#include <rlgl.h>
extern "C" {
void __real_rlSetTexture(unsigned int id);
void __wrap_rlSetTexture(unsigned int id) {
    // The call itself adds at most four vertices. A second flush also clears the mode that the first one restores.
    if (id && rlCheckRenderBatchLimit(8)) rlDrawRenderBatchActive();
    __real_rlSetTexture(id);
}
}
