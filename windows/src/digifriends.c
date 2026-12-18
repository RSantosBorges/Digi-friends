#define NOMINMAX
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <wchar.h>
#include <stdlib.h>
#include <string.h>
#include "windows-engine.h"

enum { W=308,H=384, BASE=320, SMALL_SCALE=3, TRAY=WM_APP+10, TIMER=1 };
static DigiWin engine;
static Pet pets[3];
typedef struct { RECT box; int frame,mirror,valid; } SpriteRender;
static SpriteRender lastSprite[3];
static HWND control;
static HINSTANCE instance;
static RECT area;
static NOTIFYICONDATAW tray;
static UINT taskbarCreated;
static HFONT uiFont;
static int preview,menuOpen,registered,trayShown;
static wchar_t username[128];
static HANDLE lock,legacyLock;
static const wchar_t *const names[]={L"Lopmon",L"Veemon",L"Growlmon"};

typedef enum { PORTUGUESE, ENGLISH, SPANISH, LANGUAGE_COUNT } Language;
enum { COMMAND_LANGUAGE=120 };
typedef struct {
 const wchar_t *trio,*lopmonVeemon,*lopmonGrowlmon,*veemonGrowlmon;
 const wchar_t *pause,*resume,*showAll,*hideAll,*showPet,*hidePet;
 const wchar_t *language,*exit,*friendName,*saveFailed;
} MenuText;

static const MenuText menus[LANGUAGE_COUNT]={
 {L"Juntar o trio",L"Juntar Lopmon e Veemon",L"Juntar Lopmon e Growlmon",L"Juntar Veemon e Growlmon",
  L"Pausar",L"Retomar",L"Mostrar a turma",L"Guardar a turma",L"Mostrar ",L"Guardar ",
  L"Idioma",L"Sair",L"amigo",L"Não foi possível salvar o idioma."},
 {L"Get the trio together",L"Invite Lopmon and Veemon",L"Invite Lopmon and Growlmon",L"Invite Veemon and Growlmon",
  L"Pause",L"Resume",L"Show everyone",L"Hide everyone",L"Show ",L"Hide ",
  L"Language",L"Quit",L"friend",L"The language preference could not be saved."},
 {L"Reunir al trío",L"Invitar a Lopmon y Veemon",L"Invitar a Lopmon y Growlmon",L"Invitar a Veemon y Growlmon",
  L"Pausar",L"Reanudar",L"Mostrar a todos",L"Ocultar a todos",L"Mostrar a ",L"Ocultar a ",
  L"Idioma",L"Salir",L"amigo",L"No se pudo guardar el idioma."}
};
static const wchar_t *const languageName[LANGUAGE_COUNT]={L"Português",L"English",L"Español"};
static const wchar_t languageCode[LANGUAGE_COUNT][3]={L"pt",L"en",L"es"};
static const wchar_t settingsPath[]=L"Software\\DigiFriends";
static const wchar_t languageValue[]=L"Language";
static Language language=PORTUGUESE;
_Static_assert(sizeof catalogs/sizeof *catalogs == LANGUAGE_COUNT,"catalog count");

static Language load_language(const wchar_t *path){
 wchar_t value[3]={0};
 DWORD size=sizeof value;
 if(RegGetValueW(HKEY_CURRENT_USER,path,languageValue,RRF_RT_REG_SZ,0,value,&size)!=ERROR_SUCCESS)
   return PORTUGUESE;
 for(int i=0;i<LANGUAGE_COUNT;i++)
   if(!wcscmp(value,languageCode[i]))return (Language)i;
 return PORTUGUESE;
}
static int save_language(const wchar_t *path,DWORD options,Language selected){
 HKEY key;
 if(RegCreateKeyExW(HKEY_CURRENT_USER,path,0,0,options,KEY_SET_VALUE,0,&key,0)!=ERROR_SUCCESS)
   return 0;
 LONG result=RegSetValueExW(key,languageValue,0,REG_SZ,(const BYTE *)languageCode[selected],sizeof languageCode[0]);
 RegCloseKey(key);
 return result==ERROR_SUCCESS;
}
static const wchar_t *speaker_name(void){
 return username[0]?username:menus[language].friendName;
}

