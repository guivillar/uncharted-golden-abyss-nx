/* SDL3 video, input and audio drivers for the Switch (libnx), as SDL's PRIVATE drivers: one window (the console's),
 * a Vulkan surface through VK_NN_vi_surface on a statically linked driver, the pad as a virtual gamepad, the touch
 * screen as fingers, audout for sound. zlib licence, as SDL. */
#include "SDL_internal.h"
#define VK_USE_PLATFORM_VI_NN
#include <switch.h>
#include "video/SDL_sysvideo.h"
#include "video/SDL_vulkan_internal.h"
#include "video/khronos/vulkan/vulkan_vi.h"
#include "events/SDL_events_c.h"
#include "events/SDL_keyboard_c.h"
#include "events/SDL_mouse_c.h"
#include "events/SDL_touch_c.h"
#include "audio/SDL_sysaudio.h"

extern PFN_vkVoidFunction vk_icdGetInstanceProcAddr(VkInstance instance, const char *name);
extern void nx_quit(const char *why);
#define TOUCH_ID ((SDL_TouchID)1)

static SDL_Window *the_window;
static SDL_Joystick *joy;
static PadState pad;

/* pad */
static void SDLCALL pad_update(void *u)
{
    static const struct { u64 k; int b; } map[] = {   /* by place, as SDL names them: the south button is B here */
        { HidNpadButton_B, SDL_GAMEPAD_BUTTON_SOUTH }, { HidNpadButton_A, SDL_GAMEPAD_BUTTON_EAST },
        { HidNpadButton_Y, SDL_GAMEPAD_BUTTON_WEST }, { HidNpadButton_X, SDL_GAMEPAD_BUTTON_NORTH },
        { HidNpadButton_Minus, SDL_GAMEPAD_BUTTON_BACK }, { HidNpadButton_Plus, SDL_GAMEPAD_BUTTON_START },
        { HidNpadButton_StickL, SDL_GAMEPAD_BUTTON_LEFT_STICK }, { HidNpadButton_StickR, SDL_GAMEPAD_BUTTON_RIGHT_STICK },
        { HidNpadButton_L, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER }, { HidNpadButton_R, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
        { HidNpadButton_Up, SDL_GAMEPAD_BUTTON_DPAD_UP }, { HidNpadButton_Down, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
        { HidNpadButton_Left, SDL_GAMEPAD_BUTTON_DPAD_LEFT }, { HidNpadButton_Right, SDL_GAMEPAD_BUTTON_DPAD_RIGHT } };
    if (!joy) return;
    padUpdate(&pad);
    const u64 k = padGetButtons(&pad);
    for (size_t i = 0; i < SDL_arraysize(map); i++) SDL_SetJoystickVirtualButton(joy, map[i].b, (k & map[i].k) != 0);
    const HidAnalogStickState l = padGetStickPos(&pad, 0), r = padGetStickPos(&pad, 1);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)l.x);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)SDL_clamp(-l.y, -32768, 32767));
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)r.x);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)SDL_clamp(-r.y, -32768, 32767));
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, (k & HidNpadButton_ZL) ? 32767 : -32768);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, (k & HidNpadButton_ZR) ? 32767 : -32768);
}
static void pad_attach(void)
{
    static bool tried;
    if (tried || !SDL_WasInit(SDL_INIT_GAMEPAD)) return;
    tried = true;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    SDL_VirtualJoystickDesc d;
    SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    d.button_mask = (1u << d.nbuttons) - 1;   /* every one, Guide too: SDL numbers the masked buttons in a row, a gap moves all after it */ d.axis_mask = (1u << d.naxes) - 1;
    d.name = "Switch"; d.Update = pad_update;
    const SDL_JoystickID id = SDL_AttachVirtualJoystick(&d);
    if (id) joy = SDL_OpenJoystick(id);
    if (!joy) SDL_Log("switch: no gamepad (%s)", SDL_GetError());
}

/* touch */
static void touch_update(void)
{
    static u32 was[16]; static float wx[16], wy[16]; static int nwas;
    HidTouchScreenState s = {0};
    if (!the_window || !hidGetTouchScreenStates(&s, 1)) return;
    const int n = SDL_min(s.count, 16);
    for (int i = 0; i < nwas; i++) {
        int k = 0; while (k < n && s.touches[k].finger_id != was[i]) k++;
        if (k == n) SDL_SendTouch(0, TOUCH_ID, was[i] + 1, the_window, SDL_EVENT_FINGER_UP, wx[i], wy[i], 0.0f);
    }
    for (int k = 0; k < n; k++) {
        const float x = s.touches[k].x / 1280.0f, y = s.touches[k].y / 720.0f;
        int i = 0; while (i < nwas && was[i] != s.touches[k].finger_id) i++;
        if (i == nwas) SDL_SendTouch(0, TOUCH_ID, s.touches[k].finger_id + 1, the_window, SDL_EVENT_FINGER_DOWN, x, y, 1.0f);
        else SDL_SendTouchMotion(0, TOUCH_ID, s.touches[k].finger_id + 1, the_window, x, y, 1.0f);
    }
    nwas = n;
    for (int k = 0; k < n; k++) { was[k] = s.touches[k].finger_id; wx[k] = s.touches[k].x / 1280.0f; wy[k] = s.touches[k].y / 720.0f; }
}

