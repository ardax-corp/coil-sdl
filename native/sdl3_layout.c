// `make layout-check`: the struct offsets and constants src/sdl3 hard-codes,
// checked against the installed SDL3 headers at compile time. Nothing runs.
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <stddef.h>

#define AT(T, f, n) _Static_assert(offsetof(T, f) == (n), #T "." #f " is not at " #n)
#define IS(c, v) _Static_assert((c) == (v), #c " is not " #v)

_Static_assert(sizeof(SDL_Event) == 128, "SDL_Event is 128 bytes");
_Static_assert(sizeof(SDL_DisplayMode) == 40, "SDL_DisplayMode is 40 bytes");
_Static_assert(sizeof(SDL_AudioSpec) == 12, "SDL_AudioSpec is 12 bytes");
_Static_assert(sizeof(SDL_Rect) == 16, "SDL_Rect is 16 bytes");
_Static_assert(sizeof(void *) == 8, "64-bit pointers");

AT(SDL_CommonEvent, timestamp, 8);
AT(SDL_WindowEvent, windowID, 16); AT(SDL_WindowEvent, data1, 20); AT(SDL_WindowEvent, data2, 24);
AT(SDL_DisplayEvent, displayID, 16); AT(SDL_DisplayEvent, data1, 20);
AT(SDL_KeyboardEvent, windowID, 16); AT(SDL_KeyboardEvent, scancode, 24); AT(SDL_KeyboardEvent, key, 28);
AT(SDL_KeyboardEvent, mod, 32); AT(SDL_KeyboardEvent, down, 36); AT(SDL_KeyboardEvent, repeat, 37);
AT(SDL_TextInputEvent, windowID, 16); AT(SDL_TextInputEvent, text, 24);
AT(SDL_TextEditingEvent, text, 24); AT(SDL_TextEditingEvent, start, 32); AT(SDL_TextEditingEvent, length, 36);
AT(SDL_MouseMotionEvent, which, 20); AT(SDL_MouseMotionEvent, x, 28); AT(SDL_MouseMotionEvent, y, 32);
AT(SDL_MouseMotionEvent, xrel, 36); AT(SDL_MouseMotionEvent, yrel, 40);
AT(SDL_MouseButtonEvent, which, 20); AT(SDL_MouseButtonEvent, button, 24); AT(SDL_MouseButtonEvent, down, 25);
AT(SDL_MouseButtonEvent, clicks, 26); AT(SDL_MouseButtonEvent, x, 28); AT(SDL_MouseButtonEvent, y, 32);
AT(SDL_MouseWheelEvent, which, 20); AT(SDL_MouseWheelEvent, x, 24); AT(SDL_MouseWheelEvent, y, 28);
AT(SDL_MouseWheelEvent, direction, 32); AT(SDL_MouseWheelEvent, mouse_x, 36); AT(SDL_MouseWheelEvent, mouse_y, 40);
AT(SDL_MouseWheelEvent, integer_x, 44); AT(SDL_MouseWheelEvent, integer_y, 48);
AT(SDL_GamepadDeviceEvent, which, 16);
AT(SDL_GamepadAxisEvent, which, 16); AT(SDL_GamepadAxisEvent, axis, 20); AT(SDL_GamepadAxisEvent, value, 24);
AT(SDL_GamepadButtonEvent, which, 16); AT(SDL_GamepadButtonEvent, button, 20); AT(SDL_GamepadButtonEvent, down, 21);
AT(SDL_DropEvent, windowID, 16); AT(SDL_DropEvent, data, 40);
AT(SDL_UserEvent, windowID, 16); AT(SDL_UserEvent, code, 20); AT(SDL_UserEvent, data1, 24); AT(SDL_UserEvent, data2, 32);
AT(SDL_DisplayMode, format, 4); AT(SDL_DisplayMode, w, 8); AT(SDL_DisplayMode, h, 12);
AT(SDL_DisplayMode, pixel_density, 16); AT(SDL_DisplayMode, refresh_rate, 20);
AT(SDL_AudioSpec, channels, 4); AT(SDL_AudioSpec, freq, 8);

