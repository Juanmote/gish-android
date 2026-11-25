/* Test-only: virtual gamepads driven by /tmp/gbhost/pad.cmd.
   Lines: "<button> <0|1>" for pad 1, "2:<button> <0|1>" for pad 2.
   GISH_VPAD=1 attaches one pad, GISH_VPAD=2 attaches two. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int npads=0; static SDL_Joystick *vj[2]; static long off=0;
void vpad_poll(void){
  const char *e=getenv("GISH_VPAD");
  if (!e) return;
  if (!npads){
    int want=atoi(e); if(want<1)want=1; if(want>2)want=2;
    for(int i=0;i<want;i++){
      SDL_VirtualJoystickDesc d; SDL_zero(d); d.version=SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
      d.type=SDL_JOYSTICK_TYPE_GAMECONTROLLER; d.naxes=SDL_CONTROLLER_AXIS_MAX; d.nbuttons=SDL_CONTROLLER_BUTTON_MAX;
      d.name=i?"VPad2":"VPad1";
      int idx=SDL_JoystickAttachVirtualEx(&d); vj[i]=SDL_JoystickOpen(idx);
      fprintf(stderr,"vpad%d idx %d gc=%d\n",i+1,idx,SDL_IsGameController(idx));
    }
    npads=want;
  }
  FILE*f=fopen("/tmp/gbhost/pad.cmd","r"); if(!f) return;
  fseek(f,off,SEEK_SET); char b[64]; int v;
  while(fscanf(f,"%63s %d",b,&v)==2){
    int pad=0; char *name=b;
    if(b[1]==':'){ pad=(b[0]=='2'); name=b+2; }
    if(pad>=npads) continue;
    SDL_GameControllerButton btn=SDL_GameControllerGetButtonFromString(name);
    if(btn!=SDL_CONTROLLER_BUTTON_INVALID) SDL_JoystickSetVirtualButton(vj[pad],btn,v);
    fprintf(stderr,"vpad%d %s=%d\n",pad+1,name,v);
  }
  off=ftell(f); fclose(f);
}
