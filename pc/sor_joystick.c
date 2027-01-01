/* Faster start with keyboards that do not answer (23/12/2026, made again on 27/12/2026).
 *
 * To find controllers, GLFW asks DirectInput for the list of game devices, and DirectInput asks every USB keyboard, mouse and headset for its
 * name first. Some keyboards never answer (a Corsair 1B1C:1B20 here): Windows waits 5 seconds for each question, 40 seconds in all, with no
 * window on the screen. So the list is not asked for. Windows' own list of input devices tells at once, without talking to them, which
 * joysticks and gamepads are plugged in; each is opened by its product number (vendor and product), and GLFW gets it as if it came from
 * DirectInput's list. Xbox controllers go through XInput, as before. The whole list is asked for only when this cannot work: two controllers
 * of the same model, or one that does not open this way.
 *
 * How: GLFW is started here, before raylib does it (raylib's own glfwInit then finds it ready), and the function it makes DirectInput with is
 * replaced. The first version (23/12) avoided the wait only with no such controller plugged in.
 * SOR_DIRECTINPUT=1 always asks for the whole list, as before; 0 never looks for DirectInput controllers. */
#include "internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define MAX_PADS 16
static DWORD g_pads[MAX_PADS]; /* product numbers of the controllers plugged in */
static int g_padCount;         /* -1: ask for the whole list */

static void findPads(void)
{
    const char *e = getenv("SOR_DIRECTINPUT");
    RAWINPUTDEVICELIST *list;
    UINT count = 0, i, n;
    g_padCount = -1;
    if (e && *e == '1')
        return;
    if (e && *e == '0')
    {
        g_padCount = 0;
        return;
    }
    if (GetRawInputDeviceList(NULL, &count, sizeof(RAWINPUTDEVICELIST)) != 0)
        return; /* cannot tell: as before */
    count += 8; /* one may be plugged in meanwhile */
    list = (RAWINPUTDEVICELIST *)calloc(count, sizeof *list);
    if (!list)
        return;
    n = GetRawInputDeviceList(list, &count, sizeof(RAWINPUTDEVICELIST));
    if (n == (UINT)-1)
    {
        free(list);
        return;
    }
    g_padCount = 0;
    for (i = 0; i < n && g_padCount >= 0; ++i)
    {
        RID_DEVICE_INFO info;
        UINT size = sizeof info;
        WCHAR name[512] = L"";
        UINT chars = 511;
        DWORD product;
        int k;
        if (list[i].dwType != RIM_TYPEHID)
            continue;
        ZeroMemory(&info, sizeof info);
        info.cbSize = sizeof info;
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == (UINT)-1)
            continue;
        /* Generic desktop (or simulation) page: joystick 4, gamepad 5, multi-axis controller 8; wheels are on page 2. */
        if (!(info.hid.usUsagePage == 2 || (info.hid.usUsagePage == 1 && (info.hid.usUsage == 4 || info.hid.usUsage == 5 || info.hid.usUsage == 8))))
            continue;
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICENAME, name, &chars) != (UINT)-1 && wcsstr(name, L"IG_"))
            continue; /* an XInput controller */
        product = (DWORD)MAKELONG(info.hid.dwVendorId, info.hid.dwProductId);
        for (k = 0; k < g_padCount && g_pads[k] != product; ++k)
            ;
        if (k < g_padCount || g_padCount == MAX_PADS)
            g_padCount = -1; /* two of the same model: only the list tells them apart */
        else
            g_pads[g_padCount++] = product;
    }
    free(list);
}

/* What GLFW gets in place of DirectInput. It uses three of its functions: CreateDevice, EnumDevices and Release. */
static IDirectInput8W *g_real;
static IDirectInput8WVtbl g_table;
static IDirectInput8W g_ours;

static HRESULT WINAPI ourCreateDevice(IDirectInput8W *self, REFGUID guid, IDirectInputDevice8W **device, LPUNKNOWN outer)
{
    (void)self;
    return IDirectInput8_CreateDevice(g_real, guid, device, outer);
}

static ULONG WINAPI ourRelease(IDirectInput8W *self)
{
    (void)self;
    return IDirectInput8_Release(g_real);
}

static HRESULT WINAPI ourEnumDevices(IDirectInput8W *self, DWORD type, LPDIENUMDEVICESCALLBACKW callback, LPVOID user, DWORD flags)
{
    DIDEVICEINSTANCEW found[MAX_PADS];
    int i;
    (void)self;
    findPads();
    for (i = 0; i < g_padCount; ++i)
    {
        GUID guid = {0, 0, 0, {0, 0, 'P', 'I', 'D', 'V', 'I', 'D'}};
        IDirectInputDevice8W *device = NULL;
        HRESULT hr;
        guid.Data1 = g_pads[i];
        ZeroMemory(&found[i], sizeof found[i]);
        found[i].dwSize = sizeof found[i];
        hr = IDirectInput8_CreateDevice(g_real, &guid, &device, NULL);
        if (SUCCEEDED(hr))
        {
            hr = IDirectInputDevice8_GetDeviceInfo(device, &found[i]);
            IDirectInputDevice8_Release(device);
        }
        if (FAILED(hr))
            g_padCount = -1;
    }
    if (g_padCount < 0)
    {
        printf("[sor] controllers: asking DirectInput for the whole list\n");
        return IDirectInput8_EnumDevices(g_real, type, callback, user, flags);
    }
    printf("[sor] controllers: %d opened by product number, DirectInput's list not asked for\n", g_padCount);
    for (i = 0; i < g_padCount; ++i)
        if (callback(&found[i], user) == DIENUM_STOP)
            break;
    return DI_OK;
}

static PFN_DirectInput8Create g_create;

static HRESULT WINAPI ourCreate(HINSTANCE instance, DWORD version, REFIID iid, LPVOID *out, LPUNKNOWN outer)
{
    const HRESULT hr = g_create(instance, version, iid, (LPVOID *)&g_real, outer);
    if (FAILED(hr))
        return hr;
    g_table = *g_real->lpVtbl;
    g_table.CreateDevice = ourCreateDevice;
    g_table.EnumDevices = ourEnumDevices;
    g_table.Release = ourRelease;
    g_ours.lpVtbl = &g_table;
    *out = &g_ours;
    return hr;
}

/* Before the window is made (main_sor.cpp). */
void sorFastControllers(void)
{
    if (!glfwInit() || !_glfw.win32.dinput8.Create || _glfw.win32.dinput8.Create == ourCreate)
        return;
    g_create = _glfw.win32.dinput8.Create;
    _glfw.win32.dinput8.Create = ourCreate;
}
