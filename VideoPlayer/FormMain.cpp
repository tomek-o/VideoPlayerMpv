//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include "FormMain.h"
#include "FormMediaBrowser.h"
#include "FormAbout.h"
#include "FormSettings.h"
#include "HotKeys.h"
#include "logging/FormLog.h"
#include "logging/Log.h"
#include "Mpv.h"
#include "PlaylistEntry.h"
#include "common/OS.h"
#include "common/TrayIcon.h"
#include "ScriptExec.h"
#include "FormLuaScript.h"
#include "FormMpvSetProperty.h"


//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TfrmMain *frmMain;
//---------------------------------------------------------------------------

namespace
{

HotKeys hotKeys;

}	// namespace

void __fastcall TfrmMain::CreateParams(TCreateParams &Params) 
{
	TForm::CreateParams(Params);
	Params.ExStyle |= WS_EX_STATICEDGE;
	Params.Style |= WS_SIZEBOX;
}

__fastcall TfrmMain::TfrmMain(TComponent* Owner)
	: TForm(Owner), trIcon(NULL), allowControlHide(true), state(STOP),
	mouseMoveLastX(-1), mouseMoveLastY(-1), lastHotkey(NULL),
	tmrResumePlayback(NULL)
{
	// inform OS that we accepting dropping files
	DragAcceptFiles(Handle, True);
	mplayer.setParent(pnlMain->Handle);
}

__fastcall TfrmMain::~TfrmMain(void)
{
	if (trIcon)
	{
		delete trIcon;
		trIcon = NULL;
	}
}

//---------------------------------------------------------------------------
void __fastcall TfrmMain::FormCreate(TObject *Sender)
{
	AnsiString asConfigFile = ChangeFileExt( Application->ExeName, ".cfg" );
	int status = appSettings.Read(asConfigFile);
	if (status != 0)
	{

	}
	if (this->BorderStyle != bsSingle)
	{
		this->Width = appSettings.frmMain.iWidth;
		this->Height = appSettings.frmMain.iHeight;
	}
	this->Top = appSettings.frmMain.iPosY;
	this->Left = appSettings.frmMain.iPosX;
	Application->OnRestore = OnRestore;
	OnRestore(NULL);
	if (appSettings.frmMain.bWindowMaximized)
		this->WindowState = wsMaximized;
	UpdateLogConfig();
	Caption = Application->Title;

	UpdateTrayIcon();
}
//---------------------------------------------------------------------------
void __fastcall TfrmMain::FormCloseQuery(TObject *Sender, bool &CanClose)
{
	hotKeys.Unregister(Handle);
	if (state == PLAY || state == PAUSE)
	{
		UpdateFilePos();
	}
	mplayer.stop(false);
	SetState(STOP);
	WriteSettings();
	frmMediaBrowser->SavePlaylists();
	CanClose = true;
}
//---------------------------------------------------------------------------
void __fastcall TfrmMain::actShowAboutExecute(TObject *Sender)
{
	frmAbout->ShowModal();
}
//---------------------------------------------------------------------------

void TfrmMain::UpdateLogConfig(void)
{
	CLog *log = CLog::Instance();
	if (appSettings.logging.logToFile)
		log->SetFile(ChangeFileExt(Application->ExeName, ".log").c_str());
	else
		log->SetFile("");
	log->SetFlush(appSettings.logging.flush);
	log->SetMaxFileSize(appSettings.logging.maxFileSize);
	log->SetLogRotateCnt(appSettings.logging.logRotate);
}

void TfrmMain::WriteSettings(void)
{
	AnsiString asConfigFile = ChangeFileExt( Application->ExeName, ".cfg" );
#if 0
	appSettings.frmMain.bWindowMaximized = (this->WindowState == wsMaximized);
#else
	appSettings.frmMain.bWindowMaximized = false;
#endif
	if (this->WindowState != wsMaximized)
	{
		// these values are meaningless is wnd is maximized
		appSettings.frmMain.iWidth = this->Width;
		appSettings.frmMain.iHeight = this->Height;
		appSettings.frmMain.iPosY = this->Top;
		appSettings.frmMain.iPosX = this->Left;
	}
	appSettings.logging.windowWidth = frmLog->Width;
	appSettings.logging.windowHeight = frmLog->Height;
	appSettings.Mplayer.softVolLevel = mplayer.getCfg().softVolLevel;
	appSettings.Write(asConfigFile);
}

void __fastcall TfrmMain::FormShow(TObject *Sender)
{
	Initialize();
}
//---------------------------------------------------------------------------

