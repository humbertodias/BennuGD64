#pragma once
// Mode flags belong to the interpreter, never to the compiler.
#ifdef BGD_IDE_DEBUGGER
extern int bgdi_debugging;
void editor_native_move(void);
void editor_color_output(void);
int editor_frame_skip(int);
const char *editor_resource(const char *name);
#define BGD_TRACE(call) do { if (bgdi_debugging) { call; } } while (0)
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
// --listen (core/debugger/listen.h): attach and detach over TCP.
#define BGD_DEBUG_LISTEN
int editor_detach(void);
int editor_detached(void);
int editor_accept(void);
#endif
#else
#define BGD_TRACE(call) ((void)0)
#endif
#ifdef BGD_EMBEDDED_PLAYER
extern int bgdi_embedded;
int bgdi_attach_player(void);
#endif
