/** \file
*/
//---------------------------------------------------------------------------

#ifndef SettingsH
#define SettingsH
//---------------------------------------------------------------------------
#include <System.hpp>
#include "HotKeyConf.h"
#include "Mru.h"
#include "FfmpegConvertConf.h"
#include <list>
#include <set>

namespace Json
{
	class Value;
}

class Settings
{
public:
	int Read(AnsiString asFileName);
	int Write(AnsiString asFileName);
	void SetDefault(void);
	struct _gui
	{
		enum { SCALING_MIN = 50 };
		enum { SCALING_DEF = 100 };
		enum { SCALING_MAX = 200 };
		int scalingPct;					///< scaling (percentage)
		bool showTrayIcon;
		bool startMinimizedToTray;
		bool showTrayBalloonOnPlayStart;
		_gui(void);
		void fromJson(const Json::Value &jv);
		void toJson(Json::Value &jv) const;
	} gui;
	struct _frmMain
	{
		int iPosX, iPosY;				///< main window coordinates
		int iHeight, iWidth;			///< main window size
		bool bWindowMaximized;			///< is main window maximize?
		bool bAlwaysOnTop;
		bool bExitFullScreenOnStop;
		enum ControlPanelPosition
		{
			CONTROL_PANEL_TOP = 0,
			CONTROL_PANEL_BOTTOM
		} controlPanelPosition;
		bool ignoreMouseMovementInFullScreenPlayback;
		bool ignorePrevCommandWhenPlayingFirstItem;
		bool ignoreNextCommandWhenPlayingLastItem;
		bool pauseOnSuspend;
		bool exitFullScreenOnSuspend;
		bool loopPlaylist;
		bool resumePlaybackOnStart;
		bool mouseWheelSeekWithoutShift;	///< swap mouse wheel actions: seek without Shift, volume with Shift
	} frmMain;
	struct _Logging
	{
		bool bLogToFile;
		bool bFlush;
		enum {
			MIN_MAX_FILE_SIZE = 0,
			MAX_MAX_FILE_SIZE = 1000*1024*1024
		};
		enum {
            DEF_MAX_FILE_SIZE = 10*1024*1024
        };
		int iMaxFileSize;
		unsigned int iMaxUiLogLines;
	} Logging;
	struct _Mplayer
	{
		int softVolLevel;
		int softVolMax;
		enum { SOFTVOL_MAX_LIMIT = 1000 };
		enum { SOFTVOL_MAX_DEF = 200 };
		int osdLevel;
		enum { OSD_LEVEL_MIN = 0 };
		enum { OSD_LEVEL_DEFAULT = 1 };
		enum { OSD_LEVEL_MAX = 3 };
		bool subVisibility;
		bool showFileNameOnPlayStart;
		bool useSeparateVolumeForEachFile;
		bool showPropertyEditor;
		enum { BACKGROUND_COLOR_DEF = 0x010203 };
		int backgroundColor;		///< video panel and mpv background (TColor value), same color allows seamless transition between files
		_Mplayer(void):
			softVolLevel(100),
			softVolMax(SOFTVOL_MAX_DEF),
			osdLevel(OSD_LEVEL_DEFAULT),
			subVisibility(true),
			showFileNameOnPlayStart(true),
			useSeparateVolumeForEachFile(false),
			showPropertyEditor(false),
			backgroundColor(BACKGROUND_COLOR_DEF)
		{}
	} Mplayer;
	struct MediaBrowser
	{
        AnsiString asLastPlaylist;
		MediaBrowser(void)
		{}
	} mediaBrowser;
	std::list<HotKeyConf> hotKeyConf;
	std::set<AnsiString> hiddenPlaylists;
	bool hiddenPlaylistsModified;
	Mru mruLua;
	FfmpegConvertConf ffmpegConvert;
};

extern Settings appSettings;

#endif
