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
//---------------------------------------------------------------------------

struct FfmpegConvertConf;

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
	void __fastcall btnStartClick(TObject *Sender);
	void __fastcall btnFfmpegPathClick(TObject *Sender);
	void __fastcall btnOutputPathClick(TObject *Sender);
	void __fastcall cbVideoCodecChange(TObject *Sender);
	void __fastcall cbAudioCodecChange(TObject *Sender);
	void __fastcall ControlsChange(TObject *Sender);
	void __fastcall memoCommandChange(TObject *Sender);
	void __fastcall FormShow(TObject *Sender);
	void __fastcall FormKeyPress(TObject *Sender, char &Key);
private:	// User declarations
	FfmpegConvertConf *cfg;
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
	void ShowModalWithFile(FfmpegConvertConf *cfg, AnsiString fileName);
};
//---------------------------------------------------------------------------
extern PACKAGE TfrmFfmpegConvert *frmFfmpegConvert;
//---------------------------------------------------------------------------
#endif