IS(SDL_INIT_AUDIO, 0x10); IS(SDL_INIT_VIDEO, 0x20); IS(SDL_INIT_JOYSTICK, 0x200); IS(SDL_INIT_HAPTIC, 0x1000);
IS(SDL_INIT_GAMEPAD, 0x2000); IS(SDL_INIT_EVENTS, 0x4000); IS(SDL_INIT_SENSOR, 0x8000);
IS(SDL_WINDOW_FULLSCREEN, 0x1); IS(SDL_WINDOW_OPENGL, 0x2); IS(SDL_WINDOW_HIDDEN, 0x8); IS(SDL_WINDOW_BORDERLESS, 0x10);
IS(SDL_WINDOW_RESIZABLE, 0x20); IS(SDL_WINDOW_MINIMIZED, 0x40); IS(SDL_WINDOW_MAXIMIZED, 0x80);
IS(SDL_WINDOW_MOUSE_GRABBED, 0x100); IS(SDL_WINDOW_INPUT_FOCUS, 0x200); IS(SDL_WINDOW_MOUSE_FOCUS, 0x400);
IS(SDL_WINDOW_HIGH_PIXEL_DENSITY, 0x2000); IS(SDL_WINDOW_MOUSE_CAPTURE, 0x4000);
IS(SDL_WINDOW_MOUSE_RELATIVE_MODE, 0x8000); IS(SDL_WINDOW_ALWAYS_ON_TOP, 0x10000);
IS(SDL_WINDOW_VULKAN, 0x10000000); IS(SDL_WINDOW_METAL, 0x20000000);
IS(SDL_WINDOWPOS_CENTERED, 0x2fff0000); IS(SDL_WINDOWPOS_UNDEFINED, 0x1fff0000);
IS(SDL_EVENT_QUIT, 0x100); IS(SDL_EVENT_TERMINATING, 0x101);
IS(SDL_EVENT_DISPLAY_FIRST, 0x151); _Static_assert(SDL_EVENT_DISPLAY_LAST <= 0x15f && SDL_EVENT_WINDOW_LAST <= 0x2ff, "event ranges");
IS(SDL_EVENT_DISPLAY_ADDED, 0x152); IS(SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED, 0x156);
IS(SDL_EVENT_WINDOW_FIRST, 0x202); IS(SDL_EVENT_WINDOW_RESIZED, 0x206); IS(SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED, 0x207);
IS(SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0x210); IS(SDL_EVENT_WINDOW_DISPLAY_CHANGED, 0x213);
IS(SDL_EVENT_WINDOW_ENTER_FULLSCREEN, 0x217); IS(SDL_EVENT_WINDOW_DESTROYED, 0x219);
IS(SDL_EVENT_KEY_DOWN, 0x300); IS(SDL_EVENT_KEY_UP, 0x301); IS(SDL_EVENT_TEXT_EDITING, 0x302); IS(SDL_EVENT_TEXT_INPUT, 0x303);
IS(SDL_EVENT_MOUSE_MOTION, 0x400); IS(SDL_EVENT_MOUSE_BUTTON_DOWN, 0x401); IS(SDL_EVENT_MOUSE_BUTTON_UP, 0x402);
IS(SDL_EVENT_MOUSE_WHEEL, 0x403);
IS(SDL_EVENT_GAMEPAD_AXIS_MOTION, 0x650); IS(SDL_EVENT_GAMEPAD_BUTTON_DOWN, 0x651); IS(SDL_EVENT_GAMEPAD_BUTTON_UP, 0x652);
IS(SDL_EVENT_GAMEPAD_ADDED, 0x653); IS(SDL_EVENT_GAMEPAD_REMOVED, 0x654); IS(SDL_EVENT_GAMEPAD_REMAPPED, 0x655);
IS(SDL_EVENT_DROP_FILE, 0x1000); IS(SDL_EVENT_DROP_TEXT, 0x1001); IS(SDL_EVENT_USER, 0x8000);
IS(SDL_KMOD_SHIFT, 0x3); IS(SDL_KMOD_CTRL, 0xc0); IS(SDL_KMOD_ALT, 0x300); IS(SDL_KMOD_GUI, 0xc00);
IS(SDL_KMOD_NUM, 0x1000); IS(SDL_KMOD_CAPS, 0x2000);
IS(SDL_MOUSEWHEEL_FLIPPED, 1);
IS(SDL_SYSTEM_CURSOR_POINTER, 11); IS(SDL_SYSTEM_CURSOR_NOT_ALLOWED, 10); IS(SDL_SYSTEM_CURSOR_COUNT, 20);
IS(SDL_GAMEPAD_BUTTON_SOUTH, 0); IS(SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 14); IS(SDL_GAMEPAD_BUTTON_TOUCHPAD, 20);
IS(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 5);
IS(SDL_AUDIO_S16LE, 0x8010); IS(SDL_AUDIO_F32LE, 0x8120); IS(SDL_AUDIO_S32LE, 0x8020);
IS(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, 0xffffffffu);
IS(SDL_MESSAGEBOX_ERROR, 0x10); IS(SDL_MESSAGEBOX_INFORMATION, 0x40);

int main(void) { return 0; }
