#include <stdint.h>

extern "C" {
#ifdef _WIN32
__declspec(dllexport)
#else
__attribute__((visibility("default")))
#endif
int32_t GameAI_GetVersion(void) {
    return 100; // v0.1.0
}
}
