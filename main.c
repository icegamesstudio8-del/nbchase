// Notebook Chase PS2 (jogo original) - ps2dev + gsKit + libpad
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <tamtypes.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdlib.h>

#define MW 20
#define MH 14
#define NB 7
static const char *M[MH] = {
"####################","#........#.........#","#.######.#.#######.#","#.#......#.#.....#.#",
"#.#.####.#.#.###.#.#","#...#..#...#...#...#","###.#..#####.###.###","#...#..........#...#",
"#.###.########.#.#.#","#.....#......#...#.#","#.#####.####.#####.#","#.......#..#.......#",
"#.#######..#######.#","####################"};

static char padBuf[256] __attribute__((aligned(64)));
static GSGLOBAL *gs;
static float px, py, bx, by, bspd;
static int got, state; // 0 jogando, 1 game over, 2 venceu
static int nbx[NB], nby[NB], nbok[NB];

static int wall(float x, float y){ int tx=(int)x, ty=(int)y;
  return tx<0||ty<0||tx>=MW||ty>=MH||M[ty][tx]=='#'; }

static void reset(void){
  px=1.5f; py=1.5f; bx=18.5f; by=12.5f; bspd=0.018f; got=0; state=0;
  srand(7); for(int i=0;i<NB;i++){ int x,y; do{ x=rand()%MW; y=rand()%MH; }while(M[y][x]=='#'||(x<4&&y<4));
    nbx[i]=x; nby[i]=y; nbok[i]=0; }
}

static void rect(float x,float y,float w,float h,u64 c){
  gsKit_prim_sprite(gs,x,y,x+w,y+h,1,c); }

int main(void){
  SifInitRpc(0);
  SifLoadModule("rom0:SIO2MAN",0,NULL);
  SifLoadModule("rom0:PADMAN",0,NULL);
  padInit(0); padPortOpen(0,0,padBuf);

  dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
  dmaKit_chan_init(DMA_CHANNEL_GIF);
  gs = gsKit_init_global();           // detecta NTSC/PAL automaticamente
  gs->PSM = GS_PSM_CT16; gs->PSMZ = GS_PSMZ_16;
  gs->DoubleBuffering = GS_SETTING_ON; gs->ZBuffering = GS_SETTING_OFF;
  gsKit_init_screen(gs);
  gsKit_mode_switch(gs, GS_ONESHOT);

  // Ajuste p/ qualquer TV: tile escala com a resolucao + margem segura (overscan 5%)
  float sw=gs->Width*0.90f, sh=gs->Height*0.90f;
  float t = fminf(sw/MW, sh/MH);
  float ox=(gs->Width-t*MW)/2, oy=(gs->Height-t*MH)/2;

  reset();
  struct padButtonStatus pb; u32 b, prev=0;
  for(;;){
    int st=padGetState(0,0);
    float dx=0, dy=0; u32 press=0;
    if(st==PAD_STATE_STABLE || st==PAD_STATE_FINDCTP1){
      if(padRead(0,0,&pb)){
        b=0xffff^pb.btns; press=b&~prev; prev=b;
        float lx=(pb.ljoy_h-128)/128.0f, ly=(pb.ljoy_v-128)/128.0f;
        if(fabsf(lx)>0.2f) dx=lx; if(fabsf(ly)>0.2f) dy=ly;   // analogico esq. (zona morta)
        if(b&PAD_LEFT) dx=-1; if(b&PAD_RIGHT) dx=1;           // direcional
        if(b&PAD_UP) dy=-1;   if(b&PAD_DOWN) dy=1;
        float sp=(b&PAD_R1)?0.075f:0.045f;                    // R1 = correr
        float nx=px+dx*sp, ny=py+dy*sp;
        if(state==0){ if(!wall(nx,py)) px=nx; if(!wall(px,ny)) py=ny; }
        if(state==0 && (press&PAD_CROSS)) for(int i=0;i<NB;i++)       // X = pegar caderno
          if(!nbok[i] && fabsf(px-nbx[i]-.5f)<.9f && fabsf(py-nby[i]-.5f)<.9f){ nbok[i]=1; got++; bspd+=0.004f; }
        if(press&PAD_START) reset();
      }
    }
    if(state==0){ // Perseguidor (IA simples, evita paredes)
      float vx=px-bx, vy=py-by, d=sqrtf(vx*vx+vy*vy)+1e-4f;
      float nx=bx+vx/d*bspd, ny=by+vy/d*bspd;
      if(!wall(nx,by)) bx=nx; if(!wall(bx,ny)) by=ny;
      if(d<0.5f) state=1;
      if(got>=NB) state=2;
    }
    gsKit_clear(gs, GS_SETREG_RGBAQ(0xE8,0xD8,0xA0,0,0));
    for(int y=0;y<MH;y++)for(int x=0;x<MW;x++) if(M[y][x]=='#')
      rect(ox+x*t,oy+y*t,t,t,GS_SETREG_RGBAQ(0x40,0x50,0x90,0x80,0));
    for(int i=0;i<NB;i++) if(!nbok[i]) rect(ox+(nbx[i]+.25f)*t,oy+(nby[i]+.25f)*t,t*.5f,t*.5f,GS_SETREG_RGBAQ(0xFF,0xFF,0xFF,0x80,0));
    rect(ox+(bx-.4f)*t,oy+(by-.4f)*t,t*.8f,t*.8f,GS_SETREG_RGBAQ(0x20,0x90,0x20,0x80,0)); // perseguidor
    rect(ox+(px-.3f)*t,oy+(py-.3f)*t,t*.6f,t*.6f,GS_SETREG_RGBAQ(0xE0,0x30,0x30,0x80,0)); // jogador
    if(state) rect(0,0,gs->Width,t*.4f,state==1?GS_SETREG_RGBAQ(0xFF,0,0,0x80,0):GS_SETREG_RGBAQ(0,0xFF,0,0x80,0));
    gsKit_queue_exec(gs); gsKit_sync_flip(gs);
  }
  return 0;
}