void TfrmMain::Initialize(void)
{
	// called from WinMain before main window is shown (or not shown if starting minimized to tray)
    static bool once = false;
    if (!once)
    {
		once = true;
		{
			AnsiString dir = ExtractFileDir(Application->ExeName) + "\\scripts";
			if (ForceDirectories(dir) == false)
			{
				MessageBox(this->Handle, "Failed to create \"scripts\" subfolder!", this->Caption.c_str(), MB_ICONEXCLAMATION);
			}
		}

		frmLog->SetLogLinesLimit(appSettings.logging.maxUiLogLines);		
		CLog::Instance()->callbackLog = frmLog->OnLog;
		if (appSettings.logging.showWindowAtStartup)
			frmLog->Show();

		Settings defaultSettings;
		ApplySettings(defaultSettings);

		mplayer.callbackStopPlaying = CallbackStopPlayingFn;
		mplayer.callbackMediaInfoUpdate = CallbackMediaInfoUpdateFn;

		frmMediaBrowser = new TfrmMediaBrowser(this);
		frmMediaBrowser->Parent = this;
		frmMediaBrowser->callbackStartPlaying = CallbackStartPlayingFn;

		ShowMediaBrowser(true);

		if (ParamCount() == 1)
		{
			// switch to default playlist if adding files from command line
			appSettings.mediaBrowser.asLastPlaylist = "";
		}

		frmMediaBrowser->LoadPlaylists();

		ScriptExec::CommonCallbacks cc(
			&OnGetCurrentFileName,
			&Stop,
			&Skip,
			&Play
		);
		ScriptExec::SetCommonCallbacks(cc);		

		// load file specified with command line
		if (ParamCount() == 1)
		{
			//if (FileExists(ParamStr(1)))
			//	appSettings.Editor.asDefaultDir = ExtractFileDir(ParamStr(1));
			std::vector<AnsiString> files;
			files.push_back(ParamStr(1));
			OpenFiles(files);
		}
		else if (appSettings.frmMain.resumePlaybackOnStart)
		{
			// delayed - let main window and mpv initialize first
			tmrResumePlayback = new TTimer(this);
			tmrResumePlayback->Interval = 500;
			tmrResumePlayback->OnTimer = tmrResumePlaybackTimer;
			tmrResumePlayback->Enabled = true;
		}

		frmMediaBrowser->Focus();
		LOG("Application started\n");
	}
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::FormDestroy(TObject *Sender)
{
	CLog::Instance()->Destroy();	
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::actShowLogExecute(TObject *Sender)
{
	if (!frmLog->Visible)
		frmLog->Show();
	frmLog->BringToFront();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::btnCloseClick(TObject *Sender)
{
	Close();	
}
//---------------------------------------------------------------------------

void TfrmMain::ApplySettings(const Settings &prev)
{
	if (appSettings.frmMain.bAlwaysOnTop)
		this->FormStyle = fsStayOnTop;
	else
		this->FormStyle = fsNormal;

	if (appSettings.frmMain.controlPanelPosition == Settings::_frmMain::CONTROL_PANEL_BOTTOM)
	{
		pnlControl->Align = alBottom;
	}
	else
	{
    	pnlControl->Align = alTop;
	}

	MPlayer::Cfg mcfg;

	mcfg.softVolLevel = appSettings.Mplayer.softVolLevel;
	mcfg.softVolMax = appSettings.Mplayer.softVolMax;
	mcfg.backgroundColor = appSettings.Mplayer.backgroundColor;
	this->Color = static_cast<TColor>(appSettings.Mplayer.backgroundColor);
	pnlMain->Color = static_cast<TColor>(appSettings.Mplayer.backgroundColor);
	mplayer.configure(mcfg);

	if (appSettings.Mplayer.showPropertyEditor)
	{
		frmMpvSetProperty->Show();
	}
	else
	{
		frmMpvSetProperty->Close();
	}

	if (prev.hotKeyConf != appSettings.hotKeyConf)
	{
		RegisterGlobalHotKeys();
	}

	UpdateLogConfig();
	frmLog->SetLogLinesLimit(appSettings.logging.maxUiLogLines);
	if (frmLog->Visible)
		frmLog->UpdateUi();
	UpdateTrayIcon();
}

void __fastcall TfrmMain::btnSettingsClick(TObject *Sender)
{
	Settings prev = appSettings;	// keep track what is changed
	frmSettings->appSettings = &appSettings;
	frmSettings->ShowModal();
	ApplySettings(prev);
	WriteSettings();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::btnPlayClick(TObject *Sender)
{
	if (btnPlay->Down)
		Play();
	else
		btnPlay->Down = true;
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::pnlDragWindow(TObject *Sender,
	  TMouseButton Button, TShiftState Shift, int X, int Y)
{
	if (Button == mbLeft)
	{
		enum {SC_DRAGMOVE = 0xF012};
		ReleaseCapture();
		SendMessage(this->Handle, WM_SYSCOMMAND, SC_DRAGMOVE, 0);
	}
	else if (Button == mbRight)
	{
		ToggleOsd();
	}
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::pnlControlMouseLeave(TObject *Sender)
{
	tmrShowControl->Enabled = false;
	tmrShowControl->Enabled = true;
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::pnlVideoMouseMove(TObject *Sender, TShiftState Shift,
      int X, int Y)
{
	if (X == mouseMoveLastX && Y == mouseMoveLastY)
		return;
	if (appSettings.frmMain.ignoreMouseMovementInFullScreenPlayback &&
		(WindowState == wsMaximized) && state == PLAY)
	{
		return;
	}
	//LOG("X=%d, Y=%d", X, Y);
	mouseMoveLastX = X;
	mouseMoveLastY = Y;
	if (pnlMain->Cursor != crDefault)
	{
		tmrCursorHide->Enabled = false;
		tmrCursorHide->Enabled = true;
		pnlMain->Cursor = crDefault;
	}
}
//---------------------------------------------------------------------------

bool TfrmMain::MousePosOverControlPanel(const TPoint &Position)
{
	if (Position.x < 0 || Position.x >= Width)
		return false;

	if (appSettings.frmMain.controlPanelPosition == Settings::_frmMain::CONTROL_PANEL_BOTTOM)
	{
        // bottom
		if (Position.y >= Height - pnlControl->Height && Position.y < Height)
			return true;
	}
	else
	{
        // top
		if (Position.y >= 0 && Position.y < pnlControl->Height)
			return true;
	}
	return false;
}


void __fastcall TfrmMain::tmrShowControlTimer(TObject *Sender)
{
	TPoint Position;
	try
	{
		// apprently that gives exception "call to OS function failed"
		// when suspending to RAM
		Position = ScreenToClient(Mouse->CursorPos);
	}
	catch(...)
	{
		return;
	}
	if (pnlControl->Visible == false)
	{
		if (appSettings.frmMain.ignoreMouseMovementInFullScreenPlayback &&
			(WindowState == wsMaximized) && state == PLAY)
		{
			// ignored
		}
		else  if (MousePosOverControlPanel(Position) == true)
		{
			pnlControl->Visible = true;
		}
	}
	else
	{
		if (MousePosOverControlPanel(Position) == false)
		{
			if (allowControlHide)
			{
				pnlControl->Visible = false;
			}
		}
	}
}
//---------------------------------------------------------------------------


void __fastcall TfrmMain::FormKeyDown(TObject *Sender, WORD &Key,
	  TShiftState Shift)
{
#if 0
	LOG("Key = %d, CTRL = %d, SHIFT = %d, ALT = %d\n",
		Key,
		Shift.Contains(ssCtrl), Shift.Contains(ssShift), Shift.Contains(ssAlt));
#endif
	const HotKeyConf* cfg = hotKeys.Find(appSettings.hotKeyConf, Key, Shift, false);
	if (cfg == lastHotkey)
	{
		// anti-repeat
		return;
	}
	lastHotkey = cfg;
	if (cfg)
	{
		LOG("Received hotkey: %s -> action: %s\n", cfg->GetDescription().c_str(), Action::getTypeDescription(cfg->action.type));
		ExecAction(cfg->action);
		tmrAntirepeat->Enabled = false;
		tmrAntirepeat->Enabled = true;
	}
}
//---------------------------------------------------------------------------

void TfrmMain::RunScript(int srcType, int srcId, AnsiString filename, bool showLog)
{
	if (showLog)
	{
    	LOG("Running Lua script: %s\n", ExtractFileName(filename).c_str());
	}
	std::auto_ptr<TStrings> strings(new TStringList());
	if (FileExists(filename))
	{
		AnsiString scriptText;
		try
		{
			strings->LoadFromFile(filename);
			scriptText = strings->Text;
		}
		catch(...)
		{
			AnsiString msg;
			msg.sprintf("Failed to load script file (%s).", filename.c_str());
			MessageBox(this->Handle, msg.c_str(), this->Caption.c_str(), MB_ICONEXCLAMATION);
			return;
		}

		ScriptExec scriptExec(
			static_cast<enum ScriptSource>(srcType), srcId,
			&OnAddOutputText, &OnClearOutput
			);
		scriptExec.Run(scriptText.c_str());
	}
	else
	{
		AnsiString msg;
		msg.sprintf("Script file not found (%s).", filename.c_str());
		MessageBox(this->Handle, msg.c_str(), this->Caption.c_str(), MB_ICONEXCLAMATION);
    }	
}

void TfrmMain::OnAddOutputText(const char* text)
{
	LOG("%s\n", text);
}

void TfrmMain::OnClearOutput(void)
{
	return;
}

void TfrmMain::ShowMediaBrowser(bool state)
{
	if (state == true)
	{
		frmMediaBrowser->Visible = true;
		allowControlHide = false;
		tmrShowControl->Enabled = false;
		pnlControl->Visible = true;
		frmMediaBrowser->Focus();
	}
	else
	{
		frmMediaBrowser->Visible = false;
		tmrShowControl->Enabled = true;
		allowControlHide = true;
	}
}

void TfrmMain::CallbackStartPlayingFn(void)
{
	Play();
}

void TfrmMain::CallbackStopPlayingFn(void)
{
	UpdateFilePos();
	if (state == PLAY)
	{
		int status = frmMediaBrowser->PlayNextFile();
		if (status != 0)
		{
			if (appSettings.frmMain.bExitFullScreenOnStop && (WindowState == wsMaximized))
			{
				ToggleFullscreen();
			}
			SetState(STOP);
		}
	}
}

void TfrmMain::CallbackMediaInfoUpdateFn(void)
{
	MPlayer::MediaInfo &mediaInfo = mplayer.mediaInfo;
	AnsiString text;
	if (mediaInfo.videoBitrateKnown)
	{
		text.sprintf("V: %d", mediaInfo.videoBitrate);
		frmMediaBrowser->SetFileBitrateVideo(mediaInfo.videoBitrate);
	}
	else
	{
		text = "V: ?";
	}
	lblV->Caption = text;
	if (mediaInfo.audioBitrateKnown)
	{
		text.sprintf("A: %d", mediaInfo.audioBitrate);
		frmMediaBrowser->SetFileBitrateAudio(mediaInfo.audioBitrate);
	}
	else
	{
		text = "A: ?";
	}
	lblA->Caption = text;

	double length = mplayer.getFileLength();
	if (length >= 0)
	{
		frmMediaBrowser->SetFileLength(length);
	}
}

void TfrmMain::Play(void)
{
	enum STATE prevState = state;
	if (state == STOP || state == PLAY /* playing next file immediately from Stop callbak */)
	{
		const PlaylistEntry *entry = frmMediaBrowser->GetFileToPlay();
		if (entry)
		{
			double filePosition = frmMediaBrowser->GetFilePos(entry->fileName);
			SetState(PLAY);
			int volume = -1;
			if (appSettings.Mplayer.useSeparateVolumeForEachFile)
			{
				volume = entry->softVolLevel;
				LOG("File volume: %d\n", volume);
			}
			int rc = mplayer.play(frmMediaBrowser->GetFullPath(entry->getTarget()), volume, entry->skipOutroLength, entry->mplayerExtraParams);
			if (rc != 0)
			{
				LOG("Failed to start playback (%d)\n", rc);
				SetState(STOP);
				return;
			}
			mplayer.setOsdLevel(appSettings.Mplayer.osdLevel);
			mplayer.setSubVisibility(appSettings.Mplayer.subVisibility);
			if (appSettings.Mplayer.showFileNameOnPlayStart)
			{
				assert(entry);
				mplayer.osdShowText(entry->getDescription(), 2000);
			}
			if (appSettings.gui.showTrayIcon && appSettings.gui.showTrayBalloonOnPlayStart && trIcon)
			{
				assert(entry);
				trIcon->ShowBalloonNotification(Caption, entry->getDescription());
			}
			bool posSet = false;
			if (prevState == STOP)
			{
				if (filePosition > 1.0 && filePosition + 10 < entry->length)
				{
					mplayer.seekAbsolute(filePosition);
					posSet = true;
				}
			}
			if (!posSet && entry->skipIntroLength > 0)
			{
            	mplayer.seekAbsolute(entry->skipIntroLength);
			}
		}
		else
		{
			btnPlay->Down = false;
		}
	}
	else if (state == PAUSE)
	{
		mplayer.pause(false);
		SetState(PLAY);
	}
}


void __fastcall TfrmMain::btnStopClick(TObject *Sender)
{
	if (state == PLAY || state == PAUSE)
	{
		UpdateFilePos();
	}
	else if (state == STOP)
	{
    	frmMediaBrowser->SetFilePos(0.0);
	}
	mplayer.stop(false);
	SetState(STOP);
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::tmrCursorHideTimer(TObject *Sender)
{
	if (pnlMain->Cursor != crNone)
		pnlMain->Cursor = crNone;
}
//---------------------------------------------------------------------------


void __fastcall TfrmMain::FormMouseWheel(TObject *Sender, TShiftState Shift,
	  int WheelDelta, TPoint &MousePos, bool &Handled)
{
	int delta = (WheelDelta>0)?(1):(-1);
	bool seek = Shift.Contains(ssShift);
	if (appSettings.frmMain.mouseWheelSeekWithoutShift)
		seek = !seek;
	if (seek)
	{
		if (state == PLAY || state == PAUSE)
		{
			mplayer.seekRelative(delta * 3);	// wheel up = forward
		}
		Handled = true;
	}
	else
	{
		ChangeVolume(delta);
	}
}
//---------------------------------------------------------------------------

void TfrmMain::ToggleFullscreen(void)
{
	if (WindowState == wsMaximized)
	{
        // maximized -> normal switch
		WindowState = wsNormal;
		tmrCursorHide->Enabled = false;
		pnlMain->Cursor = crDefault;
		btnFullscreen->Down = false;
	}
	else
	{
		// keep size/position settings before maximizing
		appSettings.frmMain.iWidth = this->Width;
		appSettings.frmMain.iHeight = this->Height;
		appSettings.frmMain.iPosY = this->Top;
		appSettings.frmMain.iPosX = this->Left;
		// maximize
		WindowState = wsMaximized;
		tmrCursorHide->Enabled = true;
		btnFullscreen->Down = true;
		tmrRefreshControl->Enabled = true;
	}
}

void TfrmMain::ToggleOsd(void)
{
	appSettings.Mplayer.osdLevel++;
	if (appSettings.Mplayer.osdLevel > Settings::_Mplayer::OSD_LEVEL_MAX)
		appSettings.Mplayer.osdLevel = Settings::_Mplayer::OSD_LEVEL_MIN;
	mplayer.setOsdLevel(appSettings.Mplayer.osdLevel);
}

void TfrmMain::ToggleSubVisibility(void)
{
	appSettings.Mplayer.subVisibility = !appSettings.Mplayer.subVisibility;
	mplayer.setSubVisibility(appSettings.Mplayer.subVisibility);
}

void TfrmMain::ChangeVolume(int delta)
{
#if 0
	mplayer.changeVolume(delta);
#else
	int val = mplayer.getCfg().softVolLevel + delta;
	if (val < 0)
		val = 0;
	else if (val > mplayer.getCfg().softVolMax)
		val = mplayer.getCfg().softVolMax;
	appSettings.Mplayer.softVolLevel = val;
	mplayer.changeVolumeAbs(val);
	if (appSettings.Mplayer.useSeparateVolumeForEachFile)
	{
		frmMediaBrowser->SetFileSoftVol(val);
	}
	AnsiString text;
	text.sprintf("Volume: %d", val);
	mplayer.osdShowText(text, 1500);
#endif
}

void __fastcall TfrmMain::btnFullscreenClick(TObject *Sender)
{
	ToggleFullscreen();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::btnMinimizeClick(TObject *Sender)
{
	Application->Minimize();	
}
//---------------------------------------------------------------------------

// fires an event when a file, or files are dropped onto the application.
void __fastcall TfrmMain::WMDropFiles(TWMDropFiles &message)
{
	std::vector<AnsiString> fileNames;

	int Count = DragQueryFile((HDROP)message.Drop, 0xFFFFFFFF, NULL, MAX_PATH);

	fileNames.resize(Count);
	for (int i=0; i<Count; i++)
	{
		fileNames[i].SetLength(MAX_PATH);
	}

    // index through the files and query the OS for each file name...
    for (int index = 0; index < Count; ++index)
    {
		AnsiString& fname = fileNames[index];
		// the following code gets the FileName of the dropped file. it
        // looks cryptic but that's only because it is. Hey, Why do you think
        // Delphi and C++Builder are so popular anyway? Look up DragQueryFile
        // the Win32.hlp Windows API help file.
		fname.SetLength(DragQueryFile((HDROP)message.Drop, index, fname.c_str(), MAX_PATH));
	}
#if 0
	OpenFiles(fileNames);
#else
	frmMediaBrowser->SetFiles(fileNames, false);
#endif

	// tell the OS that you're finished...
	DragFinish((HDROP) message.Drop);
}

void TfrmMain::OpenFiles(std::vector<AnsiString> filenames)
{
	frmMediaBrowser->SetFiles(filenames, true);
	frmMediaBrowser->SetFilePos(0.0);
	mplayer.stop(false);
	SetState(STOP);
	Play();
}


void __fastcall TfrmMain::btnPauseStillClick(TObject *Sender)
{
	if (state == PLAY)
	{
		PlayPause();
	}
	else if (state == PAUSE)
	{
		mplayer.frameStep();
		SetState(PAUSE);
	}
	else
	{
    	btnPauseStill->Down = false;
	}
}
//---------------------------------------------------------------------------

void TfrmMain::PlayPause(void)
{
	if (state == PLAY)
	{
		SetState(PAUSE);
		mplayer.pause(true);
	}
	else
	{
		SetState(PLAY);
		mplayer.pause(false);
	}
}

void TfrmMain::Pause(void)
{
	if (state == PLAY)
	{
		SetState(PAUSE);
		mplayer.pause(true);
	}
}

void TfrmMain::Skip(void)
{
	if (state != PLAY && state != PAUSE)
	{
		return;
	}
	if (appSettings.frmMain.ignoreNextCommandWhenPlayingLastItem && !frmMediaBrowser->HasNextFile())
	{
    	return;
	}
	mplayer.stop(false);
	state = STOP;	// forcing PAUSE -> STOP transition
	int status = frmMediaBrowser->PlayNextFile();
	if (status != 0)
	{
		if (appSettings.frmMain.bExitFullScreenOnStop && (WindowState == wsMaximized))
		{
			ToggleFullscreen();
		}
		SetState(STOP);
	}
}

void TfrmMain::Prev(void)
{
	if (state != PLAY && state != PAUSE)
	{
		return;
	}
	if (appSettings.frmMain.ignorePrevCommandWhenPlayingFirstItem && !frmMediaBrowser->HasPrevFile())
	{
    	return;
	}

	mplayer.stop(false);
	state = STOP;	// forcing PAUSE -> STOP transition
	int status = frmMediaBrowser->PlayPrevFile();
	if (status != 0)
	{
		if (appSettings.frmMain.bExitFullScreenOnStop && (WindowState == wsMaximized))
		{
			ToggleFullscreen();
		}
		SetState(STOP);
	}
}

void TfrmMain::SetState(enum STATE state)
{
	this->state = state;
	switch (state)
	{
	case STOP:
		btnPlay->Down = false;
		btnPauseStill->Down = false;
		miPlay->Enabled = true;
		miPause->Enabled = false;
		miStop->Enabled = false;
		ShowMediaBrowser(true);
		break;
	case PAUSE:
		btnPlay->Down = false;
		btnPauseStill->Down = true;
		miPlay->Enabled = true;
		miPause->Enabled = false;
		miStop->Enabled = true;
		break;
	case PLAY:
		btnPlay->Down = true;
		btnPauseStill->Down = false;
		miPlay->Enabled = false;
		miPause->Enabled = true;
		miStop->Enabled = true;
		ShowMediaBrowser(false);
		break;
	default:
		break;
	}
}


void __fastcall TfrmMain::tmrRefreshControlTimer(TObject *Sender)
{
    tmrRefreshControl->Enabled = false;
	if (pnlControl->Visible)
	{
		pnlControl->Refresh();
		pnlControlRight->Refresh();
		pnlControl->BringToFront();
	}
}
//---------------------------------------------------------------------------


void TfrmMain::UpdateFilePos(void)
{
	double position = mplayer.getFilePosition();
	if (position >= 0)
	{
		frmMediaBrowser->SetFilePos(position);
	}
}

void TfrmMain::RegisterGlobalHotKeys(void)
{
	int rc = hotKeys.RegisterGlobal(appSettings.hotKeyConf, Handle);
	if (rc > 0)
	{
		AnsiString msg;
		msg.sprintf("Failed to register %d global hotkey(s), see log for details", rc);
		MessageBox(this->Handle, msg.c_str(), this->Caption.c_str(), MB_ICONINFORMATION);
	}
}

void __fastcall TfrmMain::WMHotKey(TWMHotKey &Message)
{
	TForm::Dispatch(&Message);
	const HotKeyConf* cfg = hotKeys.FindGlobal(Message.HotKey);
	if (IsWin7OrLater() == false)
	{
		// MOD_NOREPEAT not supported, use own antirepeat
		if (cfg == lastHotkey)
		{
			// anti-repeat
			return;
		}
		lastHotkey = cfg;
	}
	if (cfg)
	{
		LOG("Received hotkey: %s -> action: %s\n", cfg->GetDescription().c_str(), Action::getTypeDescription(cfg->action.type));
		ExecAction(cfg->action);
		if (IsWin7OrLater() == false)
		{
			tmrAntirepeat->Enabled = false;
			tmrAntirepeat->Enabled = true;
		}
	}
}

void TfrmMain::ExecAction(const struct Action& action)
{
	switch (action.type)
	{
	case Action::TYPE_NONE:
		break;
	case Action::TYPE_STOP:
		if (state != STOP)
		{
			Stop();
		}
		break;
	case Action::TYPE_PLAY_STOP:
		if (state != PLAY)
		{
			Play();
		}
		else
		{
			Stop();
		}
		break;
	case Action::TYPE_PLAY_PAUSE:
		if (state == PLAY || state == PAUSE)
		{
			PlayPause();
		}
		break;
	case Action::TYPE_PAUSE_FRAME_STEP:
		btnPauseStillClick(NULL);
		break;
	case Action::TYPE_SEEK_M3:
		if (state == PLAY || state == PAUSE)
		{
			mplayer.seekRelative(-3);
		}
		break;
	case Action::TYPE_SEEK_P3:
		if (state == PLAY || state == PAUSE)
		{
			mplayer.seekRelative(+3);
		}
		break;
	case Action::TYPE_SEEK_M60:
		if (state == PLAY || state == PAUSE)
		{
			mplayer.seekRelative(-60);
		}
		break;
	case Action::TYPE_SEEK_P60:
		if (state == PLAY || state == PAUSE)
		{
			mplayer.seekRelative(+60);
		}
		break;
	case Action::TYPE_TOGGLE_FULLSCREEN:
		if (state == PLAY || state == PAUSE)
		{
			ToggleFullscreen();
		}
		else if (state == STOP)
		{
			AnsiString cname;
			if (Screen->ActiveControl)	// NULL e.g. on global hotkey when application is not active
				cname = Screen->ActiveControl->ClassName();
			if (cname != "TEdit" && cname != "TMemo")
			{
				ToggleFullscreen();
			}
		}
		break;
	case Action::TYPE_EXIT_FS_EXIT:
		if (WindowState != wsMaximized)
			Close();
		else
			ToggleFullscreen();
		break;
	case Action::TYPE_SHOW_FILE_INFO:
		if (state == PLAY || state == PAUSE)
		{
			AnsiString text;
			text.sprintf("File: %s", System::AnsiToUtf8(ExtractFileName(mplayer.getFilename())).c_str());
			mplayer.osdShowText(text, 2000);
		}
		break;
	case Action::TYPE_MINIMIZE:
		if (state == PLAY || state == PAUSE)
		{
			Application->Minimize();
		}
		else if (state == STOP)
		{
			AnsiString cname;
			if (Screen->ActiveControl)	// NULL e.g. on global hotkey when application is not active
				cname = Screen->ActiveControl->ClassName();
			if (cname != "TEdit" && cname != "TMemo")
			{
				Application->Minimize();
			}
		}
		break;
	case Action::TYPE_TOGGLE_OSD:
		if (state == PLAY || state == PAUSE)
		{
			ToggleOsd();
		}
		break;
	case Action::TYPE_TOGGLE_SUB_VISIBILITY:
		if (state == PLAY || state == PAUSE)
		{
        	ToggleSubVisibility();
		}
		break;
	case Action::TYPE_SKIP:
		if (state == PLAY || state == PAUSE)
		{
			Skip();
		}
		break;
	case Action::TYPE_PREV:
		if (state == PLAY || state == PAUSE)
		{
			double position = mplayer.getFilePosition();
			if (position < 10.0)
			{
				Prev();
			}
			else
			{
				mplayer.seekAbsolute(0.0);
			}
			break;
		}
		break;
	case Action::TYPE_DELETE_FILE:
		if (state == PLAY || state == PAUSE)
		{
			AnsiString filename = mplayer.getFilename();
			AnsiString msg;
				msg.sprintf("Delete %s?", filename.c_str());

			if (MessageBox(this->Handle, msg.c_str(),
				Application->Title.c_str(), MB_YESNO | MB_DEFBUTTON2 | MB_ICONEXCLAMATION) != IDYES)
			{
				return;
			}
			if (appSettings.frmMain.ignoreNextCommandWhenPlayingLastItem && !frmMediaBrowser->HasNextFile())
				Stop();	// Skip() would be ignored and file would stay open
			else
				Skip();
			Sleep(1500);	/** \todo Wait properly until mplayer quits and releases file */
			frmMediaBrowser->DeleteFile(filename);
		}
		break;
	case Action::TYPE_SHOW_LOG:
		actShowLogExecute(NULL);
		break;
	case Action::TYPE_VOLUME_UP:
		ChangeVolume(1);
		break;
	case Action::TYPE_VOLUME_DOWN:
		ChangeVolume(-1);
		break;
	case Action::TYPE_SCRIPT:
		if (action.file != "")
		{
			AnsiString asScriptFile;
			asScriptFile.sprintf("%s\\scripts\\%s", ExtractFileDir(Application->ExeName).c_str(), action.file.c_str());
			RunScript(SCRIPT_SRC_TYPE_ON_HOTKEY, -1, asScriptFile.c_str(), true);
		}
		break;

	case Action::TYPE_OPEN_SCRIPT_WINDOW: {
		TfrmLuaScript *frmLuaScript = new TfrmLuaScript(NULL);
		//frmLuaScript->SetScript(asScript);
		frmLuaScript->Show();
	}
		break;

	default:
		break;
	}
}

int TfrmMain::OnGetCurrentFileName(AnsiString &filename)
{
	const PlaylistEntry* pe = frmMediaBrowser->GetFileToPlay();
	if (pe == NULL)
		return -1;
	filename = frmMediaBrowser->GetFullPath(pe->fileName);
	return 0;
}

void TfrmMain::Stop(void)
{
	if (state == PLAY || state == PAUSE)
	{
		UpdateFilePos();
		mplayer.stop(false);
		SetState(STOP);
	}
}

void __fastcall TfrmMain::tmrAntirepeatTimer(TObject *Sender)
{
	tmrAntirepeat->Enabled = false;
	lastHotkey = NULL;
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::tmrSavePlaylistsTimer(TObject *Sender)
{
	if (appSettings.hiddenPlaylistsModified)
	{
		appSettings.hiddenPlaylistsModified = false;
		WriteSettings();
	}
	frmMediaBrowser->SavePlaylists();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::OnTrayIconLeftBtnDown(TObject *Sender)
{
	ToggleVisibility();
}
//---------------------------------------------------------------------------

void TfrmMain::ToggleVisibility(void)
{
	if (trIcon == NULL)
	{
    	return;
	}

	Visible = !Visible;
	if (Visible)
	{
		Application->Restore();
		//if (appSettings.frmMain.bNoTaskbarButtonRestore == false)
		{
			ShowWindow(Application->Handle, SW_SHOW);	// show taskbar button
		}
		SetActiveWindow (Handle);
		SetForegroundWindow (Handle);
		SetWindowPos (Handle, HWND_TOP, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
		//OnRestore(NULL);
	}
	else
	{
		ShowWindow(Application->Handle, SW_HIDE);	// hide taskbar button
	}
}

void __fastcall TfrmMain::miExitClick(TObject *Sender)
{
	Close();
}
//---------------------------------------------------------------------------


void __fastcall TfrmMain::miPlayClick(TObject *Sender)
{
    btnPlay->Down = true;
	btnPlayClick(NULL);
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::miPauseClick(TObject *Sender)
{
	btnPauseStillClick(NULL);	
}
//---------------------------------------------------------------------------

void TfrmMain::UpdateTrayIcon(void)
{
	if (appSettings.gui.showTrayIcon)
	{
		if (trIcon == NULL)
		{
			trIcon = new TrayIcon(this);
			trIcon->OnLeftBtnDown = OnTrayIconLeftBtnDown;
			trIcon->SetPopupMenu(popupTray);
			trIcon->SetIcon(Application->Icon);
			trIcon->ShowInTray(true);
		}
	}
	else
	{
		if (trIcon)
		{
			delete trIcon;
			trIcon = NULL;
		}
	}
}

void __fastcall TfrmMain::miStopClick(TObject *Sender)
{
	Stop();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::tmrResumePlaybackTimer(TObject *Sender)
{
	tmrResumePlayback->Enabled = false;
	if (state == STOP)
	{
		LOG("Resuming playback on start\n");
		Play();
	}
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::OnRestore(TObject *Sender)
{
	// make sure window is visible on any of the monitors (monitor might have been disconnected)
	if (WindowState == wsMaximized)
		return;	// maximized window is placed by Windows (and its Top is slightly above monitor area)
	bool monitorFound = false;
	for (int i=0; i<Screen->MonitorCount; i++)
	{
		TMonitor *monitor = Screen->Monitors[i];
		enum { MARGIN = 30 };
		if (
			(Left + Width + MARGIN >= monitor->Left) &&
			(Left - MARGIN <= monitor->Left + monitor->Width) &&
			(Top + 5 >= monitor->Top) &&
			(Top - MARGIN <= monitor->Top + monitor->Height)
			)
		{
			monitorFound = true;
			break;
		}
	}
	if (!monitorFound)
	{
		if (Screen->MonitorCount > 0)
		{
			TMonitor *monitor = Screen->Monitors[0];
			if (monitor)
			{
				LOG("Moving main window to first monitor\n");
				Left = monitor->Left + 50;
				Top = monitor->Top + 50;
			}
		}
	}
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::miPrevClick(TObject *Sender)
{
	Prev();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::miNextClick(TObject *Sender)
{
	Skip();
}
//---------------------------------------------------------------------------

void __fastcall TfrmMain::WMPowerBroadcast(TMessage &Msg)
{
    switch (Msg.WParam)
    {
		case PBT_APMSUSPEND:
			if (appSettings.frmMain.pauseOnSuspend)
			{
				Pause();
			}
			if (appSettings.frmMain.exitFullScreenOnSuspend)
			{
				if (WindowState == wsMaximized)
				{
					ToggleFullscreen();
				}
			}
            break;

		default:
            break;
    }

	// continue with default processing
	TForm::Dispatch(&Msg);
}
