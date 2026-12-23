#pragma once
#include <fstream>
#include "audio_output.h"
static int menuKey(SDL_Scancode code){
 switch(code){
 case SDL_SCANCODE_UP:return 1;case SDL_SCANCODE_DOWN:return 2;
 case SDL_SCANCODE_LEFT:return 4;case SDL_SCANCODE_RIGHT:return 8;
 case SDL_SCANCODE_Z:case SDL_SCANCODE_SPACE:return 64;
 case SDL_SCANCODE_X:case SDL_SCANCODE_BACKSPACE:return 32;
 default:return 0;
 }
}
static int menuButton(int code){
 switch(code){
 case SDL_CONTROLLER_BUTTON_DPAD_UP:return 1;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return 2;
 case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return 4;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return 8;
 case SDL_CONTROLLER_BUTTON_A:return 64;case SDL_CONTROLLER_BUTTON_B:return 32;
 default:return 0;
 }
}
static void readSettings(std::istream& in){
 using guide::full;using guide::vsync;
 GameSide side=GameSide::Left;
 std::string line;
 while(std::getline(in,line)){
   if(line.starts_with("language="))lang::select(line.substr(9));
   if(line=="wink=1"||line=="wink=0")extras::wink=line.back()=='1';
   if(line=="archive_music=1"||line=="archive_music=0")archivePC::extraMusic=line.back()=='1';
   if(line=="archive_option=1"||line=="archive_option=0")archivePC::generator=line.back()=='1';
   if(line=="archive_lives=1"||line=="archive_lives=0")archivePC::extraLives=line.back()=='1';
   if(line=="pickup_guide=1")guide::enabled=true;
   if(line=="entry_warnings=1"||line=="entry_warnings=0")alerts::enabled=line.back()=='1';
   if(line=="focus_move=1"||line=="focus_move=0")flight::focusMove=line.back()=='1';
   if(line=="option_select=1"||line=="option_select=0")flight::optionSelect=line.back()=='1';
   if(line=="quick_advance=1"||line=="quick_advance=0")guide::quickAdvance=line.back()=='1';
   if(line=="hitbox_view=1")collision::show=collision::Outline;
   if(line=="hitbox_view=2")collision::show=collision::Filled;
   if(line=="small_hitbox=1")collision::small=true;
   if(line=="game_side=right")side=GameSide::Right;
   if(line=="game_side=off")side=GameSide::Off;
   if(line=="game_side=left")side=GameSide::Left;
   if(line.starts_with("hud="))hudMode=std::clamp(atoi(line.c_str()+4),0,2);
   if(line.starts_with("map_zoom="))mapZoom=std::clamp(atoi(line.c_str()+9),0,5);
   if(line=="fullscreen=1")full=1;
   if(line=="vsync=0")vsync=0;
   if(line.starts_with("volume="))audio.volume=std::clamp(atoi(line.c_str()+7),0,100);
   auto read=[&](std::string_view key,int& value,int maximum){
    if(line.starts_with(key))value=std::clamp(atoi(line.c_str()+key.size()),0,maximum);
   };
   read("scanlines=",crt::scan,2);read("scan_strength=",crt::strength,100);
   if(line.starts_with("background_opacity=")){
    for(int percent:{0,25,50,75,100})if(line=="background_opacity="+std::to_string(percent))backgroundOpacity=percent;
   }
   read("phosphor=",crt::mask,2);read("curvature=",crt::curve,2);
   if(line=="soundtrack=big_band")audio.music.enabled=audio.music.available();
   if(line=="soundtrack=x68000")audio.music.enabled=false;
   read("music_volume=",audio.music.volume,100);read("sfx_volume=",audio.music.fxVolume,100);
   read("audio_profile=",audio.profile,Audio::ProfileCount-1);
   read("fm_volume=",audio.fmVolume,100);read("adpcm_volume=",audio.adpcmVolume,100);
 }
 archivePC::extraLives&=extras::wink;
 setGameSide(side);
}
static void writeSettings(std::ostream& cfg){
 cfg<<"language="<<lang::catalogs[lang::index].code<<"\ngame_side="<<(centered()?"off":gameSide==GameSide::Right?"right":"left")<<"\npickup_guide="<<guide::enabled
    <<"\narchive_music="<<archivePC::extraMusic<<"\narchive_option="<<archivePC::generator
    <<"\narchive_lives="<<(extras::wink&&archivePC::extraLives)
    <<"\nwink="<<extras::wink<<"\nhitbox_view="<<int(collision::show)<<"\nsmall_hitbox="<<collision::small
    <<"\nhud="<<hudMode<<"\nmap_zoom="<<mapZoom<<"\nfullscreen="<<guide::full<<"\nvsync="<<guide::vsync
    <<"\nscanlines="<<crt::scan<<"\nscan_strength="<<crt::strength<<"\nphosphor="<<crt::mask<<"\ncurvature="<<crt::curve
    <<"\nfocus_move="<<flight::focusMove<<"\noption_select="<<flight::optionSelect
    <<"\nentry_warnings="<<alerts::enabled<<"\nquick_advance="<<guide::quickAdvance<<"\nbackground_opacity="<<backgroundOpacity<<"\nvolume="<<audio.volume<<"\naudio_profile="<<audio.profile
    <<"\nsoundtrack="<<(audio.music.enabled?"big_band":"x68000")
    <<"\nmusic_volume="<<audio.music.volume<<"\nsfx_volume="<<audio.music.fxVolume
    <<"\nfm_volume="<<audio.fmVolume<<"\nadpcm_volume="<<audio.adpcmVolume<<"\n";
}
static int play(int smoke){
 SDL_SetMainReady();
 if(smoke)SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER))stop(SDL_GetError());
 SDL_InitSubSystem(SDL_INIT_AUDIO);
 using guide::full;using guide::vsync;
 // A fresh installation starts in English regardless of the Windows locale.
 lang::select("en");
 if(!smoke){std::ifstream in("display.ini");readSettings(in);}
 crt::Screen screen;
 SDL_Window *window=SDL_CreateWindow("Naious",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1152,648,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|(full?SDL_WINDOW_FULLSCREEN_DESKTOP:0)|(smoke?SDL_WINDOW_HIDDEN:0));
 if(!window)stop(SDL_GetError());
 auto render=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|(vsync?SDL_RENDERER_PRESENTVSYNC:0));
 if(!render)render=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
 if(!render)stop(SDL_GetError());
 auto texture=SDL_CreateTexture(render,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
 if(!texture)stop(SDL_GetError());
 auto bezel=SDL_CreateTexture(render,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,cabinet::CW,cabinet::CH);
 if(!bezel)stop(SDL_GetError());
 SDL_SetTextureScaleMode(bezel,SDL_ScaleModeLinear);
 auto help=SDL_CreateTexture(render,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,cabinet::GW,cabinet::GH);
 if(!help)stop(SDL_GetError());
 SDL_SetTextureBlendMode(help,SDL_BLENDMODE_BLEND);
 SDL_SetTextureScaleMode(help,SDL_ScaleModeLinear);
 SDL_ShowCursor(SDL_DISABLE);
 SDL_AudioSpec format{},device{};format.freq=48000;format.channels=2;format.format=AUDIO_S16SYS;format.samples=512;
 auto dev=SDL_OpenAudioDevice(nullptr,0,&format,&device,SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
 AudioOutput output;
 if(dev){output.configure(device.freq);audio.enablePreview();}
 SDL_GameController* pad=nullptr;
 int stickDir=0,previousButtons=0,waitRelease=0,pauseHeld=0,repeat=0;
 guide::padPrompts=pad!=nullptr;
 bool lt=false,rt=false;
 timeline::Buffer rewindBuffer;
 bool running=true,paused=false,focused=true,lastStart=false;
 bool menuCaption=false;
 auto title=[&](){
  menuCaption=menuPage()!=Outside;
  if(lang::index){
   string s="Naious   |   ";
   if(ranked::screen!=ranked::Closed)s+=lang::tr("EXTRA MODES");
   else if(movies::playing())s+=lang::tr(movies::deck()?(movies::recording()?"RECORDING MODE":"REPLAY"):overlay==Ending?"ENDING":"OPENING")+(movies::recording()?"   [Esc] ":"   [Enter] ")+lang::tr(movies::recording()?"SAVE":movies::deck()?"BACK":"SKIP");
   else if(extras::opened)s+=lang::tr("EXTRAS");
   else if(menuCaption)s+=lang::tr(menuPage()==Config?"CONFIGURATION":"MAIN MENU");
   else s+=lang::tr(paused?"PAUSED":cheats::originalPaused()?"ORIGINAL PAUSE":"[Esc] ") + (paused||cheats::originalPaused()?"":lang::tr("PAUSE"));
   s+="   [F11] "+lang::tr("FULLSCREEN");
   SDL_SetWindowTitle(window,s.c_str());return;
  }
  if(ranked::screen!=ranked::Closed){
   SDL_SetWindowTitle(window,"Naious   |   Extra Modes");return;
  }
  if(movies::playing()){
   SDL_SetWindowTitle(window,movies::deck()?(movies::recording()?"Naious   |   Recording    [Esc] Save and exit":"Naious   |   Replay    [Enter] Back"):overlay==Ending?"Naious   |   Ending    [Enter] Skip    [F11] Fullscreen":
                                            "Naious   |   Opening    [Enter] Skip    [F11] Fullscreen");
   return;
  }
  std::string s="Naious   |   ";
  s+=centered()?"Game centered":gameSide==GameSide::Right?"Game right":"Game left";
  s+="   |   [F2] Side";
  if(!centered())s+="    [F4] "+std::string(cabinet::modes[hudMode]);
  if(cheats::originalPaused())s+="    X68000 PAUSE";
  else if(paused)s+="    [Q] [E] Tabs";
  else if(!menuCaption){
   if(extras::rewindEnabled())s+="    [R] Rewind";
   if(!centered())s+="    [E] Map "+std::to_string(1<<mapZoom)+"x";
  }
  s+="    [F11] Fullscreen";
  if(!menuCaption&&!cheats::originalPaused())s+="    [Esc] / [P] Pause";
  if(!dev)s+="   |   No audio device";
  if(paused)s+="   |   PAUSED";
  SDL_SetWindowTitle(window,s.c_str());
 };
 title();
 double target=SDL_GetPerformanceCounter(),hz=SDL_GetPerformanceFrequency();
 while(running){
  bool optionTap=false,extrasTap=false,pauseKey=false,removeTap=false,saveTap=false;
  auto previousScreen=ranked::screen;
  bool challenge=previousScreen!=ranked::Closed;
  bool challengePause=false,challengeBack=false,challengeEnter=false;
  bool original=cheats::originalPaused();
  bool inExtras=extras::opened||extras::focused;
  bool wasPaused=paused,wasListening=audio.listening,wasBand=audio.music.enabled,skipTap=false;
  int taps=0,tabMove=0,oldFull=full,oldVsync=vsync;
  SDL_Event ev;
  while(SDL_PollEvent(&ev)){
   if(ev.type==SDL_QUIT)running=false;
   if(ev.type==SDL_MOUSEWHEEL&&extras::opened&&extras::section==extras::Creators){
    int dir=ev.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?1:-1;
    extras::creators::move(dir*std::clamp(ev.wheel.y,-20,20)*72);
   }
   if(ev.type==SDL_CONTROLLERDEVICEADDED&&!pad){
    pad=SDL_GameControllerOpen(ev.cdevice.which);
    if(pad)guide::padPrompts=true;
   }
   if(ev.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&!SDL_GameControllerGetAttached(pad)){SDL_GameControllerClose(pad);pad=nullptr;lt=rt=false;guide::padPrompts=false;}
   if(ev.type==SDL_WINDOWEVENT&&!smoke){
    if(ev.window.event==SDL_WINDOWEVENT_FOCUS_LOST)focused=false;
    if(ev.window.event==SDL_WINDOWEVENT_FOCUS_GAINED)focused=true;
   }
   if(ev.type==SDL_CONTROLLERBUTTONDOWN&&pad&&ev.cbutton.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)))
   {
    guide::padPrompts=true;
    taps|=menuButton(ev.cbutton.button);
    if(challenge){
     if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_START||ev.cbutton.button==SDL_CONTROLLER_BUTTON_BACK)challengePause=true;
     continue;
    }
    if(movies::playing()){
     if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_START){taps|=64;saveTap=true;}
     continue;
    }
    if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_RIGHTSTICK&&!paused&&!inExtras)removeTap=true;
    if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_X)extrasTap=true;
    if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_BACK&&!wasPaused&&
       (original||(cheats::inRun()&&!rw(0x75b70))))pauseKey=true;
    if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_LEFTSHOULDER)tabMove=-1;
    if(ev.cbutton.button==SDL_CONTROLLER_BUTTON_RIGHTSHOULDER){
     if(paused||extras::opened||extras::title())tabMove=1;else optionTap=true;
    }
    if(!inExtras&&ev.cbutton.button==SDL_CONTROLLER_BUTTON_Y){cycleHud();title();}
   }
   if(ev.type==SDL_CONTROLLERAXISMOTION&&pad&&ev.caxis.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))){
    int id=ev.caxis.axis;
    if((id==SDL_CONTROLLER_AXIS_LEFTX||id==SDL_CONTROLLER_AXIS_LEFTY)&&abs(int(ev.caxis.value))>=18000)
     guide::padPrompts=true;
    if(id==SDL_CONTROLLER_AXIS_TRIGGERLEFT||id==SDL_CONTROLLER_AXIS_TRIGGERRIGHT){
     bool left=id==SDL_CONTROLLER_AXIS_TRIGGERLEFT;
     bool& held=left?lt:rt;
     if(!held&&ev.caxis.value>16000){
      guide::padPrompts=true;
      held=true;
      if(!challenge&&!left&&!centered()&&!inExtras&&!movies::playing()){mapZoom=(mapZoom+1)%6;title();}
     }else if(ev.caxis.value<7000)held=false;
    }
   }
   if(ev.type==SDL_KEYDOWN&&!ev.key.repeat){
    guide::padPrompts=false;
    auto key=ev.key.keysym.sym;
    bool enter=key==SDLK_RETURN||key==SDLK_KP_ENTER;
    if(ev.key.keysym.mod&KMOD_ALT){
     if(enter){full=!full;title();}
     continue;
    }
    if(challenge){
     if(key==SDLK_F11){full=!full;continue;}
     if(key==SDLK_ESCAPE){challengeBack=true;continue;}
     if(enter){challengeEnter=true;continue;}
     if(previousScreen==ranked::Names){
      if(key>=SDLK_a&&key<=SDLK_z)ranked::typed(char(key-SDLK_a+'A'));
      if((key>=SDLK_0&&key<=SDLK_9)||key==SDLK_MINUS||key==SDLK_PERIOD)ranked::typed(char(key));
      if(key==SDLK_BACKSPACE)ranked::typed('\b');
      taps|=menuKey(ev.key.keysym.scancode)&15;
     }else{
      if(key==SDLK_p||key==SDLK_PAUSE)challengePause=true;
      taps|=menuKey(ev.key.keysym.scancode);
     }
     continue;
    }
    taps|=menuKey(ev.key.keysym.scancode);
    if(movies::playing()){
     if(enter)taps|=64;
     if(key==SDLK_ESCAPE){taps|=32;saveTap=true;}
     if(key==SDLK_F11)full=!full;
     if(key==SDLK_MINUS||key==SDLK_EQUALS)audio.volume=std::clamp(audio.volume+(key==SDLK_MINUS?-5:5),0,100);
     continue;
    }
    if(key==SDLK_TAB)extrasTap=true;
    if(inExtras){
     if(extras::opened&&extras::section==extras::Creators){
      using namespace extras::creators;
      if(key==SDLK_HOME)scroll=0;
      if(key==SDLK_END)scroll=article().limit;
      if(key==SDLK_PAGEUP||key==SDLK_PAGEDOWN)move((key==SDLK_PAGEUP?-1:1)*(span-lineHeight));
     }
     if(enter)taps|=64;
     if(key==SDLK_ESCAPE)taps|=32;
     if(key==SDLK_q||key==SDLK_e)tabMove=key==SDLK_q?-1:1;
     if(key==SDLK_F11)full=!full;
     continue;
    }
    // Confirm once. A held Enter must never become fire after a transition.
    if(enter){
     if(paused||menuPage()!=Outside)taps|=64;
     else if(!cheats::playing&&!cheats::loading&&!gameplay())skipTap=true;
    }
    if(key==SDLK_ESCAPE&&!original){
     if(paused||menuPage()==Config)taps|=32;
     else if(menuPage()==Outside)paused=true;
    }
    if(key==SDLK_v&&!paused)removeTap=true;
    if(key==SDLK_c&&!paused)optionTap=true;
    if(key==SDLK_F11)full=!full;
    if(key==SDLK_F4)cycleHud();
    if(key==SDLK_q||key==SDLK_e){
     int dir=key==SDLK_q?-1:1;
     if(paused||extras::title())tabMove=dir;else if(key==SDLK_e&&!centered())mapZoom=(mapZoom+1)%6;
    }
    if(key==SDLK_F2)cycleSide();
    if(!original&&(key==SDLK_p||key==SDLK_PAUSE)&&menuPage()==Outside)paused=!paused;
    if(key==SDLK_F3)vsync=!vsync;
    if(key==SDLK_MINUS||key==SDLK_EQUALS)audio.volume=std::clamp(audio.volume+(key==SDLK_MINUS?-5:5),0,100);
    title();
   }
  }
  extras::device=extras::identify(pad);
  auto key=SDL_GetKeyboardState(nullptr);
  if(!challenge&&focused&&extras::title()&&!extras::opened&&!extras::wink&&
     (key[SDL_SCANCODE_LCTRL]||key[SDL_SCANCODE_RCTRL])&&key[SDL_SCANCODE_W]&&
     key[SDL_SCANCODE_I]&&key[SDL_SCANCODE_N]&&key[SDL_SCANCODE_K]){
   extras::setWink(true);ww(0x3fda0,0);
  }
  auto btn=[&](SDL_GameControllerButton b){return pad&&SDL_GameControllerGetButton(pad,b);};
  int x=pad?SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX):0;
  int y=pad?SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY):0;
  buttons=0;
  if(key[SDL_SCANCODE_UP]||btn(SDL_CONTROLLER_BUTTON_DPAD_UP))buttons|=1;
  if(key[SDL_SCANCODE_DOWN]||btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN))buttons|=2;
  if(key[SDL_SCANCODE_LEFT]||btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT))buttons|=4;
  if(key[SDL_SCANCODE_RIGHT]||btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT))buttons|=8;
  if(paused||(challenge&&!ranked::running())||menuPage()!=Outside){
   // A resting thumb must not compete with the digital pad. A tilted
   // stick holds one direction until centered or deliberately reversed.
   int axis=stickDir&3?y:x;
   if(stickDir&&((stickDir&5)?axis>-8500:axis<8500))stickDir=0;
   if(!stickDir&&std::max(abs(x),abs(y))>=18000)
    stickDir=abs(y)>=abs(x)?(y<0?1:2):(x<0?4:8);
   if(!(buttons&15)&&!(taps&15))buttons|=stickDir;
  }else{
   stickDir=0;
   buttons|=(y<-12000?1:y>12000?2:0)|(x<-12000?4:x>12000?8:0);
  }
  if((previousScreen!=ranked::Names&&(key[SDL_SCANCODE_Z]||key[SDL_SCANCODE_SPACE]))||skipTap||btn(SDL_CONTROLLER_BUTTON_A))buttons|=64;
  if((previousScreen!=ranked::Names&&key[SDL_SCANCODE_X])||btn(SDL_CONTROLLER_BUTTON_B))buttons|=32;
  if(pauseKey){
   // A held shot or direction must not instantly dismiss the native pause.
   paused=false;pauseHeld=buttons;taps=0;
  }else if(!original)pauseHeld=0;
  else buttons|=taps; // Also honour a fresh tap shorter than a frame.
  pauseHeld&=buttons;
  buttons&=~pauseHeld;
  bool start=btn(SDL_CONTROLLER_BUTTON_START);
  if(!challenge&&start&&!lastStart&&!original&&!pauseKey){
   if(movies::recording())saveTap=true;
   if(!paused&&(movies::playing()||menuPage()!=Outside))buttons|=64;
   else{paused=!paused;title();}
  }lastStart=start;
  waitRelease&=buttons;
  buttons&=~waitRelease;taps&=~waitRelease;
  int pressed=taps|(buttons&~previousButtons);
  previousButtons=buttons;
  bool movieFrame=movies::playing();
  if(challenge){
   bool naming=previousScreen==ranked::Names;
   bool confirm=(pressed&64)||(!naming&&challengeEnter);
   bool back=challengeBack||(previousScreen!=ranked::Play&&(pressed&32));
   if(guide::runPause()&&guide::slider()&&(buttons&12)&&!(pressed&15)){
    if(++repeat>=18){pressed|=buttons&12;repeat=14;}
   }else repeat=0;
   ranked::input(pressed,confirm,back,challengePause||(naming&&challengeEnter));
   if(previousScreen==ranked::Play&&challengeEnter&&!cheats::playing)buttons|=64;
   taps=0;
  }else if(movieFrame){
   if(movies::recording()?saveTap:bool(pressed&96)){
    waitRelease|=buttons;
    if(dev)output.endPreview(dev);
    movies::finish();title();
   }
   if(!movies::recording())buttons=taps=0;
  }else if(!paused&&!wasPaused){
   int oldLanguage=lang::index;
   extras::handle(extrasTap,tabMove,pressed,taps);
   if(lang::index!=oldLanguage)title();
   if(extras::playMovie){
    extras::playMovie=false;
    waitRelease|=buttons;
    if(dev)output.endPreview(dev);
    movies::replay();title();
    buttons=taps=0;
   }
   if(extras::opened&&dev)output.pause(dev);
  }
  if(wasPaused&&paused){
   if(guide::prompt){
    if(auto action=guide::confirmChoice(pressed)){
     if(dev)output.endPreview(dev);
     rewindBuffer.clear();
     if(action==guide::TitlePrompt){
      waitRelease=buttons;
      returnToTitle();
     }else cheats::jump(cheats::stage);
     paused=false;title();
    }
   }else if(pressed&32){paused=false;title();}
   else if(tabMove){guide::changeTab(tabMove);repeat=0;}
   else{
    // Only sliders repeat. Never step through tabs or toggles on a hold.
    if(!guide::slider()||!(buttons&12)||(pressed&15))repeat=0;
    else if(++repeat>=18){pressed|=buttons&12;repeat=14;}
    guide::pauseInput(pressed);
    if(pressed&(4|8|64))title();
   }
  }
  if(wasPaused!=paused){
   guide::prompt=guide::NoPrompt;cheats::pending=cheats::fraction=0;
   if(paused){guide::changeTab(0);repeat=0;}
   else audio.listen(false);
   if(dev&&paused)output.pause(dev);
   if(!paused){buttons&=~(pressed&~15);taps=0;}
  }
  if(full!=oldFull&&SDL_SetWindowFullscreen(window,full?SDL_WINDOW_FULLSCREEN_DESKTOP:0)!=0)full=oldFull;
  if(vsync!=oldVsync&&SDL_RenderSetVSync(render,vsync)!=0)vsync=oldVsync;
  if(dev&&((wasListening&&!audio.listening)||wasBand!=audio.music.enabled))output.endPreview(dev);
  if(!focused){flight::reset();if(dev)output.pause(dev);SDL_Delay(16);target=SDL_GetPerformanceCounter();continue;}
  bool modeFrame=challenge||ranked::screen!=ranked::Closed;
  bool browsing=extras::opened;
  if(modeFrame){
   if(ranked::running()&&previousScreen==ranked::screen)ranked::advance();
   if(previousScreen!=ranked::screen){
    waitRelease|=buttons;buttons=0;
    if(dev)output.endPreview(dev);
    title();target=SDL_GetPerformanceCounter();
   }
   browsing=!ranked::running();
  }
  bool reversing=!modeFrame&&extras::rewindEnabled()&&!paused&&!original&&!pauseKey&&cheats::playing&&(lt||key[SDL_SCANCODE_R])&&
                 (rewindBuffer.depth()||cabinet::rewound);
  if(modeFrame){rewindBuffer.clear();}
  else if(reversing){
   if(!cabinet::rewound&&dev)output.endPreview(dev);
   if(rewindBuffer.stepBack())++cabinet::rewound;
  }else{
   if(cabinet::rewound){
    cabinet::rewound=0;
    cheats::pending=0;flight::cyclePending=false;
   }
   if(paused||original||pauseKey||!cheats::playing)flight::reset();
   else flight::input(btn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)||key[SDL_SCANCODE_LSHIFT]||key[SDL_SCANCODE_RSHIFT],
                      optionTap&&!wasPaused,removeTap&&!wasPaused);
   if(!paused&&!browsing){
    cheats::playFrame(taps,pauseKey);
    if(movieFrame&&movies::completed()){
     if(dev)output.endPreview(dev);
     waitRelease|=buttons;movies::finish();browsing=true;title();
    }
    if(!extras::rewindEnabled())rewindBuffer.clear();
    else if(!cheats::originalPaused())rewindBuffer.capture();
   }
  }
  if(audio.listening)audio.audition();
  if((!modeFrame||previousScreen==ranked::screen)&&!browsing&&!reversing&&(!paused||audio.listening)&&dev)output.queue(dev,smoke,target,hz);
  if(menuCaption!=(menuPage()!=Outside)||original!=cheats::originalPaused())title();
  bool modeMenu=ranked::screen!=ranked::Closed&&!ranked::running()&&!guide::runPause();
  if(!modeMenu&&!extras::opened){draw();extras::drawTitleRow();}
  SDL_Rect src{0,0,width,height};
  int ww,hh;SDL_GetRendererOutputSize(render,&ww,&hh);
  if(modeMenu)ranked::paint();else if(extras::opened)extras::paint();else cabinet::paint(paused||cheats::originalPaused());
  SDL_UpdateTexture(bezel,nullptr,cabinet::surface,cabinet::CW*4);
  double ratio=double(cabinet::CW)/cabinet::CH;
  int dw=std::min(ww,int(hh*ratio+.5)),dh=std::min(hh,int(ww/ratio+.5));
  SDL_Rect dst{(ww-dw)/2,(hh-dh)/2,dw,dh};
  int unit=std::max(1,int(std::round(dh*double(cabinet::gameH())/cabinet::CH/3)));
  int inset=(dh-unit*3)/2;
  int side=std::round(double(dw)*((cabinet::GW-cabinet::gameW())/2+12)/cabinet::CW);
  auto layoutSide=cabinet::layoutSide();
  int left=layoutSide==GameSide::Off?(dw-4*unit)/2:layoutSide==GameSide::Right?dw-side-4*unit:side;
  SDL_Rect game{dst.x+left,dst.y+inset,unit*4,unit*3};
  SDL_RenderClear(render);SDL_RenderCopy(render,bezel,nullptr,&dst);
  if(!modeMenu&&!extras::opened){
   bool showPause=paused||guide::runPause();
   bool peek=showPause&&!guide::prompt&&guide::tab==guide::Visual&&guide::selected>=0&&guide::selected<guide::rows()&&(btn(SDL_CONTROLLER_BUTTON_X)||key[SDL_SCANCODE_LSHIFT]||key[SDL_SCANCODE_RSHIFT]);
   bool menu=showPause&&!peek;
   bool layerOn=guide::render(menu);
   bool filtered=crt::active()&&screen.drawScreen(render,game,layerOn&&!menu);
   if(!filtered){
    SDL_UpdateTexture(texture,&src,pixels,width*4);
    SDL_RenderCopy(render,texture,&src,&game);
   }
   bool showLayer=guide::overlay(menu,filtered,layerOn);
   if(showLayer){
    SDL_Rect area{0,0,guide::w,guide::h};
    SDL_UpdateTexture(help,&area,guide::layer,cabinet::GW*4);
    SDL_RenderCopy(render,help,&area,&game);
   }
  }
  SDL_RenderPresent(render);
  target+=hz*Audio::block/Audio::sampleRate;double t=SDL_GetPerformanceCounter();
  if(t>target+hz*.10)target=t;
  if(target>t+hz*.002)SDL_Delay(U((target-t)*1000/hz)-1);
  while(SDL_GetPerformanceCounter()<target)SDL_Delay(0);
 }
 if(ranked::home)ranked::restore();
 if(movies::recording())movies::finish();
 if(!smoke){
  std::ofstream cfg("display.ini");writeSettings(cfg);
 }else fprintf(stderr,"SDL %d frames, audio=%d, peak=%d width=%d\n",frame,dev,audio.peak,width);
 if(dev)SDL_CloseAudioDevice(dev);if(pad)SDL_GameControllerClose(pad);
 screen.release();SDL_DestroyTexture(help);SDL_DestroyTexture(bezel);SDL_DestroyTexture(texture);SDL_DestroyRenderer(render);SDL_DestroyWindow(window);SDL_Quit();
 return 0;
}
