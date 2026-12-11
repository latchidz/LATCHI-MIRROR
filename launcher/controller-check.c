/* LATCHI local PC controller diagnostic, Apache-2.0.
 * No telemetry, input recording, root, Android settings, or media overrides.
 * Prints device/mapping names and aggregate counts, never input values.
 */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
static unsigned axes,buttons;
int main(int argc,char **argv) {
    bool test=argc==2&&!strcmp(argv[1],"--self-test");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) {
        fprintf(stderr,"SDL diagnostic initialization failed: %s\n",SDL_GetError());return 1;
    }
    SDL_Window *window=SDL_CreateWindow("LATCHI controller diagnostic",32,32,SDL_WINDOW_HIDDEN);
    if(!window){SDL_Quit();return 1;}
    SDL_JoystickID virtual_id=0;
    if(test) {
        SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);
        desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=6;desc.nbuttons=15;
        desc.axis_mask=(1u<<6)-1;desc.button_mask=(1u<<15)-1;
        desc.name="LATCHI diagnostic SELF TEST - not physical hardware";
        virtual_id=SDL_AttachVirtualJoystick(&desc);
        if(!virtual_id){SDL_Quit();return 1;}
    }
    char *base=SDL_GetBasePath()?SDL_strdup(SDL_GetBasePath()):NULL;
    if(base){char *path=NULL;SDL_asprintf(&path,"%sgamecontrollerdb.txt",base);if(path){printf("Optional mappings: %d\n",SDL_AddGamepadMappingsFromFile(path));SDL_free(path);}SDL_free(base);}
    printf("LATCHI controller diagnostic 1.1.0 / SDL %d.%d.%d\n",SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),SDL_VERSIONNUM_MINOR(SDL_GetVersion()),SDL_VERSIONNUM_MICRO(SDL_GetVersion()));
    printf("Local only. Move sticks and press buttons for 5 seconds. No values recorded.\n");
    int count=0;SDL_JoystickID *ids=SDL_GetJoysticks(&count);unsigned mapped=0;
    printf("PC joysticks detected: %d\n",count);
    for(int i=0;ids&&i<count;++i) {
        SDL_JoystickID id=ids[i];char guid[33];SDL_GUIDToString(SDL_GetJoystickGUIDForID(id),guid,sizeof(guid));
        printf("ID=%u name=%s guid=%s mapped=%s\n",id,SDL_GetJoystickNameForID(id),guid,SDL_IsGamepad(id)?"YES":"NO");
        if(SDL_IsGamepad(id)&&SDL_OpenGamepad(id))++mapped;
    }
    SDL_free(ids);
    if(test) {
        SDL_Event e={.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN};e.gbutton.which=virtual_id;e.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;SDL_PushEvent(&e);
        e=(SDL_Event){.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};e.gaxis.which=virtual_id;e.gaxis.axis=SDL_GAMEPAD_AXIS_LEFTX;e.gaxis.value=1234;SDL_PushEvent(&e);
    }
    Uint64 end=SDL_GetTicks()+(test?150:5000);
    while(SDL_GetTicks()<end){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_EVENT_GAMEPAD_AXIS_MOTION)++axes;if(e.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN)++buttons;}SDL_Delay(10);}
    printf("Mapped devices=%u, axis events=%u, button-down events=%u\n",mapped,axes,buttons);
    printf("Next layer: session log UHID_CREATE/UHID_INPUT, then Android dumpsys input. A queued packet is NOT Android/game acknowledgment.\n");
    printf("No PC joystick: check Windows joy.cpl/cable/driver. Unmapped: use supported controller mode/mapping. Android rejection: see server permissions/errors; no security bypass.\n");
    bool ok=!test||(virtual_id&&mapped&&axes&&buttons);
    if(virtual_id)SDL_DetachVirtualJoystick(virtual_id);
    SDL_DestroyWindow(window);SDL_Quit();
    if(test)printf("controller diagnostic self-test: %s (virtual device only)\n",ok?"PASS":"FAIL");
    return ok?0:1;
}
