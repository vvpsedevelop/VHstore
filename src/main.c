#include <SDL.h>
#include <SDL_gamecontroller.h>
#include <stdio.h>
#include <string.h>

#define W 1920
#define H 1080

typedef struct { int x, y, w, h; } Rect;
static SDL_Window *window;
static SDL_Renderer *renderer;
static int selected = 0;
static int page = 0;

static void color(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
}
static void fill(Rect r, Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha) {
    color(red, green, blue, alpha);
    SDL_Rect s = {r.x, r.y, r.w, r.h};
    SDL_RenderFillRect(renderer, &s);
}
static void outline(Rect r, Uint8 red, Uint8 green, Uint8 blue) {
    color(red, green, blue, 255);
    SDL_Rect s = {r.x, r.y, r.w, r.h};
    SDL_RenderDrawRect(renderer, &s);
}

/* Compact 5x7 bitmap font; keeps the first build independent of external font files. */
static const unsigned char *glyph(char c) {
    static const unsigned char blank[7]={0,0,0,0,0,0,0};
    #define G(ch,a,b,c,d,e,f,g) case ch: { static const unsigned char v[7]={a,b,c,d,e,f,g}; return v; }
    switch (c) {
    G('A',14,17,17,31,17,17,17) G('B',30,17,17,30,17,17,30)
    G('C',14,17,16,16,16,17,14) G('D',30,17,17,17,17,17,30)
    G('E',31,16,16,30,16,16,31) G('F',31,16,16,30,16,16,16)
    G('G',14,17,16,23,17,17,15) G('H',17,17,17,31,17,17,17)
    G('I',31,4,4,4,4,4,31) G('J',7,2,2,2,18,18,12)
    G('K',17,18,20,24,20,18,17) G('L',16,16,16,16,16,16,31)
    G('M',17,27,21,21,17,17,17) G('N',17,25,21,19,17,17,17)
    G('O',14,17,17,17,17,17,14) G('P',30,17,17,30,16,16,16)
    G('Q',14,17,17,17,21,18,13) G('R',30,17,17,30,20,18,17)
    G('S',15,16,16,14,1,1,30) G('T',31,4,4,4,4,4,4)
    G('U',17,17,17,17,17,17,14) G('V',17,17,17,17,17,10,4)
    G('W',17,17,17,21,21,21,10) G('X',17,17,10,4,10,17,17)
    G('Y',17,17,10,4,4,4,4) G('Z',31,1,2,4,8,16,31)
    G('0',14,17,19,21,25,17,14) G('1',4,12,4,4,4,4,14)
    G('2',14,17,1,2,4,8,31) G('3',30,1,1,14,1,1,30)
    G('4',2,6,10,18,31,2,2) G('5',31,16,16,30,1,1,30)
    G('6',14,16,16,30,17,17,14) G('7',31,1,2,4,8,8,8)
    G('8',14,17,17,14,17,17,14) G('9',14,17,17,15,1,1,14)
    G('-',0,0,0,31,0,0,0) G('.',0,0,0,0,0,12,12)
    G(':',0,12,12,0,12,12,0) G('/',1,2,2,4,8,8,16)
    G('+',0,4,4,31,4,4,0) G(' ',0,0,0,0,0,0,0)
    default: return blank;
    }
    #undef G
}
static void text(const char *s, int x, int y, int scale, Uint8 r, Uint8 g, Uint8 b) {
    color(r,g,b,255);
    for (; *s; ++s, x += 6*scale) {
        const unsigned char *bits = glyph(*s);
        for (int row=0; row<7; ++row) for (int col=0; col<5; ++col)
            if (bits[row] & (1 << (4-col))) {
                SDL_Rect p={x+col*scale,y+row*scale,scale,scale};
                SDL_RenderFillRect(renderer,&p);
            }
    }
}
static void card(int i, int x, const char *title, const char *subtitle) {
    int active = (selected == i);
    fill((Rect){x,350,390,390}, active?37:22, active?39:22, active?43:25,255);
    outline((Rect){x,350,390,390}, active?230:57, active?232:57, active?235:62);
    fill((Rect){x+22,372,346,205}, active?58:38, active?60:38, active?65:42,255);
    text(title,x+26,610,3,245,245,245);
    text(subtitle,x+26,654,2,161,161,170);
    if(active) fill((Rect){x+22,712,346,5},230,230,235,255);
}
static void draw(void) {
    fill((Rect){0,0,W,H},9,9,11,255);
    fill((Rect){0,0,W,5},220,220,225,255);
    text("VH",70,48,7,245,245,245);
    text("STORE",178,72,3,161,161,170);
    text("HOME",70,180,2,245,245,245);
    text("A HOMEbrew STORE FOR GOLDHEN",70,235,2,145,145,155);
    fill((Rect){70,290,1780,2},42,42,46,255);

    if(page==0) {
        text("DISCOVER",70,315,3,245,245,245);
        text("CURATED HOMEbrew AND FREE SOFTWARE",70,338,1,145,145,155);
        card(0,70,"HOMEbrew","APPS AND TOOLS");
        card(1,490,"GAMES","FREEWARE");
        card(2,910,"UPDATES","INSTALLED ITEMS");
        card(3,1330,"LIBRARY","LOCAL CONTENT");
    } else {
        text(page==1?"HOMEbrew":page==2?"FREE GAMES":page==3?"UPDATES":"LIBRARY",70,315,3,245,245,245);
        fill((Rect){70,370,1780,530},18,18,21,255);
        outline((Rect){70,370,1780,530},48,48,54);
        text("CATALOG FEED NOT CONNECTED",115,430,3,230,230,235);
        text("THE FIRST BUILD SETS UP THE NATIVE APP SHELL.",115,500,2,160,160,170);
        text("LEGAL SOURCES AND SIGNED RELEASE METADATA WILL",115,545,2,160,160,170);
        text("BE ADDED TO THE VHSTORE CATALOG.",115,590,2,160,160,170);
        text("CIRCLE  BACK",115,820,2,190,190,198);
    }
    fill((Rect){0,1010,W,70},15,15,18,255);
    text("D-PAD  NAVIGATE",70,1035,2,145,145,155);
    text("CROSS  SELECT",540,1035,2,145,145,155);
    text("CIRCLE  BACK",950,1035,2,145,145,155);
    text("OPTIONS  SETTINGS",1370,1035,2,145,145,155);
}
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    window=SDL_CreateWindow("VHstore",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,W,H,0);
    if(!window) { SDL_Quit(); return 2; }
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 3; }
    for (int i=0; i<SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) SDL_GameControllerOpen(i);
    }
    int running=1;
    SDL_Event e;
    while(running) {
        while(SDL_PollEvent(&e)) {
            if(e.type==SDL_QUIT) running=0;
            if(e.type==SDL_CONTROLLERDEVICEADDED && SDL_IsGameController(e.cdevice.which))
                SDL_GameControllerOpen(e.cdevice.which);
            if(e.type==SDL_CONTROLLERBUTTONDOWN || e.type==SDL_KEYDOWN) {
                int b=e.type==SDL_CONTROLLERBUTTONDOWN?e.cbutton.button:e.key.keysym.sym;
                if(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT || b==SDLK_RIGHT) selected=(selected+1)%4;
                if(b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDLK_LEFT) selected=(selected+3)%4;
                if(b==SDL_CONTROLLER_BUTTON_A || b==SDLK_RETURN) page=selected+1;
                if(b==SDL_CONTROLLER_BUTTON_B || b==SDLK_ESCAPE) page=0;
                if(b==SDL_CONTROLLER_BUTTON_BACK || b==SDLK_BACKSPACE) page=0;
                if(b==SDL_CONTROLLER_BUTTON_START || b==SDLK_o) page=5;
            }
        }
        draw();
        SDL_RenderPresent(renderer);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}