/* video */
static void NX_PumpEvents(SDL_VideoDevice *_this)
{
    if (!appletMainLoop()) nx_quit("closed by the system");
    pad_attach();
    touch_update();
}
static bool NX_VideoInit(SDL_VideoDevice *_this)
{
    SDL_DisplayMode m;
    SDL_zero(m);
    m.format = SDL_PIXELFORMAT_XBGR8888; m.w = 1280; m.h = 720; m.refresh_rate = 60.0f;
    if (!SDL_AddBasicVideoDisplay(&m)) return false;
    hidInitializeTouchScreen();
    SDL_AddTouch(TOUCH_ID, SDL_TOUCH_DEVICE_DIRECT, "Switch");
    return true;
}
static void NX_VideoQuit(SDL_VideoDevice *_this) {}
static bool NX_CreateWindow(SDL_VideoDevice *_this, SDL_Window *w, SDL_PropertiesID p)
{
    if (the_window) return SDL_SetError("the Switch has one window");
    the_window = w;
    w->x = w->y = 0; w->w = 1280; w->h = 720;
    w->flags |= SDL_WINDOW_FULLSCREEN;
    SDL_SetKeyboardFocus(w);
    return true;
}
static void NX_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *w) { if (w == the_window) the_window = NULL; }
static bool NX_SetWindowPosition(SDL_VideoDevice *_this, SDL_Window *w) { SDL_SendWindowEvent(w, SDL_EVENT_WINDOW_MOVED, 0, 0); return true; }
static void NX_SetWindowSize(SDL_VideoDevice *_this, SDL_Window *w) { SDL_SendWindowEvent(w, SDL_EVENT_WINDOW_RESIZED, 1280, 720); }
static void NX_ShowWindow(SDL_VideoDevice *_this, SDL_Window *w) { SDL_SetKeyboardFocus(w); }
static SDL_FullscreenResult NX_SetWindowFullscreen(SDL_VideoDevice *_this, SDL_Window *w, SDL_VideoDisplay *d, SDL_FullscreenOp op) { return SDL_FULLSCREEN_SUCCEEDED; }

static bool NX_Vulkan_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    _this->vulkan_config.vkGetInstanceProcAddr = (SDL_FunctionPointer)vk_icdGetInstanceProcAddr;
    _this->vulkan_config.vkEnumerateInstanceExtensionProperties = (SDL_FunctionPointer)vk_icdGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties");
    _this->vulkan_config.loader_handle = (SDL_SharedObject *)vk_icdGetInstanceProcAddr;
    SDL_strlcpy(_this->vulkan_config.loader_path, "static", sizeof(_this->vulkan_config.loader_path));
    return _this->vulkan_config.vkEnumerateInstanceExtensionProperties != NULL || SDL_SetError("the static Vulkan driver answers nothing");
}
static void NX_Vulkan_UnloadLibrary(SDL_VideoDevice *_this) { _this->vulkan_config.loader_handle = NULL; }
static char const *const *NX_Vulkan_GetInstanceExtensions(SDL_VideoDevice *_this, Uint32 *count)
{
    static const char *const ext[] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_NN_VI_SURFACE_EXTENSION_NAME };
    if (count) *count = SDL_arraysize(ext);
    return ext;
}
static bool NX_Vulkan_CreateSurface(SDL_VideoDevice *_this, SDL_Window *w, VkInstance instance, const struct VkAllocationCallbacks *a, VkSurfaceKHR *surface)
{
    PFN_vkCreateViSurfaceNN create = (PFN_vkCreateViSurfaceNN)vk_icdGetInstanceProcAddr(instance, "vkCreateViSurfaceNN");
    if (!create) return SDL_SetError("no " VK_NN_VI_SURFACE_EXTENSION_NAME);
    VkViSurfaceCreateInfoNN ci;
    SDL_zero(ci);
    ci.sType = VK_STRUCTURE_TYPE_VI_SURFACE_CREATE_INFO_NN; ci.window = nwindowGetDefault();
    const VkResult r = create(instance, &ci, a, surface);
    return r == VK_SUCCESS || SDL_SetError("vkCreateViSurfaceNN: %s", SDL_Vulkan_GetResultString(r));
}
static void NX_Vulkan_DestroySurface(SDL_VideoDevice *_this, VkInstance instance, VkSurfaceKHR surface, const struct VkAllocationCallbacks *a)
{
    SDL_Vulkan_DestroySurface_Internal(_this->vulkan_config.vkGetInstanceProcAddr, instance, surface, a);
}
static void NX_DeleteDevice(SDL_VideoDevice *d) { SDL_free(d); }
static SDL_VideoDevice *NX_CreateDevice(void)
{
    SDL_VideoDevice *d = (SDL_VideoDevice *)SDL_calloc(1, sizeof(*d));
    if (!d) return NULL;
    d->VideoInit = NX_VideoInit; d->VideoQuit = NX_VideoQuit; d->PumpEvents = NX_PumpEvents;
    d->CreateSDLWindow = NX_CreateWindow; d->DestroyWindow = NX_DestroyWindow;
    d->SetWindowPosition = NX_SetWindowPosition; d->SetWindowSize = NX_SetWindowSize; d->ShowWindow = NX_ShowWindow;
    d->SetWindowFullscreen = NX_SetWindowFullscreen;
    d->Vulkan_LoadLibrary = NX_Vulkan_LoadLibrary; d->Vulkan_UnloadLibrary = NX_Vulkan_UnloadLibrary;
    d->Vulkan_GetInstanceExtensions = NX_Vulkan_GetInstanceExtensions;
    d->Vulkan_CreateSurface = NX_Vulkan_CreateSurface; d->Vulkan_DestroySurface = NX_Vulkan_DestroySurface;
    d->free = NX_DeleteDevice;
    return d;
}
VideoBootStrap PRIVATE_bootstrap = { "switch", "Nintendo Switch", NX_CreateDevice, NULL, false };

