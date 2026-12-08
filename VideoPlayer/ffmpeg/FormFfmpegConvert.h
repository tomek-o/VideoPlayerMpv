//---------------------------------------------------------------------------

#ifndef FormFfmpegConvertH
#define FormFfmpegConvertH
//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ExtCtrls.hpp>
#include <Dialogs.hpp>
#include <vector>
//---------------------------------------------------------------------------

struct FfmpegConvertConf;

/** Called after the source file was replaced with converted one (newFile may have different extension). */
typedef void __fastcall (__closure *TFileReplacedEvent)(const AnsiString &oldFile, const AnsiString &newFile);

class TfrmFfmpegConvert : public TForm
{
__published:	// IDE-managed Components
	TPanel *pnlBottom;
	TButton *btnStart;
	TLabel *lblFfmpegPath;
	TEdit *edFfmpegPath;
	TButton *btnFfmpegPath;
	TLabel *lblSourceFile;
	TEdit *edSourceFile;
	TGroupBox *grboxVideo;
	TLabel *lblOutputFile;
	TEdit *edOutputFile;
	TButton *btnOutputPath;
	TGroupBox *grboxAudio;
	TLabel *lblVideoCodec;
	TComboBox *cbVideoCodec;
	TLabel *lblVideoCrf;
	TEdit *edVideoCrf;
	TLabel *lblVideoPreset;
	TComboBox *cbVideoPreset;
	TLabel *lblVideoScale;
	TComboBox *cbVideoScale;
	TLabel *lblAudioCodec;
	TComboBox *cbAudioCodec;
	TLabel *lblAudioBitrate;
	TComboBox *cbAudioBitrate;
	TLabel *lblCommandLine;
	TMemo *memoCommand;
	TOpenDialog *OpenDialog;
	TSaveDialog *SaveDialog;
	TCheckBox *chkReplaceOriginal;
	TTimer *tmrJobs;
	void __fastcall btnStartClick(TObject *Sender);
	void __fastcall btnFfmpegPathClick(TObject *Sender);
	void __fastcall btnOutputPathClick(TObject *Sender);
	void __fastcall cbVideoCodecChange(TObject *Sender);
	void __fastcall cbAudioCodecChange(TObject *Sender);
	void __fastcall ControlsChange(TObject *Sender);
	void __fastcall memoCommandChange(TObject *Sender);
	void __fastcall FormShow(TObject *Sender);
	void __fastcall FormKeyPress(TObject *Sender, char &Key);
	void __fastcall tmrJobsTimer(TObject *Sender);
private:	// User declarations
	FfmpegConvertConf *cfg;
	TFileReplacedEvent onFileReplaced;
	void *callbackOwner;
	/// conversions that are watched in order to replace source file when finished
	struct Job
	{
		HANDLE hProcess;
		AnsiString sourceFile;
		AnsiString outputFile;
		TFileReplacedEvent onFileReplaced;	///< bound to the playlist that started the job
		void *callbackOwner;
	};
	std::vector<Job> jobs;
	void FinishJob(const Job &job, DWORD exitCode);
	bool commandEdited;
	bool updatingCommand;
	void LoadConfig(void);
	void StoreConfig(void);
	void UpdateCommandPreview(void);
	AnsiString GetDefaultOutputPath(const AnsiString &sourceFile) const;
	AnsiString BuildCommandLine(AnsiString extraParams) const;
	AnsiString BuildArguments(const AnsiString &sourceFile, const AnsiString &outputFile, AnsiString extraParams) const;
	AnsiString ExtractExtraParams(void) const;
	void UpdateControls(void);
public:		// User declarations
	__fastcall TfrmFfmpegConvert(TComponent* Owner);
	void ShowModalWithFile(FfmpegConvertConf *cfg, AnsiString fileName, TFileReplacedEvent onFileReplaced = NULL, void *callbackOwner = NULL);
	/// drop callbacks of pending jobs belonging to owner (it is being destroyed)
	void ClearCallbacks(void *callbackOwner);
};
//---------------------------------------------------------------------------
extern PACKAGE TfrmFfmpegConvert *frmFfmpegConvert;
//---------------------------------------------------------------------------
#endif
