/* media_player.c: DirectShow media player (MediaPlayer)
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "plat.h"

/* rebuild: the music plays through the platform layer (plat_music_*: dr_mp3
   and SDL) instead of a DirectShow filter graph. The MediaPlayer object and
   its functions stay; the COM members (graph, control, event) are unused. */

/* 0x0041cf40 (constructor), 0x0041cf70 (scalar deleting destructor: made by the compiler), 0x0041cf90 (destructor) */
MediaPlayer::MediaPlayer()
{
#ifdef PIU_ORIGINAL
  CoInitialize((LPVOID)0x0);
#endif
  this->control = (IMediaControl *)0x0;
  this->event = (IMediaEvent *)0x0;
  this->graph = (IGraphBuilder *)0x0;
  this->is_open = 0;
  this->is_playing = 0;
}

MediaPlayer::~MediaPlayer()
{
#ifdef PIU_ORIGINAL
  this->control->Release();
  this->event->Release();
  this->graph->Release();
  CoUninitialize();
#else
  /* the original released the graph interfaces and called CoUninitialize */
  plat_music_stop();
#endif
}

#ifdef PIU_ORIGINAL
/* 0x0041cfc0 */
extern "C" const GUID CLSID_FilterGraph;
extern "C" const GUID IID_IGraphBuilder;
extern "C" const GUID IID_IMediaControl;
extern "C" const GUID IID_IMediaEvent;
void MediaPlayer::media_open_file(char *path)
{
  WCHAR wpath[260];
  
  if (this->is_open != 0) {
    if (this->control != 0) {
      this->control->Release();
    }
    if (this->event != 0) {
      this->event->Release();
    }
    if (this->graph != 0) {
      this->graph->Release();
    }
  }
  CoCreateInstance(CLSID_FilterGraph,(LPUNKNOWN)0x0,1,IID_IGraphBuilder,(void **)&this->graph);
  this->graph->QueryInterface(IID_IMediaControl,(void **)&this->control);
  this->graph->QueryInterface(IID_IMediaEvent,(void **)&this->event);
  MultiByteToWideChar(0,0,path,-1,wpath,260);
  if (this->graph->RenderFile(wpath,(LPCWSTR)0x0) >= 0) {
    this->is_open = 1;
    this->is_playing = 0;
    return;
  }
  this->is_open = 0;
  if (this->control != 0) {
    this->control->Release();
    this->control = 0;
  }
  if (this->event != 0) {
    this->event->Release();
    this->event = 0;
  }
  if (this->graph != 0) {
    this->graph->Release();
    this->graph = 0;
  }
  return;
}
#endif

#ifndef PIU_ORIGINAL
/* 0x0041cfc0 (this)->media_open_file(path) */
/* rebuild: media_open_memory takes the decoded MP3 itself
   (open_music_via_temp_file). The original built a DirectShow graph for the
   temporary file: CoCreateInstance(CLSID_FilterGraph) as IGraphBuilder, then
   IMediaControl and IMediaEvent, and RenderFile on the path. On success it set
   is_open = 1 and is_playing = 0; on failure it released everything and set
   is_open = 0. */
void media_open_memory(MediaPlayer *self_,const void *data,uint size)
{
  if (plat_music_open(data,size)) {
    self_->is_open = 1;
    self_->is_playing = 0;
    return;
  }
  self_->is_open = 0;
  return;
}
#endif

/* 0x0041d0d0 */
#ifdef PIU_ORIGINAL
void MediaPlayer::media_run()
{
  if (this->is_open != 0) {
    this->control->Run();
    this->is_playing = 1;
  }
  return;
}
#else
void MediaPlayer::media_run()
{
  if (this->is_open != 0) {
    plat_music_play();   /* IMediaControl::Run */
    this->is_playing = 1;
  }
  return;
}
#endif

/* 0x0041d0f0 */
#ifdef PIU_ORIGINAL
double MediaPlayer::media_get_current_position()
{
  IMediaPosition *position;
  double seconds;
  
  if (this->graph->QueryInterface(IID_IMediaPosition,(void **)&position) >= 0) {
    position->get_CurrentPosition(&seconds);
    position->Release();
  }
  return seconds;
}
#else
double MediaPlayer::media_get_current_position()
{
  /* IMediaPosition::get_CurrentPosition: seconds */
  (void)this;
  return plat_music_position();
}
#endif

/* 0x0041d130 */
int MediaPlayer::media_is_playing()
{
  return this->is_playing;
}

/* 0x0041d140 */
#ifdef PIU_ORIGINAL
int MediaPlayer::media_poll_complete_event()
{
  long evCode;
  long param1;
  long param2;
  
  if (this->event != 0) {
    if ((this->event->GetEvent(&evCode,&param1,&param2,0) >= 0) && (evCode == 1)) {
      this->is_playing = 0;
      return 0;
    }
  }
  return -1;
}
#else
int MediaPlayer::media_poll_complete_event()
{
  /* IMediaEvent::GetEvent returning EC_COMPLETE (1) */
  if (this->is_open != 0 && plat_music_take_complete()) {
    this->is_playing = 0;
    return 0;
  }
  return -1;
}
#endif

/* 0x0041d190 */
#ifdef PIU_ORIGINAL
void MediaPlayer::media_stop_and_rewind()
{
  IMediaPosition *position;
  OAFilterState state;
  
  if (this->is_open != 0) {
    this->control->Pause();
    if (this->graph->QueryInterface(IID_IMediaPosition,(void **)&position) >= 0) {
      position->put_CurrentPosition(0.0);
      position->Release();
    }
    this->control->GetState(-1,&state);
    this->is_playing = 0;
  }
  return;
}
#else
void MediaPlayer::media_stop_and_rewind()
{
  /* IMediaControl::Pause, IMediaPosition::put_CurrentPosition(0), then
     GetState to wait for the transition */
  if (this->is_open != 0) {
    plat_music_stop();
    this->is_playing = 0;
  }
  return;
}
#endif
