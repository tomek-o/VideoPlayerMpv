//---------------------------------------------------------------------------

#ifndef FormPlaylistH
#define FormPlaylistH
//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ComCtrls.hpp>
//---------------------------------------------------------------------------

#include "Playlist.h"
#include <Menus.hpp>
#include <Dialogs.hpp>
#include <ExtCtrls.hpp>
#include <ImgList.hpp>

class TfrmPlaylist : public TForm
{
__published:	// IDE-managed Components
	TListView *lvPlaylist;
	TPopupMenu *popupMenu;
	TMenuItem *miAddFiles;
	TOpenDialog *OpenDialog;
	TPanel *pnlBottom;
	TLabel *lblFilter;
	TEdit *edFilter;
	TButton *btnFilterClear;
	TMenuItem *miRenameFile;
	TMenuItem *miDeleteFiles;
	TImageList *imagelistPlaylist;
	TMenuItem *miShufflePlaylist;
	TMenuItem *N1;
	TMenuItem *N2;
	TMenuItem *miRemoveDuplicates;
	TMenuItem *miRemoveMissingFromList;
	TMenuItem *miMark;
	TMenuItem *N3;
	TMenuItem *miMarkSet;
	TMenuItem *miMarkRemove;
	TMenuItem *miMarkDuplicatesBySize;
	TMenuItem *miGoToFile;
	TMenuItem *N4;
	TMenuItem *miSetMplayerExtraParams;
	TMenuItem *miAddRemainingFilesFromFolder;
	TMenuItem *miResetBitrateInfo;
	TMenuItem *miSetIntroOutroSkip;
	TMenuItem *N5;
	TMenuItem *miAddUrl;
	TMenuItem *miEditUrl;
	TMenuItem *miMoveToPlaylist;
	TMenuItem *miPaths;
	TMenuItem *miPathsAllRelative;
	TMenuItem *miPathsAllAbsolute;
	TMenuItem *N6;
	TMenuItem *miPathsSelectedRelative;
	TMenuItem *miPathsSelectedAbsolute;
	TMenuItem *N7;
	TMenuItem *miFfmpegConvert;
	void __fastcall miAddFilesClick(TObject *Sender);
	void __fastcall lvPlaylistData(TObject *Sender, TListItem *Item);
	void __fastcall lvPlaylistKeyDown(TObject *Sender, WORD &Key,
          TShiftState Shift);
	void __fastcall edFilterChange(TObject *Sender);
	void __fastcall btnFilterClearClick(TObject *Sender);
	void __fastcall lvPlaylistDblClick(TObject *Sender);
	void __fastcall miRenameFileClick(TObject *Sender);
	void __fastcall miDeleteFilesClick(TObject *Sender);
	void __fastcall lvPlaylistColumnClick(TObject *Sender, TListColumn *Column);
	void __fastcall miShufflePlaylistClick(TObject *Sender);
	void __fastcall miRemoveDuplicatesClick(TObject *Sender);
	void __fastcall miRemoveMissingFromListClick(TObject *Sender);
	void __fastcall miMarkSetClick(TObject *Sender);
	void __fastcall miMarkRemoveClick(TObject *Sender);
	void __fastcall miMarkDuplicatesBySizeClick(TObject *Sender);
	void __fastcall miGoToFileClick(TObject *Sender);
	void __fastcall miSetMplayerExtraParamsClick(TObject *Sender);
	void __fastcall miAddRemainingFilesFromFolderClick(TObject *Sender);
	void __fastcall miResetBitrateInfoClick(TObject *Sender);
	void __fastcall miSetIntroOutroSkipClick(TObject *Sender);
	void __fastcall miAddUrlClick(TObject *Sender);
	void __fastcall miEditUrlClick(TObject *Sender);
	void __fastcall popupMenuPopup(TObject *Sender);
	void __fastcall miPathsAllRelativeClick(TObject *Sender);
	void __fastcall miPathsAllAbsoluteClick(TObject *Sender);
	void __fastcall miPathsSelectedRelativeClick(TObject *Sender);
	void __fastcall miPathsSelectedAbsoluteClick(TObject *Sender);
	void __fastcall miFfmpegConvertClick(TObject *Sender);
	void __fastcall onFfmpegFileReplaced(const AnsiString &oldFile, const AnsiString &newFile);
private:	// User declarations
	AnsiString fileName;
	bool fileLoaded;
	bool loadFailed;	///< playlist file exists but could not be parsed - backup is made before overwriting
	Playlist playlist;
	void update(void);
	std::set<unsigned int> getSelectedIds(void);
	int getFilteredIndex(unsigned int id);
	void selectEntry(unsigned int id);
	AnsiString getLastFileDir(void);
	std::set<unsigned int> getAllIds(void);
	void convertPaths(const std::set<unsigned int>& ids, bool relative);
	typedef void (__closure *CallbackStartPlaying)(void);
	typedef std::vector<TfrmPlaylist*> Playlists;
	typedef void (__closure *CallbackGetPlaylists)(Playlists& playlists);
	void play(void);
	std::vector<TfrmPlaylist*> moveTargets;
	void __fastcall miMoveToPlaylistTargetClick(TObject *Sender);
public:		// User declarations
	__fastcall TfrmPlaylist(TComponent* Owner, AnsiString fileName);
	__fastcall ~TfrmPlaylist();
	int load(void);
	AnsiString getFullPath(const AnsiString &path) const {
		return playlist.getFullPath(path);
	}
	int saveToFile(AnsiString fileName = "");
	int deletePlaylistFile(void);
	const PlaylistEntry* getFileToPlay(void);
	void setFiles(const std::vector<AnsiString>& filenames, bool switchTo);
	CallbackStartPlaying callbackStartPlaying;
	CallbackGetPlaylists callbackGetPlaylists;
	void addEntries(const std::vector<PlaylistEntry>& entries);
	bool hasNextFile(void);
	int playNextFile(void);
	bool hasPrevFile(void);
	int playPrevFile(void);
	AnsiString getFileName(void) const {
    	return fileName;
	}
	AnsiString getCaption(void) const {
    	return ChangeFileExt(ExtractFileName(fileName), "");
	}
	int renamePlaylistFile(AnsiString newName);
	void deleteFile(AnsiString filename);
	void setFileLength(double length);
	void setFilePosition(double position);
	double getFilePosition(AnsiString file) const;
	void setFileBitrateVideo(int val);
	void setFileBitrateAudio(int val);
	void setFileSoftVol(int val);
};
//---------------------------------------------------------------------------
#endif