static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int limit(int v,int a,int b){return max(a,min(v,max(a,b)));}
static int future(DWORD when){ return digi_win_future(&engine,when); }
static int seen(Pet *pet){ return !engine.hidden && !pet->hidden; }
static void speech(Pet *pet,const wchar_t *line,const Phrase *offer,int duration){
 digi_win_speech(&engine,pet,line,offer,(DWORD)duration,speaker_name());
}
static void solo(Pet *pet,int jump){
 const Catalog *catalog=&catalogs[language];
 digi_win_solo(&engine,pet,jump,catalog->phrases[pet->id],catalog->phrase_count[pet->id],speaker_name());
}
static void stop_scene(void){ digi_win_stop(&engine,pets); }
static void refresh_area(void){
 RECT q; if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&q,0))return;
 area=q;
 for(int i=0;i<3;i++){Pet *p=&pets[i];lastSprite[i].valid=0;p->x=limit(p->x,area.left+112,area.right-112);p->y=limit(p->y,area.top+180,area.bottom-18);}
}
static int desktop_visible(void){
 if(preview||menuOpen)return 1;
 HWND f=GetForegroundWindow();
 if(!f||f==GetShellWindow()||f==GetDesktopWindow())return 1;
 wchar_t cls[64]={0};
 GetClassNameW(f,cls,64);
 if(!wcscmp(cls,L"Progman")||!wcscmp(cls,L"WorkerW")||!wcscmp(cls,L"Shell_TrayWnd")||!wcscmp(cls,L"Shell_SecondaryTrayWnd"))return 1;
 DWORD process=0;GetWindowThreadProcessId(f,&process);
 return process==GetCurrentProcessId();
}
static int offset(Pet *pet){ return digi_win_hop(&engine,pet); }
static void rect(Pet *pet,int x,int y,int width,int height,unsigned color,int radius){
 digi_win_rectangle(pet->out,x,y,width,height,color,radius);
}
static void label(Pet *p,const wchar_t *s,RECT r){
 SetBkMode(p->dc,TRANSPARENT);SetTextColor(p->dc,RGB(244,253,255));
 HFONT prior=SelectObject(p->dc,uiFont);
 DrawTextW(p->dc,s,-1,&r,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(p->dc,prior);
 // GDI emits RGB glyphs without alpha. The entire text rectangle sits
 // inside the intentionally opaque bubble, so restore its alpha channel.
 for(int y=r.top;y<r.bottom;y++)for(int x=r.left;x<r.right;x++)p->out[y*W+x]|=0xff000000u;
}
static int layered(Pet *p,HWND window,int x,int y,int width,int height){
 SIZE size={width,height};POINT pos={x,y},origin={0,0};
 BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
 return UpdateLayeredWindow(window,0,&pos,&size,p->dc,&origin,0,&blend,ULW_ALPHA);
}
static int speaking(Pet *pet){ return digi_win_speaking(&engine,pet); }
static int portrait(Pet *pet){ return digi_win_portrait(&engine,pet); }
static int render(Pet *p){
 int hop=offset(p),talk=speaking(p),big=portrait(p),dazed=future(p->dazed);
 int step=(engine.tick/120)%2,frame=0,mirror=0;
 if(big||dazed){
   frame=dazed?19:talk?15+(engine.tick/175)%3:15;
   mirror=p->id!=0 && p->dir>0;
 }else if(p->startHop||p->dragging||p->pressed){
   frame=(p->pressed&&!p->dragging)||(p->startHop&&engine.tick-p->startHop<100)?12:13;
   mirror=p->id!=0&&p->dir>0;
 }else if(future(p->pauseTo))frame=14;
 else if(!p->id)frame=p->dir>0?(p->walking?3+step:5):(p->walking?1+step:0);
 else frame=p->dir>0?(p->walking?4-step:5):(p->walking?1+step:0);
 const Sprite *s=&all_frames[p->id][frame];
 int scale=big?2:SMALL_SCALE;
 int sw=dazed?s->w*5/4:s->w*scale,sh=dazed?s->h*5/4:s->h*scale;
 int winX=limit(p->x-sw/2,area.left,area.right-sw);
 int winY=limit(p->y-sh+hop,area.top,area.bottom-sh);
 p->spriteBox=(RECT){winX,winY,winX+sw,winY+sh};
 SpriteRender *last=&lastSprite[p->id];
 // The window retains its uploaded image even when the caption reuses the DIB.
 if(last->valid&&last->frame==frame&&last->mirror==mirror&&EqualRect(&last->box,&p->spriteBox))
   return 1;
 memset(p->out,0,W*sh*4);
 digi_win_sprite(p->out,s,0,sw,sh,mirror);
 if(!layered(p,p->win,winX,winY,sw,sh)){
   last->valid=0;
   return 0;
 }
 *last=(SpriteRender){p->spriteBox,frame,mirror,1};
 return 1;
}

static int overlap(RECT a,RECT b){
 return max(0,min(a.right,b.right)-max(a.left,b.left))*
        max(0,min(a.bottom,b.bottom)-max(a.top,b.top));
}
static int render_caption(Pet *p,RECT *occupied,int *count){
 p->buttonY=0;
 SetRectEmpty(&p->captionBox);
 if(!seen(p)||!speaking(p)){
   if(IsWindowVisible(p->caption))ShowWindow(p->caption,SW_HIDE);
   return 1;
 }
 UINT clr=p->id==2?0xff54313b:p->id==1?0xff203b60:0xff343450;
 RECT measure={0,0,W-32,0};
 HFONT prior=SelectObject(p->dc,uiFont);
 DrawTextW(p->dc,p->line,-1,&measure,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(p->dc,prior);
 int textH=limit(measure.bottom,18,100);
 int height=textH+(p->offer?49:24);
 RECT box=p->spriteBox;
 int cx=(box.left+box.right-W)/2,above=box.top-height-10,below=box.bottom+10;
 int anchor=above>=area.top+5?above:below;
 int xs[16]={cx,area.left+5,area.right-W-5};
 int ys[16]={above,below,area.top+5,area.bottom-height-5};
 int nx=3,ny=4;
 for(int j=0;j<*count;j++){
   RECT q=occupied[j];
   xs[nx++]=q.left-W-10;xs[nx++]=q.right+10;
   ys[ny++]=q.top-height-10;ys[ny++]=q.bottom+10;
 }
 int bestOverlap=0x7fffffff,bestDistance=0x7fffffff;
 for(int a=0;a<nx;a++)for(int b=0;b<ny;b++){
   int x=limit(xs[a],area.left+5,area.right-W-5);
   int y=limit(ys[b],area.top+5,area.bottom-height-5);
   RECT candidate={x,y,x+W,y+height};
   int score=0;
   for(int j=0;j<*count;j++)score+=overlap(candidate,occupied[j]);
   int distance=abs(x-cx)+abs(y-anchor);
   if(score<bestOverlap||(score==bestOverlap&&distance<bestDistance)){
     bestOverlap=score;bestDistance=distance;p->captionBox=candidate;
   }
 }
 occupied[(*count)++]=p->captionBox;
 memset(p->out,0,W*height*4);
 rect(p,0,0,W,height,0xffa9d9df,11);
 rect(p,1,1,W-2,height-2,clr,10);
 label(p,p->line,(RECT){16,10,W-16,10+textH});
 if(p->offer){
   p->buttonY=height-29;
   rect(p,14,p->buttonY,135,22,0xff455b77,5);
   rect(p,158,p->buttonY,135,22,0xff455b77,5);
   label(p,p->offer->a,(RECT){19,p->buttonY+3,144,p->buttonY+20});
   label(p,p->offer->b,(RECT){163,p->buttonY+3,288,p->buttonY+20});
 }
 int ok=layered(p,p->caption,p->captionBox.left,p->captionBox.top,W,height);
 if(ok&&!IsWindowVisible(p->caption))ShowWindow(p->caption,SW_SHOWNOACTIVATE);
 return ok;
}
static int render_captions(void){
 RECT occupied[6];int count=0,ok=1;
 for(int i=0;i<3;i++)if(seen(&pets[i]))occupied[count++]=pets[i].spriteBox;
 for(int i=0;i<3;i++)if(!render_caption(&pets[i],occupied,&count))ok=0;
 return ok;
}
static int eligible(Pet *p){return seen(p)&&!p->pressed&&!p->dragging;}
static int begin(int mask){
 if(mask<1||mask>7||!desktop_visible())return 0;
 const SceneGroup *group=&catalogs[language].groups[mask];
 return digi_win_begin(&engine,pets,area,mask,group->scenes,group->count);
}
static int next_pair(void){ return digi_win_pair(&engine,pets); }
static void scene_tick(void){ digi_win_scene_tick(&engine,pets,speaker_name()); }
static void drag_tick(Pet *p){
 if(!p->pressed)return;
 POINT q;GetCursorPos(&q);
 digi_win_drag(p,area,q.x,q.y);
 if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000)){
   int drag=p->dragging;
   p->dragging=p->pressed=0;
   if(GetCapture()==p->win)ReleaseCapture();
   if(!drag)solo(p,1);else p->pauseTo=engine.tick+1400;
 }
}
static void advance(void){
 engine.tick=GetTickCount();
 int active=desktop_visible()&&!engine.hidden;
 if(active!=engine.all_visible){
   engine.all_visible=active;
   if(!active){
     stop_scene();
     for(int i=0;i<3;i++){pets[i].line=0;pets[i].offer=0;pets[i].startHop=0;}
     engine.next_solo=engine.tick+13000;
   }
 }
 if(active&&!engine.paused){
   if(!engine.state&&!pets[0].line&&!pets[1].line&&!pets[2].line&&!future(engine.next_meeting)){
     int mask=eligible(&pets[0])&&eligible(&pets[1])&&eligible(&pets[2])&&digi_win_random(&engine,7)==0?7:next_pair();
     if(!begin(mask))engine.next_meeting=engine.tick+6000;
   }
   scene_tick();
   if(!engine.state&&!future(engine.next_solo)){
     Pet *p=&pets[digi_win_random(&engine,3)];if(eligible(p)&&!p->line)solo(p,0);
     engine.next_solo=engine.tick+18000+digi_win_random(&engine,10000);
   }
 }
 for(int i=0;i<3;i++){
   Pet *p=&pets[i];int show=active&&seen(p);
   if(!show){
     lastSprite[i].valid=0;
     if(IsWindowVisible(p->win))ShowWindow(p->win,SW_HIDE);
     if(IsWindowVisible(p->caption))ShowWindow(p->caption,SW_HIDE);
     continue;
   }
   drag_tick(p);
   if(p->line&&!future(p->until)){p->line=0;p->offer=0;}
   if(!engine.state||!(engine.scene->mask&(1<<i))){
     p->walking=!p->pressed&&!p->line&&!p->startHop&&!engine.paused&&!future(p->pauseTo);
     if(p->walking)digi_win_walk(&engine,p,area);
   }
   render(p);
   if(!IsWindowVisible(p->win))ShowWindow(p->win,SW_SHOWNOACTIVATE);
 }
 if(active)render_captions();
}
static void apply_language(Language selected){
 if(selected==language)return;
 stop_scene();
 for(int i=0;i<3;i++){
   Pet *pet=&pets[i];
   pet->line=0;
   pet->offer=0;
   pet->buttonY=0;
   pet->last=-1;
   if(IsWindowVisible(pet->caption))ShowWindow(pet->caption,SW_HIDE);
 }
 for(int i=0;i<8;i++)engine.last_scene[i]=-1;
 language=selected;
}
static HMENU build_menu(void){
 const MenuText *text=&menus[language];
 HMENU menu=CreatePopupMenu();
 if(!menu)return 0;
 HMENU languages=CreatePopupMenu();
 if(!languages){
   DestroyMenu(menu);
   return 0;
 }
 AppendMenuW(menu,MF_STRING,100,text->trio);
 AppendMenuW(menu,MF_STRING,101,text->lopmonVeemon);
 AppendMenuW(menu,MF_STRING,104,text->lopmonGrowlmon);
 AppendMenuW(menu,MF_STRING,105,text->veemonGrowlmon);
 AppendMenuW(menu,MF_SEPARATOR,0,0);
 AppendMenuW(menu,MF_STRING,102,engine.paused?text->resume:text->pause);
 AppendMenuW(menu,MF_STRING,103,engine.hidden?text->showAll:text->hideAll);
 for(int i=0;i<3;i++){
   wchar_t title[80];
   lstrcpyW(title,pets[i].hidden?text->showPet:text->hidePet);
   lstrcatW(title,names[i]);
   AppendMenuW(menu,MF_STRING,110+i,title);
 }
 for(int i=0;i<LANGUAGE_COUNT;i++)AppendMenuW(languages,MF_STRING,COMMAND_LANGUAGE+i,languageName[i]);
 CheckMenuRadioItem(languages,COMMAND_LANGUAGE,COMMAND_LANGUAGE+LANGUAGE_COUNT-1,
                    COMMAND_LANGUAGE+language,MF_BYCOMMAND);
 if(!AppendMenuW(menu,MF_POPUP,(UINT_PTR)languages,text->language)){
   DestroyMenu(languages);
   DestroyMenu(menu);
   return 0;
 }
 AppendMenuW(menu,MF_SEPARATOR,0,0);
 AppendMenuW(menu,MF_STRING,199,text->exit);
 if(engine.paused||engine.hidden||pets[0].hidden||pets[1].hidden)EnableMenuItem(menu,101,MF_BYCOMMAND|MF_GRAYED);
 if(engine.paused||engine.hidden||pets[0].hidden||pets[2].hidden)EnableMenuItem(menu,104,MF_BYCOMMAND|MF_GRAYED);
 if(engine.paused||engine.hidden||pets[1].hidden||pets[2].hidden)EnableMenuItem(menu,105,MF_BYCOMMAND|MF_GRAYED);
 if(engine.paused||engine.hidden||pets[0].hidden||pets[1].hidden||pets[2].hidden)EnableMenuItem(menu,100,MF_BYCOMMAND|MF_GRAYED);
 return menu;
}
static int run_menu_command(int cmd,const wchar_t *path,DWORD options){
 if(cmd>=COMMAND_LANGUAGE&&cmd<COMMAND_LANGUAGE+LANGUAGE_COUNT){
   Language selected=(Language)(cmd-COMMAND_LANGUAGE);
   if(selected==language)return 1;
   if(!save_language(path,options,selected))return 0;
   apply_language(selected);
   return 1;
 }
 if(cmd==100||cmd==101||cmd==104||cmd==105){
   stop_scene();
   menuOpen=1;
   begin(cmd==100?7:cmd==101?3:cmd==104?5:6);
   menuOpen=0;
 }
 else if(cmd==102){
   engine.paused=!engine.paused;if(engine.paused){
     stop_scene();
     for(int i=0;i<3;i++){pets[i].line=0;pets[i].offer=0;}
   }
 }
 else if(cmd==103){engine.hidden=!engine.hidden;if(engine.hidden)stop_scene();}
 else if(cmd>=110&&cmd<=112){
   Pet *p=&pets[cmd-110];
   if(engine.state&&(engine.scene->mask&(1<<p->id)))stop_scene();
   p->hidden=!p->hidden;p->line=0;p->offer=0;
 }
 else if(cmd==199)DestroyWindow(control);
 return 1;
}
static void popup(void){
 POINT point;
 GetCursorPos(&point);
 HMENU menu=build_menu();
 if(!menu)return;
 SetForegroundWindow(control);
 menuOpen=1;
 int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,0,control,0);
 menuOpen=0;
 PostMessageW(control,WM_NULL,0,0);
 DestroyMenu(menu);
 engine.tick=GetTickCount();
 if(!run_menu_command(command,settingsPath,REG_OPTION_NON_VOLATILE))
   MessageBoxW(control,menus[language].saveFailed,L"DigiFriends",MB_OK|MB_ICONWARNING);
}
static void add_tray(void){
 if(trayShown)Shell_NotifyIconW(NIM_DELETE,&tray);
 trayShown=Shell_NotifyIconW(NIM_ADD,&tray);
}
static LRESULT CALLBACK handler(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 Pet *p=(Pet*)GetWindowLongPtrW(w,GWLP_USERDATA);
 if(msg==WM_NCCREATE){SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);return TRUE;}
 if(w==control){
   if(msg==WM_TIMER){advance();return 0;}
   if(taskbarCreated&&msg==taskbarCreated){add_tray();return 0;}
   if(msg==TRAY){
     if(lp==WM_RBUTTONUP)popup();
     else if(lp==WM_LBUTTONUP){engine.hidden=!engine.hidden;if(engine.hidden)stop_scene();advance();}
     return 0;
   }
   if(msg==WM_DISPLAYCHANGE||msg==WM_SETTINGCHANGE){refresh_area();return 0;}
   if(msg==WM_DESTROY){KillTimer(w,TIMER);if(trayShown)Shell_NotifyIconW(NIM_DELETE,&tray);PostQuitMessage(0);return 0;}
 }
 if(p){
   if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
   if(msg==WM_RBUTTONUP){popup();return 0;}
   if(msg==WM_LBUTTONDOWN){
     const int y=GET_Y_LPARAM(lp),x=GET_X_LPARAM(lp);
     if(engine.paused)return 0;
     if(w==p->caption){
       if(speaking(p)&&p->offer&&p->buttonY&&y>=p->buttonY&&y<p->buttonY+22&&
         ((x>=14&&x<149)||(x>=158&&x<293))){
         const Phrase *ph=p->offer;speech(p,x<149?ph->ra:ph->rb,0,4050);
       }
       return 0;
     }
     if(engine.state&&(engine.scene->mask&(1<<p->id)))stop_scene();
     p->line=0;p->offer=0;p->dazed=0;p->pauseTo=0;
     POINT q;GetCursorPos(&q);
     p->xOrigin=q.x;p->yOrigin=q.y;p->dragx=q.x-p->x;p->dragy=q.y-p->y;
     p->pressed=1;SetCapture(w);return 0;
   }
   if(msg==WM_MOUSEMOVE&&p->pressed){
     POINT q;GetCursorPos(&q);
     digi_win_drag(p,area,q.x,q.y);
     return 0;
   }
   if(msg==WM_LBUTTONUP&&p->pressed){
     int drag=p->dragging;p->pressed=p->dragging=0;ReleaseCapture();
     if(!drag)solo(p,1);else p->pauseTo=engine.tick+1400;
     return 0;
   }
   if(msg==WM_CAPTURECHANGED){p->pressed=p->dragging=0;return 0;}
 }
 return DefWindowProcW(w,msg,wp,lp);
}
static int test_menu(Language selected){
 HMENU menu=build_menu();
 if(!menu)return 0;
 HMENU submenu=0;
 wchar_t label[80];
 const MenuText *text=&menus[selected];
 int valid=GetMenuStringW(menu,102,label,80,MF_BYCOMMAND)>0&&wcscmp(label,text->pause)==0;
 for(int i=0;i<GetMenuItemCount(menu);i++){
   submenu=GetSubMenu(menu,i);
   if(submenu){
     valid=valid&&GetMenuStringW(menu,i,label,80,MF_BYPOSITION)>0&&wcscmp(label,text->language)==0;
     break;
   }
 }
 for(int i=0;valid&&submenu&&i<LANGUAGE_COUNT;i++){
   UINT command=COMMAND_LANGUAGE+i;
   UINT state=GetMenuState(submenu,command,MF_BYCOMMAND);
   valid=state!=(UINT)-1&&!!(state&MF_CHECKED)==(i==(int)selected)
     &&GetMenuStringW(submenu,command,label,80,MF_BYCOMMAND)>0&&wcscmp(label,languageName[i])==0;
 }
 DestroyMenu(menu);
 return valid&&submenu!=0;
}
static int test_language_settings(int keep,int reopen){
 // The normal preference is never read or written by this test.
 wchar_t path[90];
 DWORD options=REG_OPTION_NON_VOLATILE;
 if(keep||reopen)lstrcpyW(path,L"Software\\DigiFriends-SelfTest");
 else{
   swprintf(path,sizeof path/sizeof *path,L"Software\\DigiFriends-SelfTest-%lu",GetCurrentProcessId());
   options=REG_OPTION_VOLATILE;
 }
 if(!reopen)RegDeleteKeyW(HKEY_CURRENT_USER,path);
 int result=0;
 if(load_language(path)!=(reopen?SPANISH:PORTUGUESE))result=54;
 // Try each locale, including return to Portuguese, through the menu dispatcher.
 const Language sequence[]={ENGLISH,PORTUGUESE,SPANISH};
 for(size_t i=0;!result&&i<sizeof sequence/sizeof *sequence;i++){
   Language selected=sequence[i];
   if(!begin(7)){result=55;break;}
   speech(&pets[0],L"Existing caption",0,10000);
   if(!run_menu_command(COMMAND_LANGUAGE+selected,path,options)||load_language(path)!=selected){
     result=56;
     break;
   }
   if(language!=selected||engine.state||engine.scene||!test_menu(selected)){
     result=57;
     break;
   }
   for(int pet=0;pet<3;pet++){
     Pet *actor=&pets[pet];
     if(actor->line||actor->offer||actor->last!=-1){result=58;break;}
     solo(actor,0);
     const Phrase *expected=&catalogs[selected].phrases[pet][actor->last];
     if(actor->offer!=(expected->a?expected:0)||!actor->line){result=59;break;}
     wchar_t actual[384];
     lstrcpyW(actual,actor->line);
     speech(actor,expected->text,0,4600);
     if(wcscmp(actual,actor->line)){result=60;break;}
   }
   if(result)break;
   for(int group=3;group<=7;group++){
     const SceneGroup *pool=&catalogs[selected].groups[group];
     if(!pool->count)continue;
     if(!begin(group)||engine.scene!=&pool->scenes[engine.last_scene[group]]){result=61;break;}
     engine.state=2;
     engine.next_beat=engine.tick;
     scene_tick();
     if(!pets[engine.scene->who[0]].line){result=62;break;}
     stop_scene();
   }
 }
 if(!keep||result)RegDeleteKeyW(HKEY_CURRENT_USER,path);
 return result;
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE old,LPSTR args,int show){
 (void)old;(void)show;
 const int test=strstr(args,"--self-test")!=0;
 const int keepLanguageTest=!strcmp(args,"--self-test-language-save");
 const int reopenLanguageTest=!strcmp(args,"--self-test-language-reopen");
 preview=test;
 // Hold the old mutex too so either version started first blocks duplicates.
 legacyLock=CreateMutexW(0,FALSE,test?L"Local\\DigibobosTest":L"Local\\DigibobosDesktop");
 if(!legacyLock||GetLastError()==ERROR_ALREADY_EXISTS){if(legacyLock)CloseHandle(legacyLock);return test?20:0;}
 lock=CreateMutexW(0,FALSE,test?L"Local\\DigiFriendsTest":L"Local\\DigiFriendsDesktop");
 if(!lock||GetLastError()==ERROR_ALREADY_EXISTS){if(lock)CloseHandle(lock);CloseHandle(legacyLock);return test?20:0;}
 SetProcessDPIAware();
 instance=h;
 DWORD initial=GetTickCount();
 digi_win_init(&engine,initial^GetCurrentProcessId(),initial);
 DWORD nameSize=(DWORD)(sizeof username/sizeof *username);
 if(!GetUserNameW(username,&nameSize))username[0]=0;
 if(!test)language=load_language(settingsPath);
 for(int i=0;i<3;i++)pets[i].last=-1;
 WNDCLASSW c={0};c.lpfnWndProc=handler;c.hInstance=h;c.hCursor=LoadCursorW(0,IDC_ARROW);c.lpszClassName=L"DigiFriendsPet";
 if(!RegisterClassW(&c))return 21;
 control=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,L"DigiFriends",WS_POPUP,0,0,1,1,0,0,h,0);
 if(!control)return 22;
 registered=1;
 uiFont=CreateFontW(-14,0,0,0,FW_SEMIBOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 refresh_area();
 BITMAPINFO b={0};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=W;b.bmiHeader.biHeight=-H;
 b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
 for(int i=0;i<3;i++){
   Pet *p=&pets[i];p->id=i;p->x=area.left+(area.right-area.left)*(i+2)/6;
   p->y=area.bottom-90-i*51;p->ty=p->y;p->dir=i%2?-1:1;
   p->dc=CreateCompatibleDC(0);p->bmp=CreateDIBSection(p->dc,&b,DIB_RGB_COLORS,(void**)&p->out,0,0);
   if(!p->dc||!p->bmp||!p->out)return 23;
   p->old=SelectObject(p->dc,p->bmp);
   p->win=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,names[i],
     WS_POPUP,p->x-W/2,p->y-BASE,W,H,0,0,h,p);
   p->caption=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,names[i],
     WS_POPUP,0,0,W,1,0,0,h,p);
   if(!p->win||!p->caption)return 24;
 }
 taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
 tray.cbSize=sizeof tray;tray.hWnd=control;tray.uID=1;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
 tray.uCallbackMessage=TRAY;tray.hIcon=LoadIconW(h,MAKEINTRESOURCEW(1));
 if(!tray.hIcon)tray.hIcon=LoadIconW(0,IDI_APPLICATION);
 lstrcpyW(tray.szTip,L"DigiFriends");if(!test)add_tray();
 engine.next_solo=engine.tick+8500;engine.next_meeting=engine.tick+14000;
 int result=0;
 if(test){
   // Reject a corrupt embedded frame or an uncleared chroma-key background.
   for(int p=0;p<3;p++)for(int f=0;f<20;f++) {
     const Sprite *s=&all_frames[p][f];
     int foreground=0, transparent=0;
     if(!s->px||s->w<1||s->h<1) return 31;
     for(int j=0;j<s->w*s->h;j++) {
       unsigned int v=s->px[j];
       if((v>>24)==0)transparent++;
       else {
         foreground++;
         if(p && (v>>24)==255 && ((v>>16)&255)<=7 &&
              ((v>>8)&255)>=252 && (v&255)<=3) return 32;
       }
     }
     if(!foreground||!transparent)return 33;
   }
   DWORD sim=engine.tick;
   for(int mask=3;mask<=7;mask++)if(catalogs[language].groups[mask].count){
     engine.tick=sim+=45000;
     if(!begin(mask)||engine.scene->mask!=mask)return 25;
     int reached=0,talkers=0;
     for(int f=0;f<1200;f++){
       engine.tick=sim+f*36;
       scene_tick();
       for(int j=0;j<3;j++){
         if(pets[j].line)talkers|=1<<j;
         if((f%5==0||engine.state==3)&&!render(&pets[j]))return 30;
       }
       if(engine.state==3)reached=1;
       if(reached&&!engine.state)break;
     }
     if(!reached||engine.state||talkers!=mask)return 26;
   }
   const Phrase testOffer={L"Teste",L"Sim",L"Não",L"Primeira",L"Segunda"};
   for(int i=0;i<3;i++){
     Pet *p=&pets[i];p->x=area.left+(area.right-area.left)/2+(i-1)*107;
     p->y=area.bottom-63;p->dazed=0;p->pauseTo=0;p->startHop=0;
     LPARAM point=MAKELPARAM(8,8);
     handler(p->win,WM_LBUTTONDOWN,0,point);
     if(!p->pressed)return 42;
     handler(p->win,WM_LBUTTONUP,0,point);
     if(!p->line)return 43;
     p->startHop=0;
     speech(p,testOffer.text,&testOffer,10000);
     if(!render(p)||!portrait(p))return 44;
     // A cache hit leaves the shared sprite/caption DIB alone; a forced miss repaints it.
     p->out[W-1]=0xdeadbeefu;
     if(!render(p)||p->out[W-1]!=0xdeadbeefu)return 63;
     lastSprite[i].valid=0;
     if(!render(p)||p->out[W-1]!=0)return 64;
   }
   if(!render_captions())return 45;
   for(int i=0;i<3;i++){
     Pet *p=&pets[i];
     if(!IsWindowVisible(p->caption)||!p->buttonY)return 46;
     for(int j=0;j<3;j++)if(overlap(p->captionBox,pets[j].spriteBox))return 47;
     for(int j=0;j<i;j++)if(overlap(p->captionBox,pets[j].captionBox))return 48;
   }
   handler(pets[2].caption,WM_LBUTTONDOWN,0,MAKELPARAM(170,pets[2].buttonY+5));
   if(wcscmp(pets[2].line,L"Segunda")||pets[0].offer!=&testOffer||pets[1].offer!=&testOffer)return 49;
   int variations=0;
   engine.used_attention[3]=0;
   for(int i=0;i<4;i++){
     if(!begin(3))return 50;
     variations|=1<<engine.attention;
     engine.state=2;engine.next_beat=engine.tick;
     scene_tick();
     for(int j=0;j<2;j++)if(!!portrait(&pets[j])!=!!(pets[j].line||(engine.attention&(1<<j))))return 51;
     if(!pets[2].line)return 52;
     stop_scene();
   }
   if(variations!=15)return 53;
   pets[2].line=0;
   int pairSet=0;
   for(int i=0;i<3;i++)pairSet|=1<<next_pair();
   if(pairSet!=((1<<3)|(1<<5)|(1<<6)))return 34;
   speech(&pets[0],L"Oi, {usuario}!",0,4000);
   if(!wcsstr(pets[0].line,speaker_name())||wcsstr(pets[0].line,L"{usuario}"))return 35;
   pets[0].line=0;
   if(!result) {Pet *p=&pets[1];solo(p,1);render(p);if(!p->line||!p->startHop)result=27;}
   if(!result)result=test_language_settings(keepLanguageTest,reopenLanguageTest);
   DestroyWindow(control);
 }else{
   if(!SetTimer(control,TIMER,36,0))return 28;
   MSG m; int v;while((v=GetMessageW(&m,0,0,0))>0){TranslateMessage(&m);DispatchMessageW(&m);}
   if(v<0)result=29;
 }
 for(int i=0;i<3;i++){Pet *p=&pets[i];DestroyWindow(p->caption);DestroyWindow(p->win);SelectObject(p->dc,p->old);DeleteObject(p->bmp);DeleteDC(p->dc);}
 if(uiFont)DeleteObject(uiFont);
 if(registered)UnregisterClassW(c.lpszClassName,instance);
 CloseHandle(lock);
 CloseHandle(legacyLock);
 return result;
}
