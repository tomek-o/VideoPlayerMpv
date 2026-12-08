object frmFfmpegConvert: TfrmFfmpegConvert
  Left = 0
  Top = 0
  BorderStyle = bsSingle
  Caption = 'Convert with FFmpeg'
  ClientHeight = 411
  ClientWidth = 576
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  KeyPreview = True
  OldCreateOrder = False
  Position = poScreenCenter
  OnKeyPress = FormKeyPress
  OnShow = FormShow
  PixelsPerInch = 96
  TextHeight = 13
  object lblFfmpegPath: TLabel
    Left = 8
    Top = 8
    Width = 130
    Height = 13
    Caption = 'FFmpeg path (ffmpeg.exe)'
  end
  object lblSourceFile: TLabel
    Left = 8
    Top = 36
    Width = 50
    Height = 13
    Caption = 'Source file'
  end
  object lblOutputFile: TLabel
    Left = 8
    Top = 63
    Width = 51
    Height = 13
    Caption = 'Output file'
  end
  object lblCommandLine: TLabel
    Left = 8
    Top = 268
    Width = 66
    Height = 13
    Caption = 'Command line'
  end
  object pnlBottom: TPanel
    Left = 0
    Top = 370
    Width = 576
    Height = 41
    Align = alBottom
    BevelOuter = bvNone
    TabOrder = 0
    ExplicitTop = 391
    ExplicitWidth = 457
    object chkReplaceOriginal: TCheckBox
      Left = 136
      Top = 12
      Width = 430
      Height = 17
      Hint = 'After successful conversion the source file is deleted and the output is moved in its place (output extension is used); playlist data is refreshed'
      Caption = 'Replace original file after successful conversion'
      ParentShowHint = False
      ShowHint = True
      TabOrder = 1
    end
    object btnStart: TButton
      Left = 8
      Top = 8
      Width = 113
      Height = 25
      Caption = 'Start conversion'
      Default = True
      TabOrder = 0
      OnClick = btnStartClick
    end
  end
  object edFfmpegPath: TEdit
    Left = 144
    Top = 5
    Width = 393
    Height = 21
    TabOrder = 1
    OnChange = ControlsChange
  end
  object btnFfmpegPath: TButton
    Left = 543
    Top = 5
    Width = 25
    Height = 21
    Caption = '...'
    TabOrder = 2
    OnClick = btnFfmpegPathClick
  end
  object edSourceFile: TEdit
    Left = 144
    Top = 33
    Width = 393
    Height = 21
    Color = clBtnFace
    ReadOnly = True
    TabOrder = 3
  end
  object grboxVideo: TGroupBox
    Left = 8
    Top = 84
    Width = 560
    Height = 114
    Caption = 'Video'
    TabOrder = 4
    object lblVideoCodec: TLabel
      Left = 12
      Top = 18
      Width = 30
      Height = 13
      Caption = 'Codec'
    end
    object lblVideoCrf: TLabel
      Left = 176
      Top = 18
      Width = 20
      Height = 13
      Caption = 'CRF'
    end
    object lblVideoPreset: TLabel
      Left = 250
      Top = 18
      Width = 31
      Height = 13
      Caption = 'Preset'
    end
    object lblVideoScale: TLabel
      Left = 12
      Top = 66
      Width = 25
      Height = 13
      Caption = 'Scale'
    end
    object cbVideoCodec: TComboBox
      Left = 12
      Top = 34
      Width = 150
      Height = 21
      Style = csDropDownList
      ItemHeight = 13
      ItemIndex = 0
      TabOrder = 0
      Text = 'H.265 (libx265)'
      OnChange = cbVideoCodecChange
      Items.Strings = (
        'H.265 (libx265)'
        'H.264 (libx264)'
        'Copy (no re-encode)')
    end
    object edVideoCrf: TEdit
      Left = 176
      Top = 34
      Width = 60
      Height = 21
      TabOrder = 1
      Text = '28'
      OnChange = ControlsChange
    end
    object cbVideoPreset: TComboBox
      Left = 250
      Top = 34
      Width = 120
      Height = 21
      Style = csDropDownList
      ItemHeight = 13
      ItemIndex = 5
      TabOrder = 2
      Text = 'medium'
      OnChange = ControlsChange
      Items.Strings = (
        'ultrafast'
        'superfast'
        'veryfast'
        'faster'
        'fast'
        'medium'
        'slow'
        'slower'
        'veryslow')
    end
    object cbVideoScale: TComboBox
      Left = 12
      Top = 82
      Width = 150
      Height = 21
      Style = csDropDownList
      ItemHeight = 13
      ItemIndex = 0
      TabOrder = 3
      Text = 'Original'
      OnChange = ControlsChange
      Items.Strings = (
        'Original'
        '2160p (4K)'
        '1440p'
        '1080p'
        '720p'
        '480p'
        '360p')
    end
  end
  object edOutputFile: TEdit
    Left = 144
    Top = 60
    Width = 393
    Height = 21
    TabOrder = 5
    OnChange = ControlsChange
  end
  object btnOutputPath: TButton
    Left = 543
    Top = 60
    Width = 25
    Height = 21
    Caption = '...'
    TabOrder = 6
    OnClick = btnOutputPathClick
  end
  object grboxAudio: TGroupBox
    Left = 8
    Top = 204
    Width = 560
    Height = 57
    Caption = 'Audio'
    TabOrder = 7
    object lblAudioCodec: TLabel
      Left = 12
      Top = 15
      Width = 30
      Height = 13
      Caption = 'Codec'
    end
    object lblAudioBitrate: TLabel
      Left = 176
      Top = 15
      Width = 32
      Height = 13
      Caption = 'Bitrate'
    end
    object cbAudioCodec: TComboBox
      Left = 12
      Top = 31
      Width = 150
      Height = 21
      Style = csDropDownList
      ItemHeight = 13
      ItemIndex = 0
      TabOrder = 0
      Text = 'Copy'
      OnChange = cbAudioCodecChange
      Items.Strings = (
        'Copy'
        'AAC'
        'MP3')
    end
    object cbAudioBitrate: TComboBox
      Left = 176
      Top = 31
      Width = 100
      Height = 21
      Style = csDropDownList
      ItemHeight = 13
      ItemIndex = 1
      TabOrder = 1
      Text = '128k'
      OnChange = ControlsChange
      Items.Strings = (
        '96k'
        '128k'
        '192k'
        '256k'
        '320k')
    end
  end
  object memoCommand: TMemo
    Left = 8
    Top = 285
    Width = 560
    Height = 84
    Hint = 'Edit to override the generated command'
    Font.Charset = DEFAULT_CHARSET
    Font.Color = clWindowText
    Font.Height = -11
    Font.Name = 'Courier New'
    Font.Style = []
    ParentFont = False
    ParentShowHint = False
    ScrollBars = ssVertical
    ShowHint = True
    TabOrder = 8
    OnChange = memoCommandChange
  end
  object tmrJobs: TTimer
    Enabled = False
    OnTimer = tmrJobsTimer
    Left = 40
    Top = 320
  end
  object OpenDialog: TOpenDialog
    DefaultExt = 'exe'
    Filter = 'Executable files|*.exe|All files|*.*'
    Options = [ofHideReadOnly, ofFileMustExist, ofEnableSizing]
    Left = 8
    Top = 320
  end
  object SaveDialog: TSaveDialog
    DefaultExt = 'mp4'
    Filter = 'Video files|*.mp4;*.m4v;*.mkv;*.mov;*.avi|All files|*.*'
    Options = [ofOverwritePrompt, ofHideReadOnly, ofEnableSizing]
    Left = 40
    Top = 320
  end
end