/* sound */
#define NBUF 3
struct SDL_PrivateAudioData { Uint8 *raw; AudioOutBuffer b[NBUF]; int next, queued; };
static bool NXA_Open(SDL_AudioDevice *dev)
{
    dev->hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*dev->hidden));
    if (!dev->hidden) return false;
    dev->spec.format = SDL_AUDIO_S16LE; dev->spec.channels = 2; dev->spec.freq = 48000;   /* the only one audout takes */
    if (dev->sample_frames < 256) dev->sample_frames = 256;
    SDL_UpdatedAudioDeviceFormat(dev);
    const size_t each = (dev->buffer_size + 0xfff) & ~(size_t)0xfff;
    dev->hidden->raw = (Uint8 *)SDL_aligned_alloc(0x1000, each * NBUF);
    if (!dev->hidden->raw) return false;
    SDL_memset(dev->hidden->raw, 0, each * NBUF);
    for (int i = 0; i < NBUF; i++) { AudioOutBuffer *b = &dev->hidden->b[i]; b->buffer = dev->hidden->raw + each * i; b->buffer_size = each; b->data_size = dev->buffer_size; }
    Result rc = audoutInitialize();
    if (R_SUCCEEDED(rc)) rc = audoutStartAudioOut();
    if (R_FAILED(rc)) return SDL_SetError("audout: %#x", rc);
    return true;
}
static void NXA_Close(SDL_AudioDevice *dev)
{
    if (!dev->hidden) return;
    audoutStopAudioOut(); audoutExit();
    SDL_aligned_free(dev->hidden->raw); SDL_free(dev->hidden); dev->hidden = NULL;
}
static bool NXA_Wait(SDL_AudioDevice *dev)
{
    while (dev->hidden->queued >= NBUF && !SDL_GetAtomicInt(&dev->shutdown)) {
        AudioOutBuffer *done = NULL; u32 n = 0;
        const Result rc = audoutWaitPlayFinish(&done, &n, 100000000ull);
        if (R_SUCCEEDED(rc)) dev->hidden->queued -= (int)n;
        else if (R_VALUE(rc) != 0xEA01) return false;   /* (0xEA01: that 0.1 s ran out) */
    }
    return true;
}
static Uint8 *NXA_Buf(SDL_AudioDevice *dev, int *size) { return (Uint8 *)dev->hidden->b[dev->hidden->next].buffer; }
static bool NXA_Play(SDL_AudioDevice *dev, const Uint8 *buf, int len)
{
    AudioOutBuffer *b = &dev->hidden->b[dev->hidden->next];
    b->data_size = len; armDCacheFlush(b->buffer, len);
    if (R_FAILED(audoutAppendAudioOutBuffer(b))) return false;
    dev->hidden->queued++; dev->hidden->next = (dev->hidden->next + 1) % NBUF;
    return true;
}
static void NXA_ThreadInit(SDL_AudioDevice *dev) { svcSetThreadPriority(CUR_THREAD_HANDLE, 0x2B); }
static bool NXA_Init(SDL_AudioDriverImpl *i)
{
    i->OpenDevice = NXA_Open; i->CloseDevice = NXA_Close; i->WaitDevice = NXA_Wait; i->GetDeviceBuf = NXA_Buf;
    i->PlayDevice = NXA_Play; i->ThreadInit = NXA_ThreadInit; i->OnlyHasDefaultPlaybackDevice = true;
    return true;
}
AudioBootStrap PRIVATEAUDIO_bootstrap = { "audout", "Nintendo Switch audout", NXA_Init, false, false };
