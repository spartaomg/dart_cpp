
#define DEBUG

#include "common.h"
#include "thirdparty/gif.h"

GifWriter Gif = {};

bool GifMode = false;

const int GifWidth = 384;
const int GifHeight = 272;
static uint8_t GifImage[GifWidth * GifHeight * 4];

int GifFrameCount = 0;

int CycleCount = 0;
int CyclesPerChar = 358;
int CyclesPerInsert = 1814;
int CyclesPerDelete = 260; //+40 cycles/per char moved
int CyclesPerClr = 40000;
int CyclesPerScroll = 34000;
int CyclesPerBlockCnt0 = 884;
int CyclesPerBlockCnt = 8900;
int CyclesPerFrame = 19656;
int CyclesPerReverseMode = 409;

int PETCyclesPerChime = 147800;
int PETCyclesEE_FE = 11558;

bool LastTokenWasError = false;

const int StdDiskSize = (664 + 19) * 256;
const int ExtDiskSize = StdDiskSize + (85 * 256);
const int D81DiskSize = 819200;
const int D82DiskSize = 1066496;

const int NumSectorsTrack18 = 19;
int NumSectorsOnTrack = NumSectorsTrack18;

int NumFreeEntries = 0;

vector <unsigned char> OutDisk;
vector <unsigned char> Image;   //pixels in RGBA format (4 bytes per pixel)
vector <unsigned char> ImgRaw;
vector <unsigned char> ScrRam;
vector <unsigned char> ColRam;

vector <unsigned char> DirList;
vector <unsigned char> DirEntryBuffer;

//command line parameters
string InFileName = "";
string OutFileName = "";
string argSkippedEntries = "0";
string argEntryType = "DEL";
string argFirstImportedEntry = "";
string argLastImportedEntry = "";
string argDiskName = "";
string argDiskID = "";
string argPalette = "16";
string argTargetMachine = "c64";

unsigned char FileType = 0x80;  //Default file type is DEL
int NumSkippedEntries = 0;      //We are overwriting the whole directory by default
int FirstImportedEntry = 1;     //We start import with the first entry by default
int LastImportedEntry = 0xffff; //We import the whole directory art by default

int EntryIndex = 0;             //Index of current entry, will be compared to FirstImportedentry and LastImportedEntry

string DirEntry = "";
string DirArt = "";
string InputType = "";
string OutputType = "";

bool DirEntryAdded = false;
bool AppendMode = false;

int DirPos = 0;
int DiskSize = 0;
int Mplr = 0;

unsigned int ImgWidth = 0;
unsigned int ImgHeight = 0;
unsigned int BGCol = 0;
unsigned int FGCol = 0;

int PaletteIdx = 16;

unsigned char ColorBlack = 0;
unsigned char ColorWhite = 1;
unsigned char ColorRed = 2;
unsigned char ColorCyan = 3;
unsigned char ColorPurple = 4;
unsigned char ColorGreen = 5;
unsigned char ColorBlue = 6;
unsigned char ColorYellow = 7;
unsigned char ColorOrange = 8;
unsigned char ColorBrown = 9;
unsigned char ColorPink = 10;
unsigned char ColorDkGrey = 11;
unsigned char ColorMdGrey = 12;
unsigned char ColorLtGreen = 13;
unsigned char ColorLtBlue = 14;
unsigned char ColorLtGrey = 15;

unsigned char DefaultColor = ColorLtBlue;
unsigned char DefaultBkgColor = ColorBlue;
unsigned char DefaultBorderColor = ColorLtBlue;

string C64PaletteNames[23] {
"00 (C64HQ)",
"01 (C64S)",
"02 (CCS64)",
"03 (ChristopherJam)",
"04 (Colodore)",
"05 (Community Colors)",
"06 (Deekay)",
"07 (Frodo)",
"08 (Godot)",
"09 (PALette)",
"10 (PALette 6569R1)",
"11 (PALette 6569R5)",
"12 (PALette 8565R2)",
"13 (PC64)",
"14 (Pepto NTSC Sony)",
"15 (Pepto NTSC)",
"16 (Pepto PAL)",
"17 (Pepto PAL old)",
"18 (Pixcen)",
"19 (Ptoing)",
"20 (RGB)",
"21 (VICE 3.8 Original)",
"22 (VICE 3.8 Internal)"
};

const int NumBasic2Tokens = 76;
const int NumBasic4Tokens = 91;
string BasicTokenNames[128]{
	"END",   "FOR",   "NEXT",  "DATA",  "INPUT#", "INPUT", "DIM",    "READ",
	"LET",   "GOTO",  "RUN",   "IF",    "RESTORE","GOSUB", "RETURN", "REM",
	"STOP",  "ON",    "WAIT",  "LOAD",  "SAVE",   "VERIFY","DEF",    "POKE",
	"PRINT#","PRINT", "CONT",  "LIST",  "CLR",    "CMD",   "SYS",    "OPEN",
	"CLOSE", "GET",   "NEW",   "TAB(",  "TO",     "FN",    "SPC(",   "THEN",
	"NOT",   "STEP",  "+",     "-",     "*",      "/",     "^",      "AND",
	"OR",    ">",     "=",     "<",     "SGN",    "INT",   "ABS",    "USR",
	"FRE",   "POS",   "SQR",   "RND",   "LOG",    "EXP",   "COS",    "SIN",
	"TAN",   "ATN",   "PEEK",  "LEN",   "STR$",   "VAL",   "ASC",    "CHR$",
	"LEFT$", "RIGHT$","MID$",  "GO",	"CONCAT", "DOPEN", "DCLOSE", "RECORD",
	"HEADER","COLLECT","BACKUP","COPY", "APPEND", "DSAVE", "DLOAD",  "CATALOG",
	"RENAME", "SCRATCH", "DIRECTORY", "",											// 0xd8, 0xd9, 0xda,!0xdb
	"SYNTAX", "RETURN WITHOUT GOSUB", "OUT OF DATA", "ILLEGAL QUANTITY",			// 0xdc, 0xdd, 0xde, 0xdf
	"OVERFLOW", "OUT OF MEMORY", "UNDEF'D STATEMENT", "BAD SUBSCRIPT",				// 0xe0, 0xe1, 0xe2, 0xe3
	"REDIM'D ARRAY", "DIVISION BY ZERO", "ILLEGAL DIRECT", "TYPE MISMATCH",			// 0xe4, 0xe5, 0xe6, 0xe7
	"STRING TOO LONG", "FILE DATA", "FORMULA TOO COMPLEX", "CAN'T CONTINUE",		// 0xe8, 0xe9, 0xea, 0xeb
	"UNDEF'D FUNCTION", " ERROR", "(", "(",											// 0xec,!0xed, 0xee, 0xef
	"(", "(", "=", "I",																// 0xf0, 0xf1, 0xf2, 0xf3
	"", "P", "!%", "GP",															//*0xf4, 0xf5, 0xf6, 0xf7
	"=", "", "F=", "",																// 0xf8,*0xf9, 0xfa,*0xfb
	"G]", "P", "%",""																// 0xfc, 0xfd,#0xfe,*0xff
};
// ! = $SYNTAX ERROR
// * = skipped value (0xff is handled elsewhere and outputs a pi char)
// # = char + chime
//
unsigned int BkgColor = DefaultBkgColor;  // ColorBlue;       //dark blue
//unsigned int ForeColor = ColorLtBlue;      //light blue

enum class DiskFormat
{
    D64,
    D81,
    D82
};

DiskFormat InDiskFormat = DiskFormat::D64;

size_t InFormatDirTrack = 18;
size_t InFormatBamTrack = 18;
size_t InFormatMaxTrack = 40;
size_t InFormatDirStartSector = 1;
size_t InFormatDiskNameOffset = 0x90;
size_t InFormatDiskIdOffset = 0xa2;
size_t InFormatBitmapBytes = 3;

DiskFormat OutDiskFormat = DiskFormat::D64;

size_t OutFormatDirTrack = 18;
size_t OutFormatBamTrack = 18;
size_t OutFormatMaxTrack = 40;
size_t OutFormatDirStartSector = 1;
size_t OutFormatDiskNameOffset = 0x90;
size_t OutFormatDiskIdOffset = 0xa2;
size_t OutFormatBitmapBytes = 3;

size_t DirTrack = 18, DirSector = 1, LastDirTrack{}, LastDirSector{};
size_t OutTrack[156]{}; // max size of d82
size_t InTrack[156]{};

int ScreenLeft = 32;
int ScreenTop = 35;
int CharX = 0;      // Virtual screen X
int CharY = 0;      // Virtual screen Y
int ScreenX = 0;    // Screen X
int ScreenY = 0;    // Screen Y

vector <unsigned char> ScreenLines{};	//Enumarates single and double screen rows, each marked by 1 (single line = 0x01, 0x00; double line = 0x01, 0x01)
size_t FirstScreenLineIndex = 0;		//Index of the topmost visible line on the screen in ScreenLines
size_t LastScreenLineIndex = 0;			//Index of the last visible line on the screen in ScreenLines

size_t ScrLeft = 0;
size_t ScrTop = 0;
size_t ScrWidth = 0;
size_t ScrHeight = 0;

bool HasBorders = false;

int NumDirEntries = 0;

const int MaxNumDirEntriesC64 = ((0xa000 - 0x800) / 0x20) - 2; //1214 + header + blocks free
const int MaxNumDirEntriesPET8 = ((0x2000 - 0x400) / 0x20) - 2; //222 + header + blocks free
const int MaxNumDirEntriesPET16 = ((0x4000 - 0x400) / 0x20) - 2; //478 + header + blocks free
const int MaxNumDirEntriesPET32 = ((0x8000 - 0x400) / 0x20) - 2; //990 + header + blocks free

int MaxNumDirEntries = MaxNumDirEntriesC64;

#ifdef DEBUG
    int ThisDirEntry = 0;
#endif

unsigned char CurrentColor = DefaultColor;      //We start with light blue

bool BasicQuote = false;
bool KernalQuote = false;

//bool HeaderText = true;
bool ReverseMode = false;
int CharSet = 0;                        //Upper case = 0, lower case = 1

int NumExtraSpaces = 0;

int NumInserts = 0;

bool CharSetSwitchEnabled = true;

typedef struct tagBITMAPINFOHEADER {
    int32_t biSize;
    int32_t biWidth;
    int32_t biHeight;
    int16_t biPlanes;
    int16_t biBitCount;
    int32_t biCompression;
    int32_t biSizeImage;
    int32_t biXPelsPerMeter;
    int32_t biYPelsPerMeter;
    int32_t biClrUsed;
    int32_t biClrImportant;
} BITMAPINFOHEADER, * LPBITMAPINFOHEADER, * PBITMAPINFOHEADER;

typedef struct tagRGBQUAD {
    unsigned char rgbBlue;
    unsigned char rgbGreen;
    unsigned char rgbRed;
    unsigned char rgbReserved;
} RGBQUAD;

typedef struct tagBITMAPINFO {
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD          bmiColors[1];
} BITMAPINFO, * LPBITMAPINFO, * PBITMAPINFO;

BITMAPINFO BmpInfo;
BITMAPINFOHEADER BmpInfoHeader;

unsigned char DriveFileTypeTable1541[(5 * 3) + 3]{ 0x44,0x53,0x50,0x55,0x52,0x45,0x45,0x52,0x53,0x45,0x4c,0x51,0x47,0x52,0x4c,0x08,0x00,0x00 };
unsigned char DriveFileTypeTable8250[(5 * 3) + 3]{ 0x44,0x53,0x50,0x55,0x52,0x45,0x45,0x52,0x53,0x45,0x4c,0x51,0x47,0x52,0x4c,0x00,0x3f,0x7f };
unsigned char DriveFileTypeTable1581[(6 * 3) + 3]{ 0x44,0x53,0x50,0x55,0x52,0x43,0x45,0x45,0x52,0x53,0x45,0x42,0x4c,0x51,0x47,0x52,0x4c,0x4d,0x00,0x3f,0xff };

bool PETTabStop[40]{};

//----------------------------------------------------------------------------------------------------------------------------------------------------

size_t GetSectorsPerTrack(DiskFormat DF, size_t T)
{
	if (DF == DiskFormat::D81)
	{
		(void)T;
		return 40;
	}

	if (DF == DiskFormat::D82)
	{
		size_t LocalTrack = ((T - 1) % 77) + 1;
		if (LocalTrack <= 39) return 29;
		if (LocalTrack <= 53) return 27;
		if (LocalTrack <= 64) return 25;
		return 23;
	}

	if (T <= 17) return 21;
	if (T <= 24) return 19;
	if (T <= 30) return 18;
	return 17;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void CreateTrackTable()
{
	fill(begin(OutTrack), end(OutTrack), 0);
	OutTrack[1] = 0;

	for (size_t t = 1; t < OutFormatMaxTrack; t++)
	{
		OutTrack[t + 1] = OutTrack[t] + (GetSectorsPerTrack(OutDiskFormat, t) * 256);
	}

	fill(begin(InTrack), end(InTrack), 0);
	InTrack[1] = 0;

	for (size_t t = 1; t < InFormatMaxTrack; t++)
	{
		InTrack[t + 1] = InTrack[t] + (GetSectorsPerTrack(InDiskFormat, t) * 256);
	}
}


//----------------------------------------------------------------------------------------------------------------------------------------------------

string ConvertIntToHextString(const int i, const int hexlen)
{
    std::stringstream hexstream;
    hexstream << setfill('0') << setw(hexlen) << hex << i;
    return hexstream.str();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

int ConvertStringToInt(const string& s)
{
    return stoul(s, nullptr, 10);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

int ConvertHexStringToInt(const string& s)
{
    return stoul(s, nullptr, 16);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

string ConvertHexStringToDecimalString(const string& s)
{
    return to_string(ConvertHexStringToInt(s));
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool IsHexString(const string& s)
{
    return !s.empty() && all_of(s.begin(), s.end(), [](unsigned char c) { return std::isxdigit(c); });
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool IsNumeric(const string& s)
{
    return !s.empty() && find_if(s.begin(), s.end(), [](unsigned char c) { return !isdigit(c); }) == s.end();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool IsValidTrack(int T)
{
    return (T > 0) && ((size_t)T <= OutFormatMaxTrack);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

size_t GetDiskNamePos()
{
    return OutTrack[OutFormatDirTrack] + OutFormatDiskNameOffset;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

size_t GetDiskIdPos()
{
    return OutTrack[OutFormatDirTrack] + OutFormatDiskIdOffset;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool GetBamEntryPosition(size_t T, size_t& EntryPos, int& BitmapBytes)
{
    if ((T == 0) || (T > OutFormatMaxTrack))
    {
        return false;
    }

    if (OutDiskFormat == DiskFormat::D82)
    {
        size_t EntryIndex = T - 1;
        size_t BamSector = (EntryIndex / 50) * 3;
        size_t BamOffset = 6 + ((EntryIndex % 50) * 5);
        EntryPos = OutTrack[OutFormatBamTrack] + (BamSector * 256) + BamOffset;
        BitmapBytes = 4;
        return true;
    }

    if (OutDiskFormat == DiskFormat::D81)
    {
        size_t EntryIndex = T - 1;
        size_t BamSector = 1 + (EntryIndex / 40);
        size_t BamOffset = 0x10 + ((EntryIndex % 40) * 6);
        EntryPos = OutTrack[OutFormatBamTrack] + (BamSector * 256) + BamOffset;
        BitmapBytes = 5;
        return true;
    }

    EntryPos = OutTrack[OutFormatBamTrack] + (T * 4) + ((T > 35) ? (7 * 4) : 0);
    BitmapBytes = 3;
    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

unsigned char GetTrackFreeSectors(const vector<unsigned char>& DiskImage, size_t T)
{
    size_t EntryPos = 0;
    int BitmapBytes = 0;
    if (!GetBamEntryPosition(T, EntryPos, BitmapBytes))
    {
        return 0;
    }
    return DiskImage[EntryPos];
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void SetDiskNameAndId(const string& Name, const string& ID)
{
    if (!Name.empty())
    {
        size_t NamePos = GetDiskNamePos();
        for (size_t i = 0; i < 16; i++)
        {
            OutDisk[NamePos + i] = (i < Name.size()) ? Ascii2DirArt[toupper(Name[i])] : 0xa0;
        }
    }

    if (!ID.empty())
    {
        size_t IdPos = GetDiskIdPos();
        for (size_t i = 0; i < 5; i++)
        {
            OutDisk[IdPos + i] = (i < ID.size()) ? Ascii2DirArt[toupper(ID[i])] : 0xa0;
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ConfigureHost()
{
	for (size_t i = 0; i < argTargetMachine.length(); i++)
	{
			argTargetMachine[i] = tolower(argTargetMachine[i]);
	}

	if (argTargetMachine == "c64")
	{
		MaxNumDirEntries = MaxNumDirEntriesC64;
	}
	else if (argTargetMachine == "pet8")
	{
		MaxNumDirEntries = MaxNumDirEntriesPET8;
		DefaultBorderColor = ColorBlack;
		DefaultBkgColor = ColorBlack;
		DefaultColor = ColorGreen;
		CyclesPerFrame = 20032;
	}
	else if (argTargetMachine == "pet16")
	{
		MaxNumDirEntries = MaxNumDirEntriesPET16;
		DefaultBorderColor = ColorBlack;
		DefaultBkgColor = ColorBlack;
		DefaultColor = ColorGreen;
		CyclesPerFrame = 20032;
	}
	else if (argTargetMachine == "pet32")
	{
		MaxNumDirEntries = MaxNumDirEntriesPET32;
		DefaultBorderColor = ColorBlack;
		DefaultBkgColor = ColorBlack;
		DefaultColor = ColorGreen;
		CyclesPerFrame = 20032;
	}
	else
	{
		return false;
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void ConfigureInFormat(string IT)
{
	if (IT == "d82")
	{
		InDiskFormat = DiskFormat::D82;
		InFormatDirTrack = 39;
		InFormatBamTrack = 38;
		InFormatMaxTrack = 154;
		InFormatDirStartSector = 1;
		InFormatDiskNameOffset = 0x06;
		InFormatDiskIdOffset = 0x18;
		InFormatBitmapBytes = 4;
	}
	else if (IT == "d81")
	{
		InDiskFormat = DiskFormat::D81;
		InFormatDirTrack = 40;
		InFormatBamTrack = 40;
		InFormatMaxTrack = 80;
		InFormatDirStartSector = 3;
		InFormatDiskNameOffset = 0x04;
		InFormatDiskIdOffset = 0x16;
		InFormatBitmapBytes = 5;
	}
	else
	{
		InDiskFormat = DiskFormat::D64;
		InFormatDirTrack = 18;
		InFormatBamTrack = 18;
		InFormatMaxTrack = 40;
		InFormatDirStartSector = 1;
		InFormatDiskNameOffset = 0x90;
		InFormatDiskIdOffset = 0xa2;
		InFormatBitmapBytes = 3;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void ConfigureOutFormat(string OT)
{
    if (OT == "d82")
    {
        OutDiskFormat = DiskFormat::D82;
        OutFormatDirTrack = 39;
        OutFormatBamTrack = 38;
        OutFormatMaxTrack = 154;
        OutFormatDirStartSector = 1;
        OutFormatDiskNameOffset = 0x06;
        OutFormatDiskIdOffset = 0x18;
		OutFormatBitmapBytes = 4;
    }
    else if (OT == "d81")
    {
        OutDiskFormat = DiskFormat::D81;
        OutFormatDirTrack = 40;
        OutFormatBamTrack = 40;
        OutFormatMaxTrack = 80;
        OutFormatDirStartSector = 3;
        OutFormatDiskNameOffset = 0x04;
        OutFormatDiskIdOffset = 0x16;
		OutFormatBitmapBytes = 5;
    }
    else
    {
        OutDiskFormat = DiskFormat::D64;
        OutFormatDirTrack = 18;
        OutFormatBamTrack = 18;
        OutFormatMaxTrack = 40;
        OutFormatDirStartSector = 1;
        OutFormatDiskNameOffset = 0x90;
        OutFormatDiskIdOffset = 0xa2;
		OutFormatBitmapBytes = 3;
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool CreateDirectory(const string& DiskDir)
{
    if (!fs::exists(DiskDir))
    {
        cout << "Creating folder: " << DiskDir << "\n";
        fs::create_directories(DiskDir);
    }

    if (!fs::exists(DiskDir))
    {
        cerr << "***ABORT***\tUnable to create the following folder: " << DiskDir << "\n\n";
        return false;
    }
    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool WriteBinaryFile(string FileName, vector <unsigned char> binfile)
{

    ofstream myFile(FileName + ".bin", ios::out | ios::binary);

    if (myFile.is_open())
    {
        //cout << "Writing " + FileName + ".bin" + "...\n";
        myFile.write((char*)&binfile[0], binfile.size());

        if (!myFile.good())
        {
            cerr << "***ABORT***\tError during writing " << FileName << ".bin\n";
            myFile.close();
            return false;
        }

        //cout << "Done!\n";
        return true;
    }
    else
    {
        cerr << "***ABORT***\tError opening file for writing disk image " << FileName << ".bin\n\n";
        return false;
    }

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool WriteBinaryFile()
{

    ofstream myFile(OutFileName + ".bin", ios::out | ios::binary);

    if (myFile.is_open())
    {
        cout << "Writing " + OutFileName + ".bin" + "...\n";
        myFile.write((char*)&Image[0], (size_t)ImgWidth * ImgHeight * 4);

        if (!myFile.good())
        {
            cerr << "***ABORT***\tError during writing " << OutFileName << "\n";
            myFile.close();
            return false;
        }

        cout << "Done!\n";
        return true;
    }
    else
    {
        cerr << "***ABORT***\tError opening file for writing disk image " << OutFileName << "\n\n";
        return false;
    }

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool WriteDiskImage(const string& DiskName)
{

    string DiskDir{};

    for (size_t i = 0; i <= DiskName.length() - 1; i++)
    {
#if _WIN32 
        if ((DiskName[i] == '\\') || (DiskName[i] == '/'))
        {
            if (DiskDir[DiskDir.length() - 1] != ':')   //Don't try to create root directory
            {
                if (!CreateDirectory(DiskDir))
                    return false;
            }
        }
#elif __APPLE__ || __linux__
        if ((DiskName[i] == '/') && (DiskDir.size() > 0) && (DiskDir != "~"))   //Don't try to create root directory and home directory
        {
            if (!CreateDirectory(DiskDir))
                return false;
        }
#endif
        DiskDir += DiskName[i];
    }

    ofstream myFile(DiskName, ios::out | ios::binary);

    if (myFile.is_open())
    {
        cout << "Writing " + DiskName + "...\n";
        myFile.write((char*)&OutDisk[0], DiskSize);

        if (!myFile.good())
        {
            cerr << "***ABORT***\tError during writing " << DiskName << "\n";
            myFile.close();
            return false;
        }
        
        cout << "Done!\n";
        return true;
    }
    else
    {
        cerr << "***ABORT***\tError opening file for writing disk image " << DiskName << "\n\n";
        return false;
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------

int ReadBinaryFile(const string& FileName, vector<unsigned char>& prg)
{

    if (!fs::exists(FileName))
    {
        return -1;
    }

    prg.clear();

    ifstream infile(FileName, ios_base::binary);

    if (infile.fail())
    {
        return -1;
    }

    infile.seekg(0, ios_base::end);
    int length = infile.tellg();
    infile.seekg(0, ios_base::beg);

    prg.reserve(length);

    copy(istreambuf_iterator<char>(infile), istreambuf_iterator<char>(), back_inserter(prg));

    infile.close();

    return length;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

string ReadFileToString(const string& FileName, bool CorrectFilePath = false)
{

    if (!fs::exists(FileName))
    {
        return "";
    }

    ifstream infile(FileName);

    if (infile.fail())
    {
        return "";
    }

    string str;

    infile.seekg(0, ios::end);
    str.reserve(infile.tellg());
    infile.seekg(0, ios::beg);

    str.assign((istreambuf_iterator<char>(infile)), istreambuf_iterator<char>());

    for (int i = str.length() - 1; i >= 0; i--)        //Do this backwards - we may shorten the string the string
    {
        if (str[i] == '\r')
        {
            str.replace((size_t)i, 1, "");      //Windows does this automatically, remove '\r' (0x0d) chars if string contains any
        }
        else if ((CorrectFilePath) && (str[i] == '\\'))
        {
            str.replace((size_t)i, 1, "/");     //Replace '\' with '/' in file paths, Windows can also handle this
        }
    }

    infile.close();

    return str;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

unsigned int GetPixel(size_t X, size_t Y)
{
    size_t Pos = Y * ((size_t)ImgWidth * 4) + (X * 4);

    unsigned char R = Image[Pos + 0];
    unsigned char G = Image[Pos + 1];
    unsigned char B = Image[Pos + 2];
    //unsigned char A = Image[Pos + 3];

    unsigned int Col = (R << 16) + (G << 8) + B;        //Ignore A

    return Col;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void SetPixel(size_t X, size_t Y, unsigned int Col)
{
    size_t Pos = Y * ((size_t)ImgWidth * 4) + (X * 4);

    unsigned char R = (Col >> 16) & 0xff;
    unsigned char G = (Col >> 8) & 0xff;
    unsigned char B = Col & 0xff;
    unsigned char A = 255;

    Image[Pos + 0] = R;
    Image[Pos + 1] = G;
    Image[Pos + 2] = B;
    Image[Pos + 3] = A;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void SetGifPixel(int X, int Y, unsigned int Col)
{
    int Pos = (Y * GifWidth + X) * 4;

    if (Pos < GifWidth * GifHeight * 4)
    {
        uint8_t* pixel = &GifImage[Pos];

        unsigned char R = (Col >> 16) & 0xff;
        unsigned char G = (Col >> 8) & 0xff;
        unsigned char B = Col & 0xff;
        unsigned char A = 255;

        pixel[0] = R;
        pixel[1] = G;
        pixel[2] = B;
        pixel[3] = A;
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void DrawGifChar(unsigned char Char, unsigned char Col, int GifX, int GifY)
{

    int Color = c64palettes[(PaletteIdx * 16) + DefaultColor];  //Default = light blue
    int BkgColor = c64palettes[(PaletteIdx * 16) + DefaultBkgColor];

	if (Col == DefaultBkgColor)
	{
		return;
	}
	
	if (Col < 0x10)
    {
		if (argTargetMachine == "c64")
		{
			Color = c64palettes[(PaletteIdx * 16) + Col];
		}
    }
	else
	{
		return;
	}


    unsigned int px = Char % 16;    //lower nibble
    unsigned int py = Char / 16;    //upper nibble

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
			if (argTargetMachine == "c64")
			{
				unsigned int CharSetPos = (CharSet * CharSetTab_size / 2) + (py * 8 * 128) + (y * 128) + (px * 8) + x;
	
				if (CharSetTab[CharSetPos] == 1)
				{
					SetGifPixel((size_t)GifX + x, (size_t)GifY + y, Color);
				}
				else
				{
					SetGifPixel((size_t)GifX + x, (size_t)GifY + y, BkgColor);
				}
			}
			else
			{
				unsigned int CharSetPos = (CharSet * PETCharSetTab_size / 2) + (py * 8 * 128) + (y * 128) + (px * 8) + x;
	
				if (PETCharSetTab[CharSetPos] == 1)
				{
					SetGifPixel((size_t)GifX + x, (size_t)GifY + y, Color);
				}
				else
				{
					SetGifPixel((size_t)GifX + x, (size_t)GifY + y, BkgColor);
				}
			}

        }
    }

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void CreateGifFrame(uint32_t Delay)
{
	if (!GifMode)
	{
		return;
	}

	GifFrameCount += Delay / 2;

	unsigned int BorderColor = c64palettes[(PaletteIdx * 16) + DefaultBorderColor];
	BkgColor = c64palettes[(PaletteIdx * 16) + DefaultBkgColor];

	int R0 = (BorderColor >> 16) & 0xff;
	int G0 = (BorderColor >> 8) & 0xff;
	int B0 = BorderColor & 0xff;

	int R1 = (BkgColor >> 16) & 0xff;
	int G1 = (BkgColor >> 8) & 0xff;
	int B1 = BkgColor & 0xff;

	for (size_t y = 0; y < (size_t)GifHeight; y++)
	{
		for (size_t x = 0; x < (size_t)GifWidth; x++)
		{
			size_t Pos = y * ((size_t)GifWidth * 4) + (x * 4);

			if ((y < 35) || (y >= (size_t)GifHeight - 37) || (x < 32) || (x >= (size_t)GifWidth - 32))
			{
				GifImage[Pos + 0] = R0;
				GifImage[Pos + 1] = G0;
				GifImage[Pos + 2] = B0;
			}
			else
			{
				GifImage[Pos + 0] = R1;
				GifImage[Pos + 1] = G1;
				GifImage[Pos + 2] = B1;
			}
			GifImage[Pos + 3] = 255;
		}
	}

	int GifX = ScreenLeft;
	int GifY = ScreenTop;
	int RowIndex = FirstScreenLineIndex;

	while ((size_t)(RowIndex * 80) < ScrRam.size() && GifY < 200 + ScreenTop)
	{
		for (int j = 0; j < 40; j++)
		{
			if (ScrRam[(size_t)(RowIndex * 80) + j] != 0x00)
			{
				DrawGifChar(ScrRam[(size_t)(RowIndex * 80) + j], ColRam[(size_t)(RowIndex * 80) + j], GifX, GifY);
			}
			GifX += 8;
		}

		GifX = ScreenLeft;

		if (ScrRam[(size_t)(RowIndex * 80) + 40] != 0x00)
		{
			GifY += 8;
			for (int j = 40; j < 80; j++)
			{
				if (ScrRam[(size_t)(RowIndex * 80) + j] != 0x20)
				{
					DrawGifChar(ScrRam[(size_t)(RowIndex * 80) + j], ColRam[(size_t)(RowIndex * 80) + j], GifX, GifY);
				}
				GifX += 8;
			}
		}

		GifX = ScreenLeft;
		GifY += 8;

		RowIndex++;
	}

	GifWriteFrame(&Gif, GifImage, GifWidth, GifHeight, Delay);
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void AddCycles(int Cycles)
{
	CycleCount += Cycles;
	
	while (CycleCount >= CyclesPerFrame)
	{
		CreateGifFrame(2);
		CycleCount -= CyclesPerFrame;
	}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool NextLine()
{
	ScreenY++;
	if (ScreenY > 24)
	{
		FirstScreenLineIndex++;
		ScreenY = 24;
		AddCycles(CyclesPerScroll);
		//CreateGifFrame(2);
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void DrawChar(unsigned char Char, unsigned char Col, int PngX, int PngY)
{
    int Color = c64palettes[(PaletteIdx * 16) + DefaultColor];  //Default = light blue
    int BkgColor = c64palettes[(PaletteIdx * 16) + DefaultBkgColor];

	if (Col == DefaultBkgColor)
	{
		return;
	}

	if (Col < 0x10)
	{
		if (argTargetMachine == "c64")
		{
			Color = c64palettes[(PaletteIdx * 16) + Col];
		}
	}
	else
	{
		return;
	}
    
    unsigned int px = Char % 16;    //lower nibble
    unsigned int py = Char / 16;    //upper nibble

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
			if (argTargetMachine == "c64")
			{
				unsigned int CharSetPos = (CharSet * CharSetTab_size / 2) + (py * 8 * 128) + (y * 128) + (px * 8) + x;

				if (CharSetTab[CharSetPos] == 1)
				{
					SetPixel((size_t)PngX + x, (size_t)PngY + y, Color);
				}
				else
				{
					SetPixel((size_t)PngX + x, (size_t)PngY + y, BkgColor);
				}
			}
			else
			{
				unsigned int CharSetPos = (CharSet * PETCharSetTab_size / 2) + (py * 8 * 128) + (y * 128) + (px * 8) + x;

				if (PETCharSetTab[CharSetPos] == 1)
				{
					SetPixel((size_t)PngX + x, (size_t)PngY + y, Color);
				}
				else
				{
					SetPixel((size_t)PngX + x, (size_t)PngY + y, BkgColor);
				}
			}
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void OutputDel()
{
    if (CharX > 0)
    {
        CharX--;
        for (size_t x = CharX; x < 78; x++)
        {
            ScrRam[(size_t)(CharY * 80) + x] = ScrRam[(size_t)(CharY * 80) + x + 1];
            ColRam[(size_t)(CharY * 80) + x] = ColRam[(size_t)(CharY * 80) + x + 1];
        }
        ScrRam[(size_t)(CharY * 80) + 79] = 0x00;					//0x00;
		ColRam[(size_t)(CharY * 80) + 79] = 0xff;					//0xff;

		//Get logical line length
		int LastX = 39;
		if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
		{
			LastX = 79;
		}
		AddCycles(CyclesPerDelete + (LastX - CharX) * 40);
	}
    else if (CharY > 0 && ScreenY > 0)	//Do not let cursor delete beyond the top left corner
    {
        CharY--;

        if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
        {
            CharX = 79;
        }
        else
        {
            CharX = 39;
        }
        ScrRam[(size_t)(CharY * 80) + CharX] = 0x00;				//0x00;
		ColRam[(size_t)(CharY * 80) + CharX] = 0xff;				//0xff;

		AddCycles(CyclesPerDelete + 40);
	}

    if (ScreenX > 0)
    {
        ScreenX--;
    }
    else if (ScreenY > 0)
    {
        ScreenX = 39;
        ScreenY--;
    }

    return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void OutputInsert()
{
	AddCycles(CyclesPerInsert);
	
	//Follow the logic at $e7ee in the C64 KERNAL
	
	//Get logical line length
	int LastX = 39;
	if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
	{
		LastX = 79;
	}

	//Check if logical line ends with a space character
	if (ScrRam[(size_t)(CharY * 80) + LastX] == 0x20)	
	{
		//if last char is space, check if we are on it
		if (LastX == CharX)
		{
			//we are on the last space char, is this the last char of a double line?
			if (LastX == 79)
			{
				return;
			}
			else
			{
				//LastX == 39, CharX == LastX, [LastX] == 0x20 -> single line, make line double line
				for (int i = 40; i < 80; i++)
				{
					ScrRam[(size_t)(CharY * 80) + i] = 0x20;
					ColRam[(size_t)(CharY * 80) + i] = 0x0e;    //c64palettes[(PaletteIdx * 16) + 0x0e]; //light blue
					LastX = 79;
				}
			}
		}
	}
	else
	{
		//Last char of the logical line is not a space char, is it a double line?
		if (LastX == 79)
		{
			return;
		}
		else
		{
			//LastX == 39, [LastX] != 0x20 -> single line, make line double line
			for (int i = 40; i < 80; i++)
			{
				ScrRam[(size_t)(CharY * 80) + i] = 0x20;
				ColRam[(size_t)(CharY * 80) + i] = 0x0e;    //c64palettes[(PaletteIdx * 16) + 0x0e]; //light blue
				LastX = 79;
			}
		}
	}

	//Shift subsequent chars in the logical line and the one under the cursor to the right
	while (LastX > CharX)
	{
		ScrRam[(size_t)(CharY * 80) + LastX] = ScrRam[(size_t)(CharY * 80) + LastX - 1];
		ColRam[(size_t)(CharY * 80) + LastX] = ColRam[(size_t)(CharY * 80) + LastX - 1];
		LastX--;
	}

	//Finally, insert a space under the cursor
	ScrRam[(size_t)(CharY * 80) + CharX] = 0x20;
	ColRam[(size_t)(CharY * 80) + CharX] = CurrentColor;

	//And count number of successful inserts
	NumInserts++;

	return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void OutputToScreen(unsigned char ThisChar)
{
	AddCycles(CyclesPerChar);

	if (ThisChar == 0x22)
	{
		KernalQuote = !KernalQuote;
	}

    size_t Pos = (size_t)(CharY * 80) + CharX;

    if (Pos >= ScrRam.size())
    {
        ScrRam.resize((size_t)(CharY + 1) * 80);
        ColRam.resize((size_t)(CharY + 1) * 80);

        for (size_t i = ScrRam.size() - 80; i < ScrRam.size(); i++)
        {
            ScrRam[i] = 0x00;
            ColRam[i] = 0xff;
        }
    }

    //If this is the LAST char of a single logical line, then link the first 40 characters of the next logical line as the second half of this logical line
	if (CharX == 39)
	{
		if ((size_t)(CharY + 1) * 80 < ScrRam.size())
		{
			
			//Copy next full line to current line + 40: first 40 chars of the next logical line become the second half of this logical line
			for (size_t i = 0; i < 80; i++)
			{
				ScrRam[(size_t)CharY * 80 + 40 + i] = ScrRam[(size_t)CharY * 80 + 80 + i];
				ColRam[(size_t)CharY * 80 + 40 + i] = ColRam[(size_t)CharY * 80 + 80 + i];
			}
			
			//Clear second half of the next logical line as next logical line can only be a single line now
			for (size_t i = 0; i < 40; i++)
			{
				ScrRam[(size_t)(CharY + 1) * 80 + 40 + i] = 0x00;
				ColRam[(size_t)(CharY + 1) * 80 + 40 + i] = 0xff;
			}
			
			//If the next logical line is now empty/blank then erase it/move everything up a line
			if (ScrRam[(size_t)(CharY + 1) * 80] == 0x00 && ScrRam.size() > (size_t)(CharY + 2) * 80)
			{
				ScrRam.erase(ScrRam.begin() + (CharY + 1) * 80, ScrRam.begin() + (CharY + 2) * 80);
				ColRam.erase(ColRam.begin() + (CharY + 1) * 80, ColRam.begin() + (CharY + 2) * 80);
				
				//for (size_t i = (size_t)(CharY + 2) * 80; i < ScrRam.size(); i++)
				//{
				//	ScrRam[i - 80] = ScrRam[i];
				//	ColRam[i - 80] = ColRam[i];
				//}
				
				//And clear last full line
				//for (size_t i = 0; i < 80; i++)
				//{
				//	ScrRam[ScrRam.size() - 80 + i] = 0x00;
				//	ColRam[ColRam.size() - 80 + i] = 0xff;
				//}
			}
		}
	}
	else if (CharX > 39)
	{
        if (ScrRam[(size_t)(CharY * 80) + 40] == 0x00)			//This scenario can only happen if the second half line is yet uninitialized/unused
        {
            for (int i = 40; i < 80; i++)
            {
                ScrRam[(size_t)(CharY * 80) + i] = 0x20;
            }
        }
    }
    else
    {
        if (ScrRam[(size_t)(CharY * 80)] == 0x00)				//This scenario can only happen if this line is yet unused
        {
            for (int i = 00; i < 40; i++)
            {
                ScrRam[(size_t)(CharY * 80) + i] = 0x20;
            }
        }
    }

	ScrRam[Pos] = ThisChar;
	ColRam[Pos] = CurrentColor;

	CharX++;

    if (CharX == 80)
    {
        CharX = 0;
        CharY++;
    }

    ScreenX++;
    if (ScreenX == 40)
    {
        ScreenX = 0;
		NextLine();
    }

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void OutputCR()
{
    NumInserts = 0;
    KernalQuote = false;
    ReverseMode = false;

	AddCycles(434);

	size_t Pos = (size_t)(CharY * 80) + CharX;

	if (Pos >= ScrRam.size())
	{
		ScrRam.resize((size_t)(CharY + 1) * 80);
		ColRam.resize((size_t)(CharY + 1) * 80);

		for (size_t i = ScrRam.size() - 80; i < ScrRam.size(); i++)
		{
			ScrRam[i] = 0x00;
			ColRam[i] = 0xff;
		}
	}

	if (CharX < 40 && ScrRam[(size_t)CharY * 80 + 40] != 0x00)
	{
		//If we are on the first half of a double line then Return will move the cursor two lines down
		ScreenY++;
	}

	CharX = 0;
	CharY++;
	ScreenX = 0;

	if (((size_t)(CharY * 80) >= ScrRam.size()) || (ScrRam[(size_t)(CharY * 80) + CharX] == 0x00))
	{
		OutputToScreen(0x20);	//Prime next line
		CharX = 0;
		ScreenX = 0;
	}

	NextLine();	//Move the cursor to the next line and create a gif frame if the screen moves up

    return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool PETchrout(unsigned char ThisChar)
{
	if (ThisChar < 0x80)
	{
		//---------------------------------------------
		//UNSHIFTED
		//---------------------------------------------

		if (ThisChar == 0x1b)
		{
			NumInserts = 0;
			ReverseMode = false;
			KernalQuote = false;
			AddCycles(150);
			return true;
		}

		if (ThisChar == 0x0d)
		{
			OutputCR();
			return true;
		}
		else if (ThisChar < 0x20)
		{
			if (NumInserts == 0)
			{
				if (ThisChar == 0x14)
				{
					OutputDel();
					return true;
				}
				else
				{
					if (KernalQuote)
					{
						ThisChar |= 0x80;
						if (NumInserts > 0)
						{
							NumInserts--;
						}

						OutputToScreen(ThisChar);
						return true;
					}
					else
					{
						//Not quoted text
						if (ThisChar == 0x12)
						{
							ReverseMode = true;
							AddCycles(170);
							return true;
						}
						else if (ThisChar == 0x13)
						{
							//Home
							AddCycles(CyclesPerChar);

							int i = ScreenY;
							while (i > 0)
							{
								if (CharX >= 40)
								{
									if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
									{
										CharX = 0;
									}
									else
									{
										CharY--;
									}
								}
								else
								{
									CharY--;
									if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
									{
										CharX = 40;
									}
								}
								i--;
							}

							CharX = 0;
							ScreenX = 0;
							ScreenY = 0;
							return true;
						}
						else if (ThisChar == 0x1d)
						{
							//Crsr Right
							AddCycles(CyclesPerChar);

							CharX++;
							if (CharX == 40)
							{
								if (ScrRam[(size_t)(CharY * 80) + CharX] == 0x00)
								{
									CharX = 0;
									CharY++;
								}
							}
							else if (CharX == 80)
							{
								CharX = 0;
								CharY++;
							}

							ScreenX++;
							if (ScreenX == 40)
							{
								ScreenX = 0;
								NextLine();
							}
							return true;
						}
						else if (ThisChar == 0x11)
						{
							//Crsr down -> check if this is a double line, if yes step to next half otherwise step to next line          
							AddCycles(CyclesPerChar);

							CharX += 40;

							if (CharX >= 80)        //First half line
							{
								CharX -= 80;
								CharY++;
							}
							else
							{
								if (ScrRam[(size_t)(CharY * 80) + 40] == 0x00)  //Second half line - check if empty and step to next first half line if it is empty
								{
									CharX -= 40;
									CharY++;
								}
							}

							if (ColRam[CharY * 80] == 0xff)
							{
								ScrRam[CharY * 80] = 0x20;
								ColRam[CharY * 80] = CurrentColor;
							}

							NextLine();
							return true;
						}
						else if (ThisChar == 0x10)
						{
							//erase to end of the logical line (does not appear to update cursor column or line)
							int LastX = 39;
							if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
							{
								LastX = 79;
							}
							for (size_t i = CharX; i <= LastX; i++)
							{
								ScrRam[(size_t)(CharY * 80) + i] = 0x20;
							}
							AddCycles(185 + (LastX - CharX) * 14);
							return true;
						}
						else if (ThisChar == 0x0e)
						{
							//lowercase charset
							AddCycles(CyclesPerChar);
							CharSet = 1;					//CHROUT changes charset unconditionally, without checking whether charset switch is enabled
							return true;
						}
						else if (ThisChar == 0x07)
						{
							//bell/chime
							AddCycles(PETCyclesPerChime);
							return true;
						}
						else if (ThisChar == 0x09)
						{
							//move cursor to next tab stop
							if ((CharX % 40) == 39)
							{
								AddCycles(210);	//end of line, no more tab stops
							}
							else
							{						
								int NumC = 246;
								do
								{
									CharX++;
									ScreenX++;
									NumC += 52;

								} while (!PETTabStop[CharX % 40] && CharX % 40 != 39);

								AddCycles(NumC);
							}
							return true;
						}
					}
				}
			}
			else
			{
				//NumInserts > 0
				ThisChar |= 0x80;
				NumInserts--;

				OutputToScreen(ThisChar);
				return true;
			}
		}
		else
		{
			//$20 <= ThisChar <= $7f
			if (ThisChar == 0x22)
			{
				BasicQuote = !BasicQuote;	//This is done with the ORIGINAL ThisChar, after output to the screen
			}

			ThisChar &= 0x3f;

			if (ReverseMode)
			{
				ThisChar |= 0x80;
			}
			if (NumInserts > 0)
			{
				NumInserts--;
			}
			OutputToScreen(ThisChar);		//KernalQuote gets reversed if the MANIPULATED ThisChar == 0x22
			return true;
		}
	}
	else if (BasicQuote || ThisChar == 0xff)
	{
		//---------------------------------------------
		//SHIFTED
		//---------------------------------------------

		ThisChar &= 0x7f;

		if (ThisChar == 0x1b)
		{
			NumInserts = 0;
			ReverseMode = false;
			KernalQuote = false;
			AddCycles(150);
			return true;
		}

		if (ThisChar == 0x7f)
		{
			ThisChar = 0x5e;
		}

		if (ThisChar < 0x20)
		{
			if (ThisChar == 0x0d)
			{
				//0x8d
				OutputCR();
				return true;
			}
			else
			{
				if (!KernalQuote)
				{
					if (ThisChar == 0x14)
					{
						//0x94 - INSERT
						OutputInsert();
						return true;
					}
					else
					{
						if (NumInserts > 0)
						{
							ThisChar |= 0xC0;

							if (NumInserts > 0)
							{
								NumInserts--;
							}

							OutputToScreen(ThisChar);
							return true;
						}
						else
						{
							if (ThisChar == 0x11)
							{
								//0x91 - cursor UP
								AddCycles(CyclesPerChar);

								if (CharX >= 40)        //Bug fix based on the dir art of Desp-AI-r.d64
								{
									CharX -= 40;
								}
								else if (CharY > 0 && ScreenY > 0)	//Do not let cursos move up beyond top row of screen
								{
									CharY--;
									if (ScrRam[(size_t)(CharY * 80) + 40] != 00)
									{
										CharX += 40;
									}
								}
								if (ScreenY > 0)
								{
									ScreenY--;
								}
								return true;
							}
							else if (ThisChar == 0x12)
							{
								//0x92
								ReverseMode = false;
								AddCycles(170);
								return true;
							}
							else if (ThisChar == 0x1d)
							{
								//0x9d - cursor left
								AddCycles(CyclesPerChar);

								if (ScreenX == 0 && ScreenY == 0)
								{
									return true;
								}

								CharX--;
								if (CharX < 0)
								{
									if (CharY == 0 || ScreenY == 0)
									{
										CharX = 0;
										return true;
									}
									else
									{
										CharY--;
										if (ScrRam[(size_t)(CharY * 80) + 40] == 0x00)
										{
											CharX = 39;
										}
										else
										{
											CharX = 79;
										}
									}
								}

								if (ScreenX > 0)
								{
									ScreenX--;
								}
								else if (ScreenY > 0)
								{
									ScreenX = 39;
									ScreenY--;
								}
								return true;
							}
							else if (ThisChar == 0x13)
							{
								//0x93 - clear screen
								AddCycles(CyclesPerClr);

								int i = ScreenY;
								while (i > 0)
								{
									if (CharX >= 40)
									{
										if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
										{
											CharX = 0;
										}
										else
										{
											CharY--;
										}
									}
									else
									{
										CharY--;
										if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
										{
											CharX = 40;
										}
									}
									i--;
								}

								CharX = 0;
								ScreenX = 0;
								ScreenY = 0;
								for (size_t i = 0; i < ScrRam.size(); i++)
								{
									ScrRam[i] = 0x00;
									ColRam[i] = 0xff;
								}
								return true;
							}
							else if (ThisChar == 0x16)
							{
								//$96 - erase to left (excluding CharX)
								for (size_t i = 0; i < CharX; i++)
								{
									ScrRam[(size_t)(CharY * 80) + i] = 0x20;
								}
								AddCycles(185 + CharX * 14);
								return true;
							}
							else if (ThisChar == 0x0e)
							{
								//$8e - uppercase charset
								CharSet = 0;
								AddCycles(CyclesPerChar);
								return true;
							}
							else if (ThisChar == 0x07)
							{
								//$87 - bell/chime
								AddCycles(PETCyclesPerChime);
								return true;
							}
							else if (ThisChar == 0x09)
							{
								//$89 - set/clear tab stop
								PETTabStop[(size_t)(CharX % 40)] = !PETTabStop[(size_t)(CharX % 40)];
								AddCycles(265);
								return true;
							}
							else
							{
								return true;
							}
						}
					}
				}
				else
				{
					ThisChar |= 0xc0;

					if (NumInserts > 0)
					{
						NumInserts--;
					}

					OutputToScreen(ThisChar);
					return true;
				}
			}
		}
		else
		{
			ThisChar |= 0x40;

			if (ReverseMode)
			{
				ThisChar |= 0x80;
			}

			if (NumInserts > 0)
			{
				NumInserts--;
			}

			OutputToScreen(ThisChar);
			return true;
		}
	}
	else
	{	
		int TokenIndex = ThisChar - 0x80;
		
		if (TokenIndex == NumBasic4Tokens || ThisChar == 0xed)
		{
			if (ThisChar == 0xed)
			{
				string S = BasicTokenNames[TokenIndex];
				for (size_t i = 0; i < S.size(); i++)
				{
					unsigned char B = S[i];
					PETchrout(B);
				}
			}

			OutputCR();
			string S = "?SYNTAX ERROR";
			for (size_t i = 0; i < S.size(); i++)
			{
				unsigned char B = S[i];
				PETchrout(B);
			}
			return false;
		}
		else if (ThisChar == 0xf4 || ThisChar == 0xf9 || ThisChar == 0xfb)
		{
			LastTokenWasError = false;
			AddCycles(PETCyclesEE_FE);
			return true;	//skip these values
		}

		LastTokenWasError = (ThisChar >= 0xdc && ThisChar <= 0xec);

		string BasicCommand = BasicTokenNames[TokenIndex];

		for (size_t i = 0; i < BasicCommand.size(); i++)
		{
			unsigned char B = BasicCommand[i];
			PETchrout(B);
		}

		if (ThisChar >= 0xee)
		{
			AddCycles(PETCyclesEE_FE);
		}

		if (ThisChar == 0xfe)
		{
			AddCycles(PETCyclesPerChime);
		}
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool chrout(unsigned char ThisChar)
{
	if (argTargetMachine != "c64")
	{
		return PETchrout(ThisChar);
	}

    if (ThisChar < 0x80)
    {
        //---------------------------------------------
        //UNSHIFTED
        //---------------------------------------------

        if (ThisChar == 0x0d)
        {       
			OutputCR();
            return true;
        }
        else if (ThisChar < 0x20)
        {
            if (NumInserts == 0)
            {
                if (ThisChar == 0x14)
                {
                    OutputDel();
                    return true;
                }
                else
                {
                    if (KernalQuote)
                    {
                        ThisChar |= 0x80;
                        if (NumInserts > 0)
                        {
                            NumInserts--;
                        }
                        
                        OutputToScreen(ThisChar);
                        return true;
                    }
                    else
                    {
                        //Not quoted text
                        if (ThisChar == 0x12)
                        {
                            ReverseMode = true;
							AddCycles(CyclesPerReverseMode);
							return true;
                        }
                        else if (ThisChar == 0x13)
                        {                       
							//Home
							AddCycles(CyclesPerChar);
                            int i = ScreenY;
                            while (i > 0)
                            {
                                if (CharX >= 40)
                                {
                                    if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
                                    {
                                        CharX = 0;
                                    }
                                    else
                                    {
                                        CharY--;
                                    }
                                }
                                else
                                {
                                    CharY--;
                                    if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
                                    {
                                        CharX = 40;
                                    }
                                }
                                i--;
                            }

							CharX = 0;
                            ScreenX = 0;
                            ScreenY = 0;
                            return true;
                        }
                        else if (ThisChar == 0x1d)
                        {
							//Crsr Right
							AddCycles(CyclesPerChar);
                            CharX++;
                            if (CharX == 40)
                            {
                                if (ScrRam[(size_t)(CharY * 80) + CharX] == 0x00)
                                {
                                    CharX = 0;
                                    CharY++;
                                }
                            }
							else if (CharX == 80)
							{
								CharX = 0;
								CharY++;
							}

                            ScreenX++;
                            if (ScreenX == 40)
                            {
                                ScreenX = 0;
								NextLine();
							}
                            return true;
                        }
                        else if (ThisChar == 0x11)
                        {
							//Crsr down -> check if this is a double line, if yes step to next half otherwise step to next line          
							AddCycles(CyclesPerChar);

							CharX += 40;

                            if (CharX >= 80)        //First half line
                            {
                                CharX -= 80;
                                CharY++;
                            }
                            else
                            {
                                if (ScrRam[(size_t)(CharY * 80) + 40] == 0x00)  //Second half line - check if empty and step to next first half line if it is empty
                                {
                                    CharX -= 40;
                                    CharY++;
                                }
                            }

                            if (ColRam[CharY * 80] == 0xff)
                            {
                                ScrRam[CharY * 80] = 0x20;
                                ColRam[CharY * 80] = CurrentColor;
                            }

							NextLine();
                            return true;
                        }
                        else if (ThisChar == 0x0e)
                        {
							AddCycles(CyclesPerChar);
							//D018 |= 0x02
                            CharSet = 1;					//CHROUT writes $d018 unconditionally, without checking whether charset switch is enabled
                            return true;
                        }
						else if (ThisChar == 0x08)
						{
							//Upper/lower case flag OFF
							AddCycles(CyclesPerChar);

							CharSetSwitchEnabled = false;
							return true;
						}
						else if (ThisChar == 0x09)
						{
							//Upper/lower case flag ON
							AddCycles(CyclesPerChar);

							CharSetSwitchEnabled = true;
							return true;
						}
						else if (ThisChar == 0x05)
                        {
							AddCycles(CyclesPerChar);
							CurrentColor = ColorWhite;
                            return true;
                        }
                        else if (ThisChar == 0x1c)
                        {
							AddCycles(CyclesPerChar);
							CurrentColor = ColorRed;
                            return true;
                        }
                        else if (ThisChar == 0x1e)
                        {
							AddCycles(CyclesPerChar);
							CurrentColor = ColorGreen;
                            return true;
                        }
                        else if (ThisChar == 0x1f)
                        {
							AddCycles(CyclesPerChar);
							CurrentColor = ColorBlue;
                            return true;
                        }
                        //color codes
                        //0x90,0x05,0x1c,0x9f,0x9c,0x1e,0x1f,0x9e
                        //0x81,0x95,0x96,0x97,0x98,0x99,0x9a,0x9b
                    }
                }
            }
            else
            {
                //NumInserts > 0
                ThisChar |= 0x80;
                NumInserts--;

				OutputToScreen(ThisChar);
                return true;
            }
        }
        else
        {
			if (ThisChar == 0x22)
			{
				BasicQuote = !BasicQuote;		//This is done with the ORIGiNAL ThisChar, after output to the screen
			}

			if (ThisChar < 0x60)
			{
				ThisChar &= 0x3f;
			}
			else
			{
				ThisChar &= 0xdf;
			}

            if (ReverseMode)
            {
                ThisChar |= 0x80;
            }
            if (NumInserts > 0)
            {
                NumInserts--;
            }
            OutputToScreen(ThisChar);			//KernalQuote is reversed if the MANIPULATED ThisChar == 0x22
            return true;
        }
    }
    else if (BasicQuote)
    {
        //---------------------------------------------
        //SHIFTED
        //---------------------------------------------

        ThisChar &= 0x7f;

        if (ThisChar == 0x7f)
        {
            ThisChar = 0x5e;
        }
        
        if (ThisChar < 0x20)
        {
            if (ThisChar == 0x0d)
            {
                //0x8d
                OutputCR();
                return true;
            }
            else
            {
                if (!KernalQuote)
                {
                    if (ThisChar == 0x14)
                    {
                        //0x94 - INSERT
                        OutputInsert();
                        return true;
                    }
                    else
                    {
                        if (NumInserts > 0)
                        {
                            ThisChar |= 0xC0;

                            if (NumInserts > 0)
                            {
                                NumInserts--;
                            }

                            OutputToScreen(ThisChar);
                            return true;
                        }
                        else
                        {
                            if (ThisChar == 0x11)
                            {
								//0x91 - cursor UP
								AddCycles(CyclesPerChar);

								if (CharX >= 40)        //Bug fix based on the dir art of Desp-AI-r.d64
                                {
                                    CharX -= 40;
                                }
                                else if (CharY > 0 && ScreenY > 0)	//Do not let cursos move up beyond top row of screen
                                {
                                    CharY--;
                                    if (ScrRam[(size_t)(CharY * 80) + 40] != 00)
                                    {
                                        CharX += 40;
                                    }
                                }
                                if (ScreenY > 0)
                                {
                                    ScreenY--;
                                }
                                return true;
                            }
                            else if (ThisChar == 0x12)
                            {
                                //0x92
                                ReverseMode = false;
								AddCycles(CyclesPerReverseMode);
								return true;
                            }
                            else if (ThisChar == 0x1d)
                            {
								//0x9d - cursor left
								AddCycles(CyclesPerChar);
                                
								if (ScreenX == 0 && ScreenY == 0)
								{
									return true;
								}
								
								CharX--;
                                if (CharX < 0)
                                {
                                    if (CharY == 0 || ScreenY == 0)
                                    {
                                        CharX = 0;
                                        return true;
                                    }
                                    else
                                    {
                                        CharY--;
                                        if (ScrRam[(size_t)(CharY * 80) + 40] == 0x00)
                                        {
                                            CharX = 39;
                                        }
                                        else
                                        {
                                            CharX = 79;
                                        }
                                    }
                                }
                                
                                if (ScreenX > 0)
                                {
                                    ScreenX--;
                                }
                                else if (ScreenY > 0)
                                {
                                    ScreenX = 39;
                                    ScreenY--;
                                }
                                return true;
                            }
                            else if (ThisChar == 0x13)
                            {
								//0x93 - clear screen

								AddCycles(CyclesPerClr);
                                int i = ScreenY;
                                while (i > 0)
                                {
                                    if (CharX >= 40)
                                    {
                                        if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
                                        {
                                            CharX = 0;
                                        }
                                        else
                                        {
                                            CharY--;
                                        }
                                    }
                                    else
                                    {
                                        CharY--;
                                        if (ScrRam[(size_t)(CharY * 80) + 40] != 0x00)
                                        {
                                            CharX = 40;
                                        }
                                    }
                                    i--;
                                }

								CharX = 0;
                                ScreenX = 0;
                                ScreenY = 0;
                                for (size_t i = 0; i < ScrRam.size(); i++)
                                {
                                    ScrRam[i] = 0x00;
                                    ColRam[i] = 0xff;
                                }
                                return true;
                            }
							else
                            {
                                ThisChar |= 0x80;

                                if (ThisChar == 0x90)
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ColorBlack;
                                    return true;
                                }
                                else if (ThisChar == 0x9f)
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ColorCyan;
                                    return true;
                                }
                                else if (ThisChar == 0x9c)
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ColorPurple;
                                    return true;
                                }
                                else if (ThisChar == 0x9e)
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ColorYellow;
                                    return true;
                                }
                                else if (ThisChar == 0x81)
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ColorOrange;
                                    return true;
                                }
                                else if ((ThisChar >= 0x95) && (ThisChar <= 0x9b))
                                {
									AddCycles(CyclesPerChar);
									CurrentColor = ThisChar - 0x8c;
                                    return true;
                                }
                                //color codes
                                //0x90,0x05,0x1c,0x9f,0x9c,0x1e,0x1f,0x9e
                                //0x81,0x95,0x96,0x97,0x98,0x99,0x9a,0x9b

                                if (ThisChar == 0x8e)
                                {
									AddCycles(CyclesPerChar);
									//D018 &= 0xfd
                                    CharSet = 0;			//CHROUT writes $d018 unconditionally, without checking whether charset switch is enabled
                                    return true;
                                }
                            }
                        }
                    }
                }
                else
                {
                    ThisChar |= 0xc0;

                    if (NumInserts > 0)
                    {
                        NumInserts--;
                    }

                    OutputToScreen(ThisChar);
					return true;
                }
            }        
        }
        else
        {
            ThisChar |= 0x40;

            if (ReverseMode)
            {
                ThisChar |= 0x80;
            }

            if (NumInserts > 0)
            {
                NumInserts--;
            }

            OutputToScreen(ThisChar);
            return true;
        }
    }
	else
	{	//Unquoted text, char code > 0x7f - can only happen in header, interpreted as BASIC token and must be converted to BASIC command
		//except 0xff (pi) and 0xcc (syntax error)
		if (ThisChar == 0xff)
		{
			ThisChar = 0x5e | 0x80;		//inverted Pi
			OutputToScreen(ThisChar);
			return true;
		}
		else
		{
			unsigned char TokenIndex = ThisChar - 0x80;

			while (TokenIndex >= NumBasic2Tokens)
			{
				if (TokenIndex == NumBasic2Tokens)
				{
					//0x00 value in the end of the BASIC command table

					OutputCR();
					string S = "?SYNTAX  ERROR";
					for (size_t i = 0; i < S.size(); i++)
					{
						unsigned char B = S[i];
						chrout(B);
					}
					return false;
				}
				else
				{
					TokenIndex -= NumBasic2Tokens;
				}
			}

			string BasicCommand = BasicTokenNames[(size_t)TokenIndex];

			for (size_t i = 0; i < BasicCommand.size(); i++)
			{
				unsigned char B = BasicCommand[i];
				chrout(B);
			}
		}
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool DisplayText(string S)
{
	unsigned char B = 0;

	for (size_t i = 0; i < S.length(); i++)
	{
		B = S[i];
		chrout(B);
	}

	chrout(0x0d);

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool CreatePng()
{
    
	size_t LastEntry = ColRam.size();

    for (size_t i = ColRam.size(); i >= 40; i -= 40)
    {
        if (ColRam[i - 40] != 0xff)
        {
            LastEntry = i;
            break;
        }
    }

    int iNumDirEntries = 0;

    for (size_t i = 0; i < LastEntry; i += 40)
    {
        if ((ColRam[i] != 0xff) || (i % 80 == 0))
        {
            iNumDirEntries++;
        }
    }

    int FirstEntry = 0;

    for (size_t i = 0; i * 80 < ColRam.size(); i++)
    {
        bool EntryUsed = false;
        for (size_t j = 0; j < 80; j++)
        {
            if (ScrRam[(i * 80) + j] != 0x20 && ScrRam[(i * 80) + j] != 0x00)
            {
                if (ColRam[(i * 80) + j] != 0xff && ColRam[(i * 80) + j] != 0x06)
                {
                    EntryUsed = true;
                    break;
                }
            }
        }
        if (!EntryUsed)
        {
            FirstEntry++;
        }
        else
        {
            break;
        }
    }

    ImgWidth = 384;

    ImgHeight = (iNumDirEntries - FirstEntry) > 24 ? ((iNumDirEntries - FirstEntry) * 8) + 72 : 272;

    Image.resize((size_t)ImgWidth * ImgHeight * 4);

    unsigned int BorderColor = c64palettes[(PaletteIdx * 16) + DefaultBorderColor];
    BkgColor = c64palettes[(PaletteIdx * 16) + ColorBlue];

    int R0 = (BorderColor >> 16) & 0xff;
    int G0 = (BorderColor >> 8) & 0xff;
    int B0 = BorderColor & 0xff;

    int R1 = (BkgColor >> 16) & 0xff;
    int G1 = (BkgColor >> 8) & 0xff;
    int B1 = BkgColor & 0xff;

    for (size_t y = 0; y < (size_t)ImgHeight; y++)
    {
        for (size_t x = 0; x < (size_t)ImgWidth; x++)
        {
            size_t Pos = y * ((size_t)ImgWidth * 4) + (x * 4);

            if ((y < 35) || (y >= (size_t)ImgHeight - 37) || (x < 32) || (x >= (size_t)ImgWidth - 32))
            {
                Image[Pos + 0] = R0;
                Image[Pos + 1] = G0;
                Image[Pos + 2] = B0;
            }
            else
            {
                Image[Pos + 0] = R1;
                Image[Pos + 1] = G1;
                Image[Pos + 2] = B1;
            }
            Image[Pos + 3] = 255;
        }
    }

    int PngX = ScreenLeft;
    int PngY = ScreenTop;
    int i = FirstEntry;
    
    while ((size_t)(i * 80) < ScrRam.size())
    {
        for (int j = 0; j < 40; j++)
        {
            if (ScrRam[(size_t)(i * 80) + j] != 0x00)
            {
                DrawChar(ScrRam[(size_t)(i * 80) + j], ColRam[(size_t)(i * 80) + j], PngX, PngY);
            }
            PngX += 8;
        }
        
        PngX = ScreenLeft;
        int OldPngY = PngY;
        
        for (int j = 40; j < 80; j++)
        {
            if ((ScrRam[(size_t)(i * 80) + j] != 0x00) && (ScrRam[(size_t)(i * 80) + j] != 0x20))
            {
                if (OldPngY == PngY)
                {
                    PngY += 8;
                }
                DrawChar(ScrRam[(size_t)(i * 80) + j], ColRam[(size_t)(i * 80) + j], PngX, PngY);
            }
            PngX += 8;
        }

        PngX = ScreenLeft;
        PngY += 8;

        i++;
    }

    unsigned int errorpng = lodepng::encode(OutFileName, Image, ImgWidth, ImgHeight);

    if (errorpng)
    {
        cout << "Error during encoding and saving PNG.\n";
        return false;
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

int CalcNumEntries()
{
    DirTrack = OutFormatDirTrack;
    DirSector = OutFormatDirStartSector;
    DirPos = 2;
    int NE = 0;

    while (DirPos != 0)
    {
        if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] != 0)
        {
            NE++;
        }
        DirPos += 32;
        if (DirPos > 256)
        {
            DirPos -= 256;
            int NT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
            int NS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];
            DirTrack = NT;
            DirSector = NS;

            if (DirTrack == 0)
            {
                DirPos = 0;
            }
        }
    }

    return NE;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

int CalcNumBlocks()
{
	int NumBlocksFree = 0;

	for (size_t i = 1; i <= OutFormatMaxTrack; i++)
	{
		if ((OutDiskFormat == DiskFormat::D82 && i != OutFormatDirTrack) || (i != OutFormatBamTrack && i != OutFormatDirTrack))        //Skip dir and BAM track(s)
		{
			NumBlocksFree += GetTrackFreeSectors(OutDisk, i);
		}
	}

	return NumBlocksFree;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool CreateDirList()
{
	size_t iNumDirEntries = CalcNumEntries();

	unsigned char BlocksHi = 0x00;
	unsigned char BlocksLo = 0x00;

	size_t X = 0;
	size_t Y = 0;

	DirList.clear();
	DirList.resize(31 + (iNumDirEntries * 32) + 32 + 2);		//31 bytes for header + 32 bytes per dir entry + 32 for "blocks free" + 2 for closing link bytes (0x00, 0x00)

	DirEntryBuffer.clear();
	DirEntryBuffer.resize(32);

	//-------------------------------------------
	//		Directory Header
	//-------------------------------------------

	DirTrack = OutFormatDirTrack;
	DirSector = 0;
	DirPos = OutFormatDiskNameOffset;
	
	size_t EntryOffset = OutTrack[DirTrack] + (DirSector * 256) + DirPos;

	for (size_t i = 0; i < 0x1b; i++)
	{
		DirEntryBuffer[i] = 0x20;
	}

	Y = 0;

	while (Y <= 0x16)
	{
		if (Y == 0x16)
		{
			if (OutDisk[EntryOffset + Y] == 0xa0)
			{
				DirEntryBuffer[Y + 2] = 0x31;					//Last ID byte: convert 0xa0 -> 0x31 = '1'
			}
			else
			{
				DirEntryBuffer[Y + 2] = OutDisk[EntryOffset + Y];	//Allow char codes > 0x7f in the header
			}
		}
		else
		{
			if (OutDisk[EntryOffset + Y] == 0xa0)
			{
				DirEntryBuffer[Y + 2] = 0x20;
			}
			else
			{
				DirEntryBuffer[Y + 2] = OutDisk[EntryOffset + Y];	//Allow char codes > 0x7f in the header
			}
		}

		Y++;
	}

	DirEntryBuffer[0x00] = 0x12;		//RVS ON
	DirEntryBuffer[0x01] = 0x22;		//'"'
	DirEntryBuffer[0x12] = 0x22;		//'"'
	DirEntryBuffer[0x13] = 0x20;		//'"'

	size_t DLOffset = 0;

	//DirList[DLOffset++] = 0x01;
	DirList[DLOffset++] = 0x00;			//Address: $0800
	DirList[DLOffset++] = 0x01;
	DirList[DLOffset++] = 0x01;
	DirList[DLOffset++] = BlocksLo;
	DirList[DLOffset++] = 0x00;

	for (Y = 0; Y < 0x19; Y++)
	{
		DirList[DLOffset++] = DirEntryBuffer[Y];
	}
	
	DirList[DLOffset++] = 0x00;				//end of entry

	//-------------------------------------------
	//		Directory Entries
	//-------------------------------------------

	DirSector = OutFormatDirStartSector;
	DirPos = 2;

	bool Finished = false;

	while (!Finished)
	{		
		EntryOffset = OutTrack[DirTrack] + (DirSector * 256) + DirPos;

		if (OutDisk[EntryOffset] != 0)
		{
			//Dir Entry to Buffer

			X = 0x18;

			BlocksHi = OutDisk[EntryOffset + 0x1d];
			
			if (BlocksHi != 0)
			{
				X = 0x16;
			}
			
			BlocksLo = OutDisk[EntryOffset + 0x1c];

			if (X != 0x16)
			{
				if (BlocksLo >= 0x0a)
				{
					X--;
				}

				if (BlocksLo >= 0x64)
				{
					X--;
				}
			}

			for (size_t i = 0; i < 0x1b; i++)
			{
				DirEntryBuffer[i] = 0x20;
			}

			Y = 0x00;

			unsigned char FileType = OutDisk[EntryOffset];

			if ((FileType & 0x40) == 0x40)
			{
				DirEntryBuffer[X + 1] = 0x3c;	//'<'
			}

			if (OutDiskFormat == DiskFormat::D81)
			{
				DirEntryBuffer[X--] = DriveFileTypeTable1581[0x0c + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable1581[0x06 + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable1581[0x00 + (FileType & 0x07)];
			}
			else if (OutDiskFormat == DiskFormat::D82)
			{
				DirEntryBuffer[X--] = DriveFileTypeTable8250[0x0a + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable8250[0x05 + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable8250[0x00 + (FileType & 0x07)];
			}
			else
			{
				DirEntryBuffer[X--] = DriveFileTypeTable1541[0x0a + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable1541[0x05 + (FileType & 0x07)];
				DirEntryBuffer[X--] = DriveFileTypeTable1541[0x00 + (FileType & 0x07)];
			}

			if ((FileType & 0x80) == 0x00)
			{
				DirEntryBuffer[X] = 0x2a;		//'*'
			}

			X--;

			DirEntryBuffer[X--] = 0xa0;

			Y = 0x12;

			while (Y >= 3)
			{
				DirEntryBuffer[X--] = OutDisk[EntryOffset + Y--];
			}

			DirEntryBuffer[X++] = 0x22;			//'"'

			while (X < 0x20)
			{
				if (DirEntryBuffer[X] == 0x22 || DirEntryBuffer[X] == 0xa0)
				{
					break;
				}
				X++;
			}

			DirEntryBuffer[X++] = 0x22;

			while (X < 0x20)
			{
				DirEntryBuffer[X++] &= 0x7f;
			}

			//Buffer to Directory List

			DirList[DLOffset++] = 0x01;
			DirList[DLOffset++] = 0x01;
			DirList[DLOffset++] = BlocksLo;
			DirList[DLOffset++] = BlocksHi;

			for (Y = 0; Y < 0x1b; Y++)
			{
				DirList[DLOffset++] = DirEntryBuffer[Y];
			}

			DirList[DLOffset++] = 0x00;

		}

		DirPos += 32;

		if (DirPos > 256)
		{
			DirPos -= 256;
			int NT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
			int NS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];

			if (NT != 0)
			{
				DirTrack = NT;
				DirSector = NS;
			}
			else
			{
				Finished = true;
			}
		}
		else
		{
			if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] == 0)
			{
				Finished = true;
			}
		}
	}

	//Write "blocks free"

	for (size_t i = 0; i < 0x1b; i++)
	{
		DirEntryBuffer[i] = 0x20;
	}

	string BlocksFree = "BLOCKS FREE.";

	for (size_t i = 0; i < BlocksFree.size(); i++)
	{
		unsigned char B = BlocksFree[i];

		DirEntryBuffer[i] = B;
	}

	int NumBlocksFree = CalcNumBlocks();

	DirList[DLOffset++] = 0x01;
	DirList[DLOffset++] = 0x01;
	DirList[DLOffset++] = NumBlocksFree % 256;
	DirList[DLOffset++] = NumBlocksFree / 256;

	for (Y = 0; Y < 0x1b; Y++)
	{
		DirList[DLOffset++] = DirEntryBuffer[Y];
	}

	DirList[DLOffset++] = 0x00;

	DLOffset = 0x01;
	Y = 0x01;

	int BasicOffset = 0x800;

	if (argTargetMachine != "c64")
	{
		BasicOffset = 0x400;
	}

	while (DirList[DLOffset + Y] != 0)
	{
		Y = 0x04;
		
		while (DirList[DLOffset + Y++] != 0)
		{
		}

		size_t NextOffset = DLOffset + Y;

		DirList[DLOffset] = (unsigned char)(NextOffset % 256);
		DirList[DLOffset + 1] = (unsigned char)(((NextOffset + BasicOffset) / 256) % 256);

		DLOffset = NextOffset;

		Y = 0x01;

	}
#ifdef DEBUG
	WriteBinaryFile(OutFileName, DirList);
#endif // DEBUG

	return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void ListDir()
{
	CreateDirList();

	int iNumDirEntries = CalcNumEntries();

	ScrRam.clear();
	ColRam.clear();

	//80-char long logical lines 
	ScrRam.resize((size_t)(iNumDirEntries + 4 + 8) * 80, 0x00);		//Unused Petscii code - indicates that the line is unused
	ColRam.resize((size_t)(iNumDirEntries + 4 + 8) * 80, 0xff);		//Unused color code - no color change needed

	unsigned char B = 0;
	CharX = 0;
	CharY = 0;

	if (GifMode)
	{
		string S = "";
		if (argTargetMachine == "c64")
		{
			chrout(0x0d);
			CreateGifFrame(2);

			//          0123456789012345678901234567890123456789
			S = "    **** COMMODORE 64 BASIC V2 ****";
			DisplayText(S);
			chrout(0x0d);
			CycleCount = 0;

			//   0123456789012345678901234567890123456789
			S = " 64K RAM SYSTEM  38911 BASIC BYTES FREE";
			DisplayText(S);
			chrout(0x0d);
			CycleCount = 0;

		}
		else
		{
			S = "*** COMMODORE BASIC 4.0";
			DisplayText(S);
			chrout(0x0d);
			CycleCount = 0;

			S = " 31743 BYTES FREE";
			DisplayText(S);
			chrout(0x0d);
			CycleCount = 0;
		}

		//   0123456789012345678901234567890123456789
		S = "READY.";
		DisplayText(S);
		CycleCount = 0;

		CreateGifFrame(20);

		//   0123456789012345678901234567890123456789
		S = "LOAD\"$\",8";
		DisplayText(S);
		chrout(0x0d);
		CycleCount = 0;

		CreateGifFrame(10);

		//   0123456789012345678901234567890123456789
		S = "SEARCHING FOR $";
		DisplayText(S);
		CycleCount = 0;

		CreateGifFrame(50);

		//   0123456789012345678901234567890123456789
		S = "LOADING";
		DisplayText(S);
		CycleCount = 0;

		CreateGifFrame(100);

		//   0123456789012345678901234567890123456789
		S = "READY.";
		DisplayText(S);
		CycleCount = 0;

		CreateGifFrame(10);

		//   0123456789012345678901234567890123456789
		S = "LIST";
		DisplayText(S);
		chrout(0x0d);
		CycleCount = 0;

		CreateGifFrame(20);
	}

	size_t Offset = 0x01;
	unsigned char BasicRamHi = 8;
	if (argTargetMachine != "c64")
	{
		BasicRamHi = 4;
	}
	unsigned char NextHi = DirList[Offset + 1];
	size_t NextOffset = DirList[Offset] + ((NextHi - BasicRamHi) * 256);

	bool ListError = false;

	while (NextHi != 0 && NextOffset < DirList.size() && !ListError)
	{
		int NumBlocks = DirList[Offset + 2] + (DirList[Offset + 3] * 256);

		string BlockCnt = to_string(NumBlocks) + " ";

		if (argTargetMachine != "c64")
		{
			//PET machines push the dir listing 1 char to the right
			chrout(0x20);
		}
		if (NumBlocks == 0)
		{
			AddCycles(CyclesPerBlockCnt0 - CyclesPerChar);			//Numblocks = 0 -> takes 884 cycles: 358 cycles per char, so we need to add 526 cycles here
		}
		else
		{
			AddCycles(CyclesPerBlockCnt - (BlockCnt.size() * CyclesPerChar));
		}

		for (size_t i = 0; i < BlockCnt.size(); i++)
		{
			chrout(BlockCnt[i]);
		}

		size_t Y = 4;

		while (DirList[Offset + Y] != 0)
		{
			unsigned char B = DirList[Offset + Y++];
			//int intB = (int)B;
			//cout << intB;
			if (!chrout(B))
			{
				ListError = true;
				break;
			}
		}
		BasicQuote = false;

		//AddCycles(434- CyclesPerChar);

		chrout(0x0d);

		Offset = NextOffset;
		NextHi = DirList[Offset + 1];
		NextOffset = DirList[Offset] + ((NextHi - BasicRamHi) * 256);
	}

	string ReadyMsg = "READY.";

	for (size_t i = 0; i < ReadyMsg.length(); i++)
	{
		B = ReadyMsg[i];
		chrout(B);
	}
	chrout(0x0d);

	size_t Pos = (size_t)(CharY * 80) + CharX;
	B = ScrRam[Pos];

	if (B == 0x00)
	{
		B = 0x20;
		ColRam[Pos] = CurrentColor;
	}

	ScrRam[Pos] = B ^ 0x80;

	if (GifMode)
	{
		for (int i = 0; i < 8; i++)
		{
			B = B ^ 0x80;
			ScrRam[Pos] = B;

			CreateGifFrame(33);
		}
	}
	
#ifdef DEBUG
	WriteBinaryFile(OutFileName + "ScrRam.bin", ScrRam);
	WriteBinaryFile(OutFileName + "ColRam.bin", ColRam);
#endif

	return;
}


//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ConvertD64ToGif()
{
	const char* GifFileName = OutFileName.c_str();

	GifBegin(&Gif, GifFileName, GifWidth, GifHeight, 2);

	GifMode = true;

	ListDir();

	GifEnd(&Gif);

	cout << "\n";

	return true;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ConvertD64ToPng()
{   
	ListDir();
	
    return CreatePng();
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void MarkSectorAsUsed(vector<unsigned char>& DiskImage,size_t T, size_t S)
{
    size_t NumSectorPtr = 0;
    int NumBitmapBytes = 0;
    if (!GetBamEntryPosition(T, NumSectorPtr, NumBitmapBytes))
    {
        return;
    }
    
    unsigned char NumUnusedSectors = 0;

    //Calculate number of used sectors -before- update
    for (int I = 1; I <= NumBitmapBytes; I++)
    {
        unsigned char B = DiskImage[NumSectorPtr + (size_t)I];
        for (int J = 0; J < 8; J++)
        {
            if (B % 2 == 1)
            {
                NumUnusedSectors++;
            }
            B >>= 1;
        }
    }

    size_t BitPtr = NumSectorPtr + 1 + (S / 8);     //BAM Position for Bit Change
    unsigned char BitToDelete = 1 << (S % 8);       //BAM Bit to be deleted
    
    if ((DiskImage[BitPtr] & BitToDelete) != 0)
    {
        DiskImage[BitPtr] &= (BitToDelete ^ 0xff);
        NumUnusedSectors--;
    }

    DiskImage[NumSectorPtr] = NumUnusedSectors;
    
    //cout << hex << T << "\t" << S << "\t" << (int)NumUnusedSectors << "\n";
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void MarkSectorAsFree(size_t T, size_t S)
{
    size_t NumSectorPtr = 0;
    int NumBitmapBytes = 0;
    if (!GetBamEntryPosition(T, NumSectorPtr, NumBitmapBytes))
    {
        return;
    }

    unsigned char NumUnusedSectors = 0;

    //Calculate number of used sectors -before- update
    for (int I = 1; I <= NumBitmapBytes; I++)
    {
        unsigned char B = OutDisk[NumSectorPtr + (size_t)I];
        for (int J = 0; J < 8; J++)
        {
            if (B % 2 == 1)
            {
                NumUnusedSectors++;
            }
            B >>= 1;
        }
    }

    size_t BitPtr = NumSectorPtr + 1 + (S / 8);     //BAM Position for Bit Change
    unsigned char BitToSet = 1 << (S % 8);          //BAM Bit to be deleted

    if ((OutDisk[BitPtr] & BitToSet) != 1)
    {
        OutDisk[BitPtr] |= BitToSet;
        NumUnusedSectors++;
    }

    OutDisk[NumSectorPtr] = NumUnusedSectors;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void FindNextEmptyDirSector()
{
    LastDirTrack = DirTrack;
    LastDirSector = DirSector;

    while (DirTrack > 0)
    {
		unsigned char NumTrackFreeSectors = GetTrackFreeSectors(OutDisk, DirTrack);
		size_t NumSectorPtr = 0;
		int NumBitmapBytes = 0;
		if (!GetBamEntryPosition(DirTrack, NumSectorPtr, NumBitmapBytes))
		{
			break;
		}

		if (NumTrackFreeSectors == 0 || (NumTrackFreeSectors == 1 && OutDisk[NumSectorPtr + 1] == 0x01))
        {
            if (OutDiskFormat == DiskFormat::D82)
            {
                if (DirTrack >= OutFormatDirTrack && DirTrack < OutFormatMaxTrack)
                {
                    DirTrack++;
                }
                else if (DirTrack == OutFormatMaxTrack)
                {
                    DirTrack = (OutFormatDirTrack > 1) ? (OutFormatDirTrack - 1) : 0;
                }
                else if (DirTrack == OutFormatBamTrack)
                {
                    DirTrack = (DirTrack > 1) ? (DirTrack - 1) : 0;
                }
                else if (DirTrack > 1)
                {
                    DirTrack--;
                }
                else
                {
                    DirTrack = 0;
                }
            }
            else
            {
                if (DirTrack == OutFormatMaxTrack)
                {
                    DirTrack = OutFormatDirTrack-1;
                }
                else if (DirTrack >= OutFormatDirTrack)
                {
                    DirTrack++;
                }
                else if (DirTrack > 1)
                {
                    DirTrack--;
                }
                else
                {
                    DirTrack = 0;
                }
            }

            if (DirTrack == 0)
            {
                break;
            }
        }

        NumSectorsOnTrack = (int)GetSectorsPerTrack(OutDiskFormat, DirTrack);
        DirSector = 1; //Skip the first sector on each track (weird, but sector 0 as next sector in chain on -any- track means end of directory)

        while (DirSector < (size_t)NumSectorsOnTrack)   //last sector on track 18 is sector 18 (out of 0-18)
        {
            //Check in BAM if this is really a free sector
            size_t NumSectorPtr = 0;
            int NumBitmapBytes = 0;
            if (!GetBamEntryPosition(DirTrack, NumSectorPtr, NumBitmapBytes))
            {
                break;
            }
            size_t BitPtr = NumSectorPtr + 1 + (DirSector / 8);     //BAM Position for Bit Change
            unsigned char BitToCheck = 1 << (DirSector % 8);        //BAM Bit to be deleted

            if ((OutDisk[BitPtr] & BitToCheck) != 0)
            {
                //cout << hex << DirTrack << "\t" << DirSector << "\t" << (int)OutDisk[NumSectorPtr] << "\n";

                OutDisk[OutTrack[LastDirTrack] + (LastDirSector * 256) + 0] = DirTrack;
                OutDisk[OutTrack[LastDirTrack] + (LastDirSector * 256) + 1] = DirSector;

                //Make sure the empty sector is actually empty (to avoid unwanted file type attributes)
                for (int i = 0; i < 256; i++)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + i] = 0;
                }
                OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1] = 255;
                DirPos = 2;
                return;
            }
            DirSector++;
        }
    }
    
    //OutTrack 18 is full, no more empty sectors
    DirSector = 0;
    DirPos = 0;
    cout << "***INFO***\tDirectory is full.\n";
    return;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------

void FindNextDirPos() {

    if (DirPos == 0)
    {
        DirPos = 2;
    }
    else
    {
        DirPos += 32;
        if (DirPos > 256)   //This sector is full, let's find the next dir sector
        {
            if ((OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0] > 0) && IsValidTrack(OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0]))
            {
                //This is NOT the last sector in the T:S chain, we are overwriting existing dir entries
                
                int NextT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
                int NextS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];
                
                //if (NextT != 18)
                //{
                //    //DART doesn't support directories outside track 18
                //    DirSector = 0;
                //    DirPos = 0;
                //    cout << "***INFO***\tThis directory sector chain leaves track 18. DART doesn't support directories outside track 18!\n";
                //    return;
                //}
                //else
                //{
                    //Otherwise, go to next dir sector in T:S chain and overwrite first directory entry
                    DirTrack = NextT;
                    DirSector = NextS;
                    DirPos = 2;
                //}
            }
            else
            {
                //We are adding new sectors to the chain
                FindNextEmptyDirSector();
            }
        }
    }
    
    if (DirPos != 0)
    {
        NumDirEntries++;
        if (NumDirEntries == MaxNumDirEntries)
        {
            DirPos = 0;
        }
        else
        {
            MarkSectorAsUsed(OutDisk, DirTrack, DirSector);
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool FindLastUsedDirPos()
{
    //Check if the BAM shows free sectors on track 18
    //if (OutDisk[OutTrack[DirTrack] + (size_t)(18 * 4)] == 0)
    //{
        //cerr << "***ABORT***OutTrack 18 is full. DART is unable to append to this directory.\n";
        //return false;
    //}

    NumDirEntries = 0;

    vector<unsigned char> SectorChain(5000, 0);
    vector<unsigned char> TrackChain(5000, 0);
    
    int ChainIndex = 0;

    TrackChain[ChainIndex] = DirTrack;
    SectorChain[ChainIndex] = DirSector;

    size_t DiskPos = OutTrack[DirTrack] + (DirSector * 256) + 0;

    //First find the last used directory sector
    while ((OutDisk[DiskPos] > 0) && IsValidTrack(OutDisk[DiskPos]))
    {
        NumDirEntries += 8;

        DirTrack = OutDisk[DiskPos + 0];
        DirSector = OutDisk[DiskPos + 1];

        //if (DirTrack != 18)
        //{
            //cerr << "***ABORT***The directory on this disk extends beyond track 18. DART only supports directories on track 18.\n";
            //return false;
        //}

        TrackChain[++ChainIndex] = DirTrack;
        SectorChain[ChainIndex] = DirSector;

        DiskPos = OutTrack[DirTrack] + (DirSector * 256) + 0;
    }

    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0] = 0;
    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1] = 255;

    //Then find last used dir entry slot
    DirPos = (7 * 32) + 2;

    NumDirEntries += 8;

    while (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] == 0)
    {
        DirPos -= 32;
        NumDirEntries--;
        if (DirPos < 0)
        {
            if (ChainIndex > 0)
            {
                DirPos += 256;
                DirTrack = TrackChain[--ChainIndex];
                DirSector = SectorChain[ChainIndex];
            }
            else
            {
                DirPos = 0;               
                break;
            }
        }
    }

    //if (NumDirEntries == MaxNumDirEntries - 1)
    //{
        //cerr << "***ABORT***\tThe target directory already contains the maximum number of " << (dec) << MaxNumDirEntries << " entries. No more entries can be appended!\n";
        //return false;
    //}
    //else
    //{
        return true;
    //}
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
/*
void DeleteOldDir()
{
    //Free up unused dir sectors from old T:S chain in Overwrite Mode
    
    int NextT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
    int NextS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];

    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0] = 0;
    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1] = 0xff;

    while (NextT != 0)
    {
        DirTrack = NextT;
        DirSector = NextS;
        
        NextT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
        NextS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];

        for (int i = 0; i < 256; i++)
        {
            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + i] = 0;
        }
        MarkSectorAsFree(DirTrack, DirSector);
    }
}
*/
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool SkipDirEntries()
{
    DirTrack = OutFormatDirTrack;
    DirSector = OutFormatDirStartSector;
    DirPos = 0;

    size_t DT = DirTrack;
    size_t DS = DirSector;

    if (NumSkippedEntries > 0)
    {       
        //We are looking for the last sector and DirPos to be skipped, FindNextDirPos will find the first unused one

        int NumSkippedSectors = (NumSkippedEntries - 1) / 8;       
        
        DirPos = 2 + ((NumSkippedEntries - 1) % 8) * 32;      //Last used entry to be skipped

        //Skip max. NumSkippedEntries number of entries

        if (NumSkippedSectors > 0)
        {
            while (NumSkippedSectors > 0)
            {
                DT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
                DS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];

                if ((DT > 0) && IsValidTrack(DT))   //Valid track number
                {
                    DirTrack = DT;
                    DirSector = DS;
                    NumSkippedSectors--;
                    NumDirEntries += 8;
                }
                else
                {
                    //Less sectors are used than what we want to skip
                    //We are on the last used dir track, find last used DirPos

                    DirPos = 7 * 32 + 2;
                    while ((OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] == 0) && (DirPos > 0))
                    {
                        DirPos -= 32;
                    }

                    if (DirPos < 0)
                        DirPos = 0;

                    AppendMode = true;
                    NumDirEntries += 1 + (DirPos == 0 ? 0 : (DirPos - 2) / 32);
                    return true;
                }
            }

            NumDirEntries += 1 + (DirPos == 0 ? 0 : (DirPos - 2) / 32);
        }
        else
        {
            while ((OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] == 0) && (DirPos > 0))
            {
                AppendMode = true;
                DirPos -= 32;
            }

            if (DirPos < 0)
                DirPos = 0;

        }

        NumDirEntries = (DirPos == 0 ? 0 : (DirPos - 2) / 32) + 1;

        if (AppendMode)
            return true;

    }

    //Last used entry to be skipped found - now clear the rest of the existing directory

    bool Finished = false;

    DT = DirTrack;
    DS = DirSector;

    unsigned char NT = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 0];
    unsigned char NS = OutDisk[OutTrack[DirTrack] + (DirSector * 256) + 1];

    size_t i = (DirPos != 0) ? DirPos + 32  : 2;

    unsigned char SectorValue = 0xff;

    while (!Finished)
    {
        while (i < 256)
        {
            OutDisk[OutTrack[DT] + (DS * 256) + i++] = 0;
        }

        i = 0;

        OutDisk[OutTrack[DT] + (DS * 256) + 0] = 0;
        OutDisk[OutTrack[DT] + (DS * 256) + 1] = SectorValue;
        
        if (SectorValue == 0)
        {
            MarkSectorAsFree(DT, DS);
        }
        
        SectorValue = 0;       

        if ((NT != 0) && IsValidTrack(NT))
        {
            DT = NT;
            DS = NS;
            NT = OutDisk[OutTrack[DT] + (DS * 256) + 0];
            NS = OutDisk[OutTrack[DT] + (DS * 256) + 1];
        }
        else
        {
            Finished = true;
        }
    }

    return true;
}
//----------------------------------------------------------------------------------------------------------------------------------------------------

void CreateDisk()
{
    if (OutDiskFormat == DiskFormat::D81)
    {
        DiskSize = D81DiskSize;
        OutDisk.clear();
        OutDisk.resize(D81DiskSize, 0);

        // Directory header sector (40:0)
        size_t DirHeaderPos = OutTrack[OutFormatDirTrack];
        OutDisk[DirHeaderPos + 0] = 0x28;
        OutDisk[DirHeaderPos + 1] = 0x03;
        OutDisk[DirHeaderPos + 2] = 0x44;
        OutDisk[DirHeaderPos + 3] = 0x00;

        for (size_t i = 4; i < 0x1d; i++)
        {
            OutDisk[DirHeaderPos + i] = 0xa0;
        }
        OutDisk[DirHeaderPos + 0x19] = 0x33;
        OutDisk[DirHeaderPos + 0x1a] = 0x44;

        // BAM headers (40:1 and 40:2)
        size_t Bam1Pos = OutTrack[OutFormatBamTrack] + 0x100;
        OutDisk[Bam1Pos + 0] = 0x28;
        OutDisk[Bam1Pos + 1] = 0x02;
        OutDisk[Bam1Pos + 2] = 0x44;
        OutDisk[Bam1Pos + 3] = 0xbb;
        OutDisk[Bam1Pos + 4] = 0xc9;
        OutDisk[Bam1Pos + 5] = 0xc4;
        OutDisk[Bam1Pos + 6] = 0xc0;

        size_t Bam2Pos = OutTrack[OutFormatBamTrack] + 0x200;
        OutDisk[Bam2Pos + 0] = 0x00;
        OutDisk[Bam2Pos + 1] = 0xff;
        OutDisk[Bam2Pos + 2] = 0x44;
        OutDisk[Bam2Pos + 3] = 0xbb;
        OutDisk[Bam2Pos + 4] = 0xc9;
        OutDisk[Bam2Pos + 5] = 0xc4;
        OutDisk[Bam2Pos + 6] = 0xc0;

        // Directory first free sector (40:3)
        OutDisk[OutTrack[OutFormatDirTrack] + (3 * 256) + 0] = 0x00;
        OutDisk[OutTrack[OutFormatDirTrack] + (3 * 256) + 1] = 0xff;

        // Fill BAM entries (6 bytes per track: free-count + 5 bitmap bytes)
        for (size_t T = 1; T <= OutFormatMaxTrack; T++)
        {
            size_t BamEntryPos = 0;
            int BamBytes = 0;
            if (!GetBamEntryPosition(T, BamEntryPos, BamBytes))
            {
                continue;
            }

            size_t NumSectors = GetSectorsPerTrack(OutDiskFormat, T);
            OutDisk[BamEntryPos] = (unsigned char)NumSectors;
            for (int i = 0; i < BamBytes; i++)
            {
                OutDisk[BamEntryPos + 1 + i] = 0x00;
            }
            for (size_t S = 0; S < NumSectors; S++)
            {
                size_t BitPtr = BamEntryPos + 1 + (S / 8);
                OutDisk[BitPtr] |= (unsigned char)(1 << (S % 8));
            }
        }

        // Reserve directory/BAM sectors
        MarkSectorAsUsed(OutDisk, 40, 0);	//Header
        MarkSectorAsUsed(OutDisk, 40, 1);	//BAM 1
        MarkSectorAsUsed(OutDisk, 40, 2);	//BAM 2
        MarkSectorAsUsed(OutDisk, 40, 3);	//BAM 3
        return;
    }

    if (OutDiskFormat == DiskFormat::D82)
    {
        DiskSize = D82DiskSize;
        OutDisk.clear();
        OutDisk.resize(D82DiskSize, 0);

        // Directory header sector (39:0)
        size_t DirHeaderPos = OutTrack[OutFormatDirTrack];
        OutDisk[DirHeaderPos + 0] = 0x26;
        OutDisk[DirHeaderPos + 1] = 0x00;
        OutDisk[DirHeaderPos + 2] = 0x43;

        for (size_t i = 6; i < 33; i++)
        {
            OutDisk[DirHeaderPos + i] = 0xa0;
        }

        OutDisk[DirHeaderPos + 27] = 0x32;
        OutDisk[DirHeaderPos + 28] = 0x43;

        // Directory first free sector (39:1)
        OutDisk[OutTrack[OutFormatDirTrack] + 0x100 + 0] = 0x00;
        OutDisk[OutTrack[OutFormatDirTrack] + 0x100 + 1] = 0xff;

        // BAM chain headers on 38:0,3,6,9
        const size_t BamSectors[4] = { 0, 3, 6, 9 };
        const unsigned char BamStart[4] = { 0x01, 0x33, 0x65, 0x97 };
        const unsigned char BamEnd[4] = { 0x33, 0x65, 0x97, 0x9b };
        const unsigned char NextTrack[4] = { 0x26, 0x26, 0x26, 0x27 };
        const unsigned char NextSector[4] = { 0x03, 0x06, 0x09, 0x01 };

        for (size_t i = 0; i < 4; i++)
        {
            size_t BP = OutTrack[OutFormatBamTrack] + (BamSectors[i] * 256);
            OutDisk[BP + 0] = NextTrack[i];
            OutDisk[BP + 1] = NextSector[i];
            OutDisk[BP + 2] = 0x43;
            OutDisk[BP + 3] = 0x00;
            OutDisk[BP + 4] = BamStart[i];
            OutDisk[BP + 5] = BamEnd[i];
        }

        // Fill BAM entries (5 bytes per track: free-count + 4 bitmap bytes)
        for (size_t T = 1; T <= OutFormatMaxTrack; T++)
        {
            size_t BamEntryPos = 0;
            int BamBytes = 0;
            if (!GetBamEntryPosition(T, BamEntryPos, BamBytes))
            {
                continue;
            }

            size_t NumSectors = GetSectorsPerTrack(OutDiskFormat, T);
            OutDisk[BamEntryPos] = (unsigned char)NumSectors;
            for (int i = 0; i < BamBytes; i++)
            {
                OutDisk[BamEntryPos + 1 + i] = 0x00;
            }
            for (size_t S = 0; S < NumSectors; S++)
            {
                size_t BitPtr = BamEntryPos + 1 + (S / 8);
                OutDisk[BitPtr] |= (unsigned char)(1 << (S % 8));
            }
        }

        // Reserve BAM and initial directory sectors
        MarkSectorAsUsed(OutDisk, 38, 0);	//BAM 1
        MarkSectorAsUsed(OutDisk, 38, 3);	//BAM 2
        MarkSectorAsUsed(OutDisk, 38, 6);	//BAM 3
        MarkSectorAsUsed(OutDisk, 38, 9);	//BAM 4
        MarkSectorAsUsed(OutDisk, 39, 0);	//Header
        //MarkSectorAsUsed(OutDisk, 39, 1);
        return;
    }

    size_t CP = OutTrack[OutFormatBamTrack];

    DiskSize = StdDiskSize;
    OutDisk.clear();
    OutDisk.resize(StdDiskSize, 0);

    OutDisk[CP + 0] = 0x12;        //OutTrack 18
    OutDisk[CP + 1] = 0x01;        //Sector 1
    OutDisk[CP + 2] = 0x41;        //'A"

    for (size_t i = OutFormatDiskNameOffset; i < 0xab; i++)        //Name, ID, DOS type
    {
        OutDisk[CP + i] = 0xa0;
    }

    for (size_t i = 4; i < ((size_t)36 * 4); i++)
    {
        OutDisk[CP + i] = 0xff;
    }

    for (size_t i = 1; i < OutFormatDirTrack; i++)
    {
        OutDisk[CP + (i * 4) + 0] = 21;
        OutDisk[CP + (i * 4) + 3] = 31;
    }

    for (size_t i = OutFormatDirTrack; i < 25; i++)
    {
        OutDisk[CP + (i * 4) + 0] = 19;
        OutDisk[CP + (i * 4) + 3] = 7;
    }

    for (size_t i = 25; i < 31; i++)
    {
        OutDisk[CP + (i * 4) + 0] = 18;
        OutDisk[CP + (i * 4) + 3] = 3;
    }

    for (size_t i = 31; i < 36; i++)
    {
        OutDisk[CP + (i * 4) + 0] = 17;
        OutDisk[CP + (i * 4) + 3] = 1;
    }

    OutDisk[CP + ((size_t)OutFormatDirTrack * 4) + 0] = OutFormatDirTrack;
    OutDisk[CP + ((size_t)OutFormatDirTrack * 4) + 1] = 252;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void FixBAM(vector<unsigned char> &DiskImage)
{
    if (OutDiskFormat != DiskFormat::D64)
    {
        return;
    }

    DirTrack = OutFormatDirTrack;
    DirSector = 0;

    //Earlier versions of Sparkle disks don't mark DirArt sectors as "used" in the BAM. So let's follow the directory block chain and mark them off
    while ((DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0] > 0) && IsValidTrack(DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0]))
    {
        int NextT = DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0];
        int NextS = DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 1];

        if ((NextT == (int)OutFormatDirTrack) && (NextS == 0))  //Sparkle 1.x marked last secter in chain with 12:00 instead of 00:FF
        {
            break;
        }
        else
        {
            if (DirTrack == OutFormatDirTrack)
            {
                MarkSectorAsUsed(DiskImage, DirTrack, DirSector);   //Only mark sectors off on track 18, to keep the original number of blocks free
            }
            DirTrack = NextT;
            DirSector = NextS;
        }
    }

    //Mark last sector as used if there is at least one dir entry (this will avoid marking the first sector off if the dir is completely empty)
    if (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 2] != 0)
    {
        if (DirTrack == OutFormatDirTrack)
        {
            MarkSectorAsUsed(DiskImage, DirTrack, DirSector);   //but only if we are still on track 18
        }
    }

    //Correct first two bytes of last sector
    DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0] = 0;
    DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 1] = 0xff;

    //Sparkle 2 and 2.1 disks don't mark the internal directory sectors (18:17 and 18:18) off, let's fix it.
    //Sparkle 2.0 dir(0) = $f7 $ff $73 $00
    //Sparkle 2.1 dir(0) = $77 $7f $63 $00 (same in 3.0+)

    DirTrack = OutFormatDirTrack;
    DirSector = 17;
    if (((DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0] == 0xf7) &&
        (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 255] == 0xff) &&
        (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 254] == 0x73) &&
        (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 253] == 0x00)) ||
        ((DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 0] == 0x77) &&
            (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 255] == 0x7f) &&
            (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 254] == 0x63) &&
            (DiskImage[OutTrack[DirTrack] + (DirSector * 256) + 253] == 0x00)))
    {
        //Sparkle 2.0 or Sparkle 2.1+ disk -> mark 18:17 and 18:18 off (internal directory sectors)
        MarkSectorAsUsed(DiskImage, DirTrack, DirSector);
        MarkSectorAsUsed(DiskImage, DirTrack, DirSector + 1);
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool OpenOutFile()
{
    if ((OutputType == "png") || (OutputType == "gif"))
    {
        CreateDisk();           //PNG output - creating a virtual D64 first from the input file which will then be converted to PNG
    }
    else if ((OutputType == "d64") || (OutputType == "d81") || (OutputType == "d82"))
    {
        DiskSize = ReadBinaryFile(OutFileName, OutDisk);   //Load the output file if it exists

        if (DiskSize < 0)
        {
            //Output file doesn't exits, create an empty disk
            CreateDisk();
        }
        else if (OutDiskFormat == DiskFormat::D64)
        {
            if ((DiskSize != StdDiskSize) && (DiskSize != ExtDiskSize))    //Otherwise make sure the output disk is the correct size
            {
                cerr << "***ABORT***\t Invalid output disk file size!\n";
                return false;
            }
        }
        else if (OutDiskFormat == DiskFormat::D81)
        {
            if (DiskSize != D81DiskSize)
            {
                cerr << "***ABORT***\t Invalid output disk file size!\n";
                return false;
            }
        }
        else if (DiskSize != D82DiskSize)
        {
            cerr << "***ABORT***\t Invalid output disk file size!\n";
            return false;
        }

        FixBAM(OutDisk);        //Earlier Sparkle versions didn't mark DirArt and internal directory sectors off in the BAM
    }

    DirTrack = OutFormatDirTrack;
    DirSector = OutFormatDirStartSector;
    DirPos = 0;             //This will allow to start with the very first dir slot in overwrite mode

    return true;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void CorrectFilePathSeparators()
{
    for (size_t i = 0; i < InFileName.size(); i++)
    {
        if (InFileName[i] == '\\')
        {
            InFileName.replace(i, 1, "/");     //Replace '\' with '/' in file paths, Windows can also handle this
        }
    }

    for (size_t i = 0; i < OutFileName.size(); i++)
    {
        if (OutFileName[i] == '\\')
        {
            OutFileName.replace(i, 1, "/");     //Replace '\' with '/' in file paths, Windows can also handle this
        }
    }
}

//----------------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM D64
//----------------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromDiskImage()
{
    vector <unsigned char> InDisk;

    if (ReadBinaryFile(InFileName, InDisk) == -1)
    {
        cerr << "***ABORT***\tUnable to open the following DirArt file: " << InFileName << "\n";
        return false;
    }
    else if (InDiskFormat == DiskFormat::D64 && InDisk.size() != StdDiskSize && InDisk.size() != ExtDiskSize)
    {
        cerr << "***ABORT***\tInvalid D64 DirArt file size: " << dec << InDisk.size() << " byte(s)\n";
        return false;
    }
	else if (InDiskFormat == DiskFormat::D81 && InDisk.size() != D81DiskSize)
	{
		cerr << "***ABORT***\tInvalid D81 DirArt file size: " << dec << InDisk.size() << " byte(s)\n";
		return false;
	}
	else if (InDiskFormat == DiskFormat::D82 && InDisk.size() != D82DiskSize)
	{
		cerr << "***ABORT***\tInvalid D82 DirArt file size: " << dec << InDisk.size() << " byte(s)\n";
		return false;
	}

    size_t OutNamePos = GetDiskNamePos();
    size_t OutIdPos = GetDiskIdPos();

    if (InDisk[OutTrack[InFormatDirTrack] + InFormatDiskNameOffset] != 0xa0)       //Import directory header only if one exists in input disk image
    {
        if (!argDiskName.empty())
        {
            cout << "***INFO***\tDisk name is imported from D64 source file. Ignoring option -n\n";
        }

        for (int i = 0; i < 16; i++)
        {
            OutDisk[OutNamePos + i] = InDisk[InTrack[InFormatDirTrack] + InFormatDiskNameOffset + i];
        }
    }
    else if (!argDiskName.empty())          //Otherwise, check if disk name is specified in command line
    {
        for (size_t i = 0; i < 16; i++)
        {
            if (i < argDiskName.size())
            {
                OutDisk[OutNamePos + i] = Ascii2DirArt[toupper(argDiskName[i])];
            }
            else
            {
                OutDisk[OutNamePos + i] = 0xa0;
            }
        }
    }

    if (InDisk[OutTrack[InFormatDirTrack] + InFormatDiskIdOffset] != 0xa0)       //Import directory ID only if one exists in input disk image
    {
        if (!argDiskID.empty())
        {
            cout << "***INFO***\tDisk ID is imported from D64 source file. Ignoring option -n\n";
        }

        for (int i = 0; i < 5; i++)
        {
            OutDisk[OutIdPos + i] = InDisk[InTrack[InFormatDirTrack] + InFormatDiskIdOffset + i];
        }
    }
    else if (!argDiskID.empty())            //Otherwise, check if disk ID is specified in command line
    {
        for (size_t i = 0; i < 5; i++)
        {
            if (i < argDiskID.size())
            {
                OutDisk[OutIdPos + i] = Ascii2DirArt[toupper(argDiskID[i])];
            }
            else
            {
                OutDisk[OutIdPos + i] = 0xa0;
            }
        }
    }
    
    //DirTrack = 18;
    //DirSector = 1;

    size_t Trk = InFormatDirTrack;
    size_t Sct = InFormatDirStartSector;

    //bool DirFull = false;
    size_t InPtr{};

    //Copy Dir Entries until
    //(1) Finished (Trk==0) OR
    //(2) Max number of Dir Entries reached OR
    //(3) OutDisk is full (DirPos == 0)

    while ((NumDirEntries < MaxNumDirEntries) && (Trk != 0))
    {
        InPtr = InTrack[Trk] + (Sct * 256);
        int b = 2;
        while ((b < 256) && (NumDirEntries < MaxNumDirEntries))
        {
            if (InDisk[InPtr + b] != 0)
            {
                EntryIndex++;

                if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
                {
                    FindNextDirPos();

                    if (DirPos != 0)
                    {
                        //Update file type indicator
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos] = InDisk[InPtr + b];
                        
                        //Update dir entry's name and block size, skipping Trk:Sct pointer
                        for (int i = 3; i < 30; i++)
                        {
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + i] = InDisk[InPtr + b + i];
                        }
                    }
                    else
                    {
                        //return true;
                        break;
                    }
                }
            }
            b += 32;
        }

        if (DirPos == 0)
        {
            break;
        }

        Trk = InDisk[InPtr];
        Sct = InDisk[InPtr + 1];
    }

    //Copy BAM if the output is PNG or GIF. Do NOT copy if output is D64 - we don't want to overwrite the existing BAM.
    if ((OutputType == "png") || (OutputType == "gif"))
    {
        for (int i = 0; i < 72; i++)
        {
            OutDisk[OutTrack[OutFormatDirTrack] + i] = InDisk[OutTrack[InFormatDirTrack] + i];
        }
        //Skip track 18 - some imported D64s have a faulty BAM, track 18 is not included in free block count and we need the correct one there
        for (int i = 76; i < 144; i++)
        {
            OutDisk[OutTrack[OutFormatDirTrack] + i] = InDisk[OutTrack[InFormatDirTrack] + i];
        }
        FixBAM(OutDisk);       //In case we imported from an old Sparkle disk...
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM TXT
//----------------------------------------------------------------------------------------------------------------------------------------------------

void AddTxtDirEntry(string TxtDirEntry) {

    //Define file type and T:S if not yet denifed
    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
    {
        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
    }
    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
    {
        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
    }

    //Remove vbNewLine characters and add 16 SHIFT+SPACE tail characters
    for (int i = 0; i < 16; i++)
    {
        TxtDirEntry += 0xa0;
    }

    //Copy only the first 16 characters of the edited TxtDirEntry to the OutDisk Directory
    for (int i = 0; i < 16; i++)
    {
        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Ascii2DirArt[toupper(TxtDirEntry[i])];
    }

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromTxt()
{

    DirArt = ReadFileToString(InFileName);

    if (DirArt.empty())
    {
        cerr << "***ABORT***\tUnable to open the following DirArt file: " << InFileName << "\n";
        return false;
    }

    string delimiter = "\n";

    while (DirArt.find(delimiter) != string::npos)
    {
        DirEntry = DirArt.substr(0, DirArt.find(delimiter));
        DirArt.erase(0, DirArt.find(delimiter) + delimiter.length());
        FindNextDirPos();
        if (DirPos != 0)
        {
            AddTxtDirEntry(DirEntry);
        }
        else
        {
            return true;
        }
    }

    if (!DirArt.empty())
    {
        EntryIndex++;

        if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
        {
            FindNextDirPos();

            if (DirPos != 0)
            {
                AddTxtDirEntry(DirArt);
            }
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM PRG AND OTHER BINARY
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromBinary() {

    vector<unsigned char> DA;

    if (ReadBinaryFile(InFileName, DA) == -1)
    {
        cerr << "***ABORT***\tUnable to open the following DirArt file: " << InFileName << "\n";
        return false;
    }
    else if (DA.size() == 0)
    {
        cerr << "***ABORT***\tThe DirArt file is 0 bytes long.\n";
        return false;
    }

    size_t DAPtr = (InputType == "prg") ? 2 : 0;
    size_t EntryStart = DAPtr;
    while (DAPtr <= DA.size())
    {
        if (((DAPtr == DA.size()) && (DAPtr != EntryStart)) || (DAPtr == EntryStart + 16) || (DAPtr < DA.size() && (DA[DAPtr] == 0xa0)))
        {
            EntryIndex++;

            if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
            {
                FindNextDirPos();

                if (DirPos != 0)
                {
                    //Define file type and T:S if not yet denifed
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                    }
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                    }

                    for (size_t i = 0; i < 16; i++)                 //Fill dir entry with 0xa0 chars first
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = 0xa0;
                    }

                    for (size_t i = 0; i < DAPtr - EntryStart; i++) //Then copy dir entry
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[DA[EntryStart + i]];
                    }

                }
                else
                {
                    return true;
                }
            }

            while ((DAPtr < DA.size()) && (DAPtr < EntryStart + 39) && (DA[DAPtr] != 0xa0))
            {
                DAPtr++;        //Find last char of screen row (start+39) or first $a0-byte if sooner
            }

            EntryStart = DAPtr + 1; //Start of next line
        }
        DAPtr++;
    }
    
    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM C
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool AddCArrayDirEntry(int RowLen)
{
    DirEntryAdded = false;

    if (DirEntry.find(0x0d) != string::npos)        //Make sure 0x0d is removed from end of string
    {
        DirEntry = DirEntry.substr(0, DirEntry.find(0x0d));
    }

    string Entry[16];
    size_t EntryStart = 0;
    int NumEntries = 0;
    string delimiter = ",";

    while ((EntryStart = DirEntry.find(delimiter)) != string::npos)
    {
        if (!DirEntry.substr(0, EntryStart).empty())
        {
            Entry[NumEntries++] = DirEntry.substr(0, EntryStart);
        }

        DirEntry.erase(0, EntryStart + delimiter.length());

        if (NumEntries == RowLen)   //Max row length reached, ignore rest of the char row
        {
            break;
        }
    }

    if ((NumEntries < 16) && (!DirEntry.empty()))
    {
        for (size_t i = 0; i < DirEntry.length(); i++)
        {
            string S = DirEntry.substr(0, 1);
            DirEntry.erase(0, 1);
            if (IsNumeric(S))
            {
                Entry[NumEntries] += S;
            }
            else
            {
                break;
            }

        }
        NumEntries++;
    }

    if (NumEntries == RowLen)       //Ignore rows that are too short.
    {
        unsigned char bEntry[16]{};
        bool AllNumeric = true;
        int V = 0;

        for (int i = 0; i < NumEntries; i++)
        {
            string prefix = Entry[i].substr(0, 2);
            if ((prefix == "0x") || (prefix == "&h"))
            {
                Entry[i].erase(0, 2);
                if (IsHexString(Entry[i]))
                {
                    bEntry[V++] = ConvertHexStringToInt(Entry[i]);
                }
                else
                {
                    AllNumeric = false;
                    break;
                }
            }
            else if (Entry[i].substr(0, 1) == "&")
            {
                Entry[i].erase(0, 1);
                if (IsHexString(Entry[i]))
                {
                    bEntry[V++] = ConvertHexStringToInt(Entry[i]);
                }
                else
                {
                    AllNumeric = false;
                    break;
                }
            }
            else
            {
                if (IsNumeric(Entry[i]))
                {
                    bEntry[V++] = ConvertStringToInt(Entry[i]);
                }
                else
                {
                    AllNumeric = false;
                    break;
                }
            }
        }

        if (AllNumeric)
        {
            EntryIndex++;

            if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
            {
                FindNextDirPos();

                if (DirPos != 0)
                {
                    //Define file type and T:S if not yet denifed
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                    }
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                    }

                    for (size_t i = 0; i < 16; i++)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[bEntry[i]];
                    }

                    DirEntryAdded = true;

                }
                else
                {
                    return false;
                }
            }
        }
    }

    return true;

}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromCArray() {

    string DA = ReadFileToString(InFileName);

    if (DA.empty())
    {
        cerr << "***ABORT***\tUnable to open the following DirArt file: " << InFileName << "\n";
        return false;
    }

    //Convert the whole string to lower case for easier processing
    for (size_t i = 0; i < DA.length(); i++)
    {
        DA[i] = tolower(DA[i]);
    }

    //unsigned char* BinFile = new unsigned char[6*256];
    const char* findmeta = "meta:";
    size_t indexMeta = DA.find(findmeta);

    string sRowLen = "0";
    string sRowCnt = "0";

    if (indexMeta != string::npos)
    {
        size_t i = indexMeta;
        while ((i < DA.length()) && (DA[i] != ' '))     //Skip META:
        {
            i++;
        }

        while ((i < DA.length()) && (DA[i] == ' '))     //Skip SPACE between values
        {
            i++;
        }

        while ((i < DA.length()) && (DA[i] != ' '))
        {
            sRowLen += DA[i++];
        }

        while ((i < DA.length()) && (DA[i] == ' '))     //Skip SPACE between values
        {
            i++;
        }

        while ((i < DA.length()) && (DA[i] != ' '))
        {
            sRowCnt += DA[i++];
        }
    }

    int RowLen = min(ConvertStringToInt(sRowLen), 16);
    int RowCnt = min(ConvertStringToInt(sRowCnt), MaxNumDirEntries);

    size_t First = DA.find('{');
    //size_t Last = DA.find('}');

    DA.erase(0, First + 1);

    string LineBreak = "\n";
    size_t CALineStart = 0;
    int NumRows = 0;
    bool DirFull = false;

    while (((CALineStart = DA.find(LineBreak)) != string::npos) && (NumRows < RowCnt))
    {
        DirEntry = DA.substr(0, CALineStart);     //Extract one dir entry

        if (!AddCArrayDirEntry(RowLen))
        {
            DirFull = true;
            break;
        }

        DA.erase(0, CALineStart + LineBreak.length());

        if (DirEntryAdded)
        {
            NumRows++;
        }
    }

    if ((!DirFull) && (NumRows < RowCnt))
    {
        DirEntry = DA;
        AddCArrayDirEntry(RowLen);
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM ASM
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool AddAsmDirEntry(string AsmDirEntry)
{
    for (size_t i = 0; i < AsmDirEntry.length(); i++)
    {
        AsmDirEntry[i] = tolower(AsmDirEntry[i]);
    }

    string EntrySegments[5];
    string delimiter = "\"";        // = " (entry gets split at quotation marks) NOT A BUG, DO NOT CHANGE THIS
    int NumSegments = 0;

    for (int i = 0; i < 5; i++)
    {
        EntrySegments[i] = "";
    }

    while ((AsmDirEntry.find(delimiter) != string::npos) && (NumSegments < 4))
    {
        EntrySegments[NumSegments++] = AsmDirEntry.substr(0, AsmDirEntry.find(delimiter));
        AsmDirEntry.erase(0, AsmDirEntry.find(delimiter) + delimiter.length());
    }
    EntrySegments[NumSegments++] = AsmDirEntry;

    //EntrySegments[0] = '[name =' OR '[name = @'
    //EntrySegments[1] = 'text' OR '\$XX\$XX\$XX'
    //EntrySegments[2] = 'type ='
    //EntrySegments[3] = 'del' OR 'prg' etc.
    //EntrySegments[4] = ']'

    if (NumSegments > 1)
    {
        if ((EntrySegments[0].find('[') != string::npos) && (EntrySegments[0].find("name") != string::npos) && (EntrySegments[0].find('=') != string::npos))
        {
            //FileType = 0x80;  //DEL default file type

            if (NumSegments > 3)
            {
                if ((EntrySegments[2].find("type") != string::npos) && (EntrySegments[2].find('=') != string::npos))
                {
                    if (EntrySegments[3] == "*seq")
                    {
                        FileType = 0x01;
                    }
                    else if (EntrySegments[3] == "*prg")
                    {
                        FileType = 0x02;
                    }
                    else if (EntrySegments[3] == "*usr")
                    {
                        FileType = 0x03;
                    }
                    else if (EntrySegments[3] == "del<")
                    {
                        FileType = 0xc0;
                    }
                    else if (EntrySegments[3] == "seq<")
                    {
                        FileType = 0xc1;
                    }
                    else if (EntrySegments[3] == "prg<")
                    {
                        FileType = 0xc2;
                    }
                    else if (EntrySegments[3] == "usr<")
                    {
                        FileType = 0xc3;
                    }
                    else if (EntrySegments[3] == "rel<")
                    {
                        FileType = 0xc4;
                    }
                    else if (EntrySegments[3] == "seq")
                    {
                        FileType = 0x81;
                    }
                    else if (EntrySegments[3] == "prg")
                    {
                        FileType = 0x82;
                    }
                    else if (EntrySegments[3] == "usr")
                    {
                        FileType = 0x83;
                    }
                    else if (EntrySegments[3] == "rel")
                    {
                        FileType = 0x84;
                    }
                    else
                    {
                        FileType = 0x80;
                    }
                }
            }
            else
            {
                FileType = 0x80;    //Default file type is DEL
            }
            
            EntryIndex++;

            if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
            {
                FindNextDirPos();

                if (DirPos != 0)
                {

                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;          //Always overwrite FileType

                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exit
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                    }

                    if (EntrySegments[0].find('@') != string::npos)
                    {
                        //Numeric entry
                        unsigned char Entry[16];
                        string Values[16];

                        //Fill array with 16 SHIFT+SPACE characters
                        fill_n(Entry, 16, 0xa0);
                        fill_n(Values, 16, "");

                        int NumValues = 0;
                        delimiter = "\\";
                        while ((EntrySegments[1].find(delimiter) != string::npos) && (NumValues < 15))
                        {
                            string ThisValue = EntrySegments[1].substr(0, EntrySegments[1].find(delimiter));
                            if (!ThisValue.empty())
                            {
                                Values[NumValues++] = ThisValue;
                            }
                            EntrySegments[1].erase(0, EntrySegments[1].find(delimiter) + delimiter.length());
                        }
                        Values[NumValues++] = EntrySegments[1];

                        int Idx = 0;

                        for (int v = 0; v < NumValues; v++)
                        {
                            if (!Values[v].empty())
                            {
                                unsigned char NextChar = 0x20;          //SPACE default char - if conversion is not possible
                                if (Values[v].find('$') == 0)
                                {
                                    //Hex Entry
                                    Values[v].erase(0, 1);
                                    if (IsHexString(Values[v]))
                                    {
                                        NextChar = ConvertHexStringToInt(Values[v]);
                                    }
                                    else
                                    {
                                        break;
                                    }
                                }
                                else
                                {
                                    //Decimal Entry
                                    if (IsNumeric(Values[v]))
                                    {
                                        NextChar = ConvertStringToInt(Values[v]);
                                    }
                                    else
                                    {
                                        break;
                                    }
                                }
                                Entry[Idx++] = NextChar;
                                if (Idx == 16)
                                {
                                    break;
                                }
                            }
                        }
                        for (size_t i = 0; i < 16; i++)
                        {
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[Entry[i]];
                        }
                    }
                    else
                    {
                        //Text Entry, pad it with inverted space
                        //Fill the slot first with $A0
                        for (size_t i = 0; i < 16; i++)
                        {
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = 0xa0;
                        }
                        string ThisEntry = EntrySegments[1];
                        for (size_t i = 0; (i < ThisEntry.length()) && (i < 16); i++)
                        {
                            unsigned char NextChar = toupper(ThisEntry[i]);
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Ascii2DirArt[NextChar];
                        }
                    }
                }
                else
                {
                    return false;
                }
            }
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool AddAsmDiskParameters()
{
    bool QuoteOn = false;
    for (size_t i = 0; i < DirEntry.length(); i++)
    {
        if (DirEntry[i] == '\"')
        {
            QuoteOn = !QuoteOn;
        }
        else if (!QuoteOn)
        {
            DirEntry[i] = tolower(DirEntry[i]);
        }
    }

    string DiskName = "";
    string delimiter = "filename";

    if (DirEntry.find(delimiter) != string::npos)
    {
        DiskName = DirEntry;
        DiskName.erase(0, DiskName.find(delimiter) + delimiter.length());
        DirEntry.erase(DirEntry.find(delimiter), DirEntry.find(delimiter) + delimiter.length());
        
        if (DiskName.find('\"') != string::npos)
        {
            DiskName = DiskName.substr(DiskName.find('\"') + 1);
            if (DiskName.find('\"') != string::npos)
            {
                DiskName = DiskName.substr(0, DiskName.find('\"'));
            }
            else
            {
                DiskName = "";
            }
        }
        else
        {
            DiskName = "";
        }
    }

    if (!DiskName.empty())
    {
        OutFileName = DiskName;

        CorrectFilePathSeparators();        //Replace "\" with "/" which is recognized by Windows as well
    }

    //Find the input file's extension
    int ExtStart = InFileName.length();

    for (int i = OutFileName.length() - 1; i >= 0; i--)
    {
        if (OutFileName[i] == '/')
        {
            //We've reached a path separator before a "." -> no extension
            break;
        }
        else if (OutFileName[i] == '.')
        {
            ExtStart = i + 1;
            break;
        }
    }

    OutputType = "";

    for (size_t i = ExtStart; i < OutFileName.length(); i++)
    {
        OutputType += tolower(OutFileName[i]);
    }

    if ((OutputType != "png") && (OutputType != "gif") && (OutputType != "d64") && (OutputType != "d81") && (OutputType != "d82"))
    {
        cerr << "***ABORT***\tUnrecognized output file type: " << OutFileName << "\n";
        return false;
    }

	ConfigureOutFormat(OutputType);
    CreateTrackTable();

    if (!OpenOutFile())
        return false;

    cout << "***INFO***\tImport target " << OutFileName << " specified in ASM source file. Ignoring option -o\n";

    if ((OutputType == "d64") || (OutputType == "d81") || (OutputType == "d82"))
    {
        if (AppendMode)
        {
            cout << "Import mode: Append, skipping all existing directory entries in " + OutFileName + "\n";

            if (!FindLastUsedDirPos())
                return false;
        }
        else
        {
            if (!SkipDirEntries())
                return false;    //Currently there is no failure mode in SkipDirEntries()...

            if (AppendMode)
            {
                cout << "Import mode: Append, skipping all " + to_string(NumDirEntries) + " existing directory entries in " + OutFileName + "\n";
            }
            else
            {
                cout << "Import mode: Overwrite";
                if (NumSkippedEntries > 0)
                {
                    cout << ", skipping " + argSkippedEntries + " directory " + ((NumSkippedEntries == 1) ? "entry in " : "entries in ") + OutFileName + "\n";
                }
                else
                {
                    cout << "\n";
                }
            }
        }
    }

    string DirHeader = "";
    delimiter = "name";
    if (DirEntry.find(delimiter) != string::npos)
    {
        DirHeader = DirEntry;
        DirHeader.erase(0, DirHeader.find(delimiter) + delimiter.length());
        
        if (DirHeader.find('\"') != string::npos)
        {
            DirHeader = DirHeader.substr(DirHeader.find('\"') + 1);
            if (DirHeader.find('\"') != string::npos)
            {
                DirHeader = DirHeader.substr(0, DirHeader.find('\"'));
            }
            else
            {
                DirHeader = "";
            }
        }
        else
        {
            DirHeader = "";
        }
    }

    size_t OutNamePos = GetDiskNamePos();
    size_t OutIdPos = GetDiskIdPos();

    if (!DirHeader.empty())
    {
        if (!argDiskName.empty())
        {
            cout << "***INFO***\tDisk name \"" << DirHeader << "\" specified in ASM source file. Ignoring option -n\n";
        }

        for (size_t i = 0; i < 16; i++)
        {
            if (i < DirHeader.size())
            {
                OutDisk[OutNamePos + i] = Ascii2DirArt[toupper(DirHeader[i])];
            }
            else
            {
                OutDisk[OutNamePos + i] = 0xa0;
            }
        }
    }
    else if (!argDiskName.empty())
    {
        for (size_t i = 0; i < 16; i++)
        {
            if (i < argDiskName.size())
            {
                OutDisk[OutNamePos + i] = Ascii2DirArt[toupper(argDiskName[i])];
            }
            else
            {
                OutDisk[OutNamePos + i] = 0xa0;
            }
        }
    }

    string DirID = "";
    delimiter = "id";
    if (DirEntry.find(delimiter) != string::npos)
    {
        DirID = DirEntry;
        DirID.erase(0, DirID.find(delimiter) + delimiter.length());

        if (DirID.find('\"') != string::npos)
        {
            DirID = DirID.substr(DirID.find('\"') + 1);
            if (DirID.find('\"') != string::npos)
            {
                DirID = DirID.substr(0, DirID.find('\"'));
            }
            else
            {
                DirID = "";
            }
        }
        else
        {
            DirID = "";
        }
    }

    if (!DirID.empty())
    {
        if (!argDiskID.empty())
        {
            cout << "***INFO***\tDisk ID \"" << DirID << "\" specified in ASM source file. Ignoring option -i\n";
        }

        for (size_t i = 0; i < 5; i++)
        {
            if (i < DirID.size())
            {
                OutDisk[OutIdPos + i] = Ascii2DirArt[toupper(DirID[i])];
            }
            else
            {
                OutDisk[OutIdPos + i] = 0xa0;
            }
        }
    }
    else if (!argDiskID.empty())
    {
        for (size_t i = 0; i < 5; i++)
        {
            if (i < argDiskID.size())
            {
                OutDisk[OutIdPos + i] = Ascii2DirArt[toupper(argDiskID[i])];
            }
            else
            {
                OutDisk[OutIdPos + i] = 0xa0;
            }
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromAsm()
{

    DirArt = ReadFileToString(InFileName);

    if (DirArt.empty())
    {
        cerr << "***ABORT***\tUnable to open the following DirArt file: " << InFileName << "\n";
        return false;
    }

    //Convert the whole string to lower case for easier processing
    string delimiter = "\n";

    while (DirArt.find(delimiter) != string::npos)
    {
        DirEntry = DirArt.substr(0, DirArt.find(delimiter));
        DirArt.erase(0, DirArt.find(delimiter) + delimiter.length());
        string EntryType = DirEntry.substr(0, DirEntry.find('['));

        for (size_t i = 0; i < EntryType.length(); i++)
        {
            EntryType[i] = tolower(EntryType[i]);
        }
        
        if (EntryType.find(".disk") != string::npos)
        {
            if (!AddAsmDiskParameters())
                return false;
        }
        else
        {
            if (!AddAsmDirEntry(DirEntry))   //Convert one line at the time
                return true;
        }
    }

    if ((!DirArt.empty()) && (DirPos != 0))
    {
        DirEntry = DirArt;
        string EntryType = DirEntry.substr(0, DirEntry.find('['));

        for (size_t i = 0; i < EntryType.length(); i++)
        {
            EntryType[i] = tolower(EntryType[i]);
        }

        if (EntryType.find(".disk") != string::npos)
        {
            if (!AddAsmDiskParameters())
                return false;
        }
        else
        {
            AddAsmDirEntry(DirEntry);
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM PET
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromPet()
{
    //Binary file With a .pet extension that includes the following information, without any padding:
    //- 1 byte: screen width in chars (40 for whole C64 screen)
    //- 1 byte: screen height in chars (25 for whole C64 screen)
    //- 1 byte: border Color($D020)                              - IGNORED BY SPARKLE
    //- 1 byte: background Color($D021)                          - IGNORED BY SPARKLE
    //- 1 byte: 0 for uppercase PETSCII, 1 for lowercase PETSCII - IGNORED BY SPARKLE
    //- <width * height> bytes: video RAM data
    //- <width * height> bytes: Color RAM data                   - IGNORED BY SPARKLE

    vector<unsigned char> PetFile;

    if (ReadBinaryFile(InFileName, PetFile) == -1)
    {
        cerr << "***ABORT***\tUnable to open the following .PET DirArt file: " << InFileName << "\n";
        return false;
    }
    else if (PetFile.size() == 0)
    {
        cerr << "***ABORT***\tThis .PET DirArt file is 0 bytes long: " << InFileName << "\n";
        return false;
    }

    unsigned char RowLen = PetFile[0];
    unsigned char RowCnt = PetFile[1];

    for (size_t rc = 0; rc < RowCnt; rc++)
    {
        EntryIndex++;

        if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
        {
            FindNextDirPos();

            if (DirPos != 0)
            {
                //Define file type and T:S if not yet denifed
                if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                }
                if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                }

                for (size_t i = 0; i < 16; i++)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = 0xa0;
                }

                for (size_t i = 0; (i < RowLen) && (i < 16); i++)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[PetFile[5 + (rc * RowLen) + i]];
                }
            }
            else
            {
                return true;
            }
        }
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM JSON
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromJson()
{
    DirArt = ReadFileToString(InFileName);

    if (DirArt.empty())
    {
        cerr << "***ABORT***\tUnable to open the following .JSON DirArt file: " << InFileName << "\n";
        return false;
    }

    //Convert the whole string to lower case for easier processing
    for (size_t i = 0; i < DirArt.length(); i++)
    {
        DirArt[i] = tolower(DirArt[i]);
    }
    int RowLen = 40;
    int RowCnt = 25;

    if (DirArt.find("width") != string::npos)
    {
        //find numeric string between "width":XX,
        string W = DirArt.substr(DirArt.find("width"));
        W = W.substr(W.find(':') + 1);
        W = W.substr(0, W.find(','));
        while (W.find(' ') != string::npos)
        {
            //Remove space characters if there's any
            W.replace(W.find (' '),1,"");
        }
        if ((W.length() > 0) && (IsNumeric(W)))
        {
            RowLen = ConvertStringToInt(W);
        }
    }
    
    if (DirArt.find("height") != string::npos)
    {
        //find numeric string between "height":XX,
        string H = DirArt.substr(DirArt.find("height"));
        H = H.substr(H.find(':') + 1);
        H = H.substr(0, H.find(','));
        while (H.find(' ') != string::npos)
        {
            //Remove space characters if there's any
            H.replace(H.find(' '), 1, "");
        }
        if ((H.length() > 0) && (IsNumeric(H)))
        {
            RowCnt = ConvertStringToInt(H);
        }
    }
    unsigned char* ScreenCodes = new unsigned char[RowLen * RowCnt] {};

    if (DirArt.find("screencodes") != string::npos)
    {
        //find numeric string between "height":XX,
        string S = DirArt.substr(DirArt.find("screencodes"));
        S = S.substr(S.find('[') + 1);
        S = S.substr(0, S.find(']'));
        while (S.find(' ') != string::npos)
        {
            //Remove space characters if there's any
            S.replace(S.find(' '), 1, "");
        }

        size_t p = 0;

        while (S.find(',') != string::npos)
        {
            string B = S.substr(0, S.find(','));
            S.erase(0, S.find(',') + 1);
            if (IsNumeric(B))
            {
                ScreenCodes[p++] = ConvertStringToInt(B);
            }
            else if (IsHexString(B))
            {
                ScreenCodes[p++] = ConvertHexStringToInt(B);
            }
        }
        
        //Last screen code, after asr comma
        if (IsNumeric(S))
        {
            ScreenCodes[p++] = ConvertStringToInt(S);
        }
        else if (IsHexString(S))
        {
            ScreenCodes[p++] = ConvertHexStringToInt(S);
        }
    
        for (int rc = 0; rc < RowCnt; rc++)
        {
            EntryIndex++;

            if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
            {
                FindNextDirPos();

                if (DirPos != 0)
                {
                    //Define file type and T:S if not yet denifed
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                    }
                    if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                    }

                    for (int i = 0; i < 16; i++)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = 0xa0;
                    }

                    for (int i = 0; i < min(16, RowLen); i++)
                    {
                        OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[ScreenCodes[(rc * RowLen) + i]];
                    }
                }
                else
                {
                    delete[] ScreenCodes;

                    return true;
                }
            }
        }
    }

    delete[] ScreenCodes;

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------
//  IMPORT FROM IMAGE
//----------------------------------------------------------------------------------------------------------------------------------------------------

bool IdentifyColors()
{   
    unsigned int Col1 = GetPixel(ScrLeft, ScrTop);  //The first of two allowed colors per image
    unsigned int Col2 = Col1;

    //First find two colors (Col1 is already assigned to pixel(0,0))
    for (size_t y = ScrTop; y < ScrHeight; y++)  //Bug fix: check every single pixel, no just one in every Mplr-sized square
    {
        for (size_t x = ScrLeft; x < ScrWidth; x++)
        {
            unsigned int ThisCol = GetPixel(x, y);
            if ((ThisCol != Col1) && (Col2 == Col1))
            {
                Col2 = ThisCol;
            }
            else if ((ThisCol != Col1) && (ThisCol != Col2))
            {
                cerr << "***ABORT***\tThis image contains more than two colors.\n";
                return false;
            }
        }
    }

    if (Col1 == Col2)
    {
        cerr << "***ABORT***\tUnable to determine foreground and background colors in DirArt image file.\n";
        return false;
    }

    if (!HasBorders)//(ImgWidth % 128 == 0)
    {

        //Start with same colors
        FGCol = Col1;
        BGCol = Col1;

        //First let's try to find a SPACE character -> its color will be the background color

        for (size_t cy = 0; cy < ImgHeight; cy += ((size_t)Mplr * 8))
        {
            for (size_t cx = 0; cx < ImgWidth; cx += ((size_t)Mplr * 8))
            {
                int PixelCnt = 0;

                unsigned int FirstCol = GetPixel(cx, cy);

                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FirstCol)
                        {
                            PixelCnt++;
                        }
                    }
                }
                if (PixelCnt == 64)         //SPACE character found (i.e. all 64 pixels are the same color - the opposite (0xa0) is not allowed in dirart)
                {
                    BGCol = FirstCol;
                    FGCol = (BGCol == Col1) ? Col2 : Col1;
                    return true;
                }
            }//End cx
        }//End cy
    }
    else
    {
        if (Col1 == GetPixel(ScrLeft, ScrTop))
        {
            BGCol = Col1;
            FGCol = Col2;
            return true;
        }
        else
        {
            BGCol = Col2;
            FGCol = Col1;
            return true;
        }

    }

#ifdef PXDENSITY
        //No SPACE found in DirArt image, now check the distribution of low and high density pixels (i.e. pixels that have the highest chance to be eighter BG of FG color)
        //THIS IS NOT USED AS THE DISTRIBUTION OF THE INDIVIDUAL CHARACTERS CANNOT BE PREDICTED
    int LoPx = 0;
    int HiPx = 0;

    for (size_t cy = 0; cy < ImgHeight; cy += (size_t)Mplr * 8)
    {
        for (size_t cx = 0; cx < ImgWidth; cx += (size_t)Mplr * 8)
        {
            //Low density pixels = pixels most likely to be 0 (0:2, 7:2, 0:5. 7:5, 5:7)
            if (GetPixel(cx + 0, cy + 2) == Col1) LoPx++;
            if (GetPixel(cx + 7, cy + 2) == Col1) LoPx++;
            if (GetPixel(cx + 0, cy + 5) == Col1) LoPx++;
            if (GetPixel(cx + 7, cy + 5) == Col1) LoPx++;
            if (GetPixel(cx + 5, cy + 7) == Col1) LoPx++;

            //High density pixels = pixels most likely to be 1 (2:3, 3:3, 4:3, 3:6, 4:6)
            if (GetPixel(cx + 2, cy + 3) == Col1) HiPx++;
            if (GetPixel(cx + 3, cy + 3) == Col1) HiPx++;
            if (GetPixel(cx + 4, cy + 3) == Col1) HiPx++;
            if (GetPixel(cx + 3, cy + 6) == Col1) HiPx++;
            if (GetPixel(cx + 4, cy + 6) == Col1) HiPx++;

        }//End cx
    }//End cy

    if (LoPx > HiPx)
    {
        BGCol = Col1;
        FGCol = Col2;
    }
    else
    {
        BGCol = Col2;
        FGCol = Col1;
    }

    if (FGCol != BGCol)
    {
        return true;
    }
#endif // PXDENSITY

    //Let's use the darker color as BGCol
    int R1 = (Col1 >> 16) & 0xff;
    int G1 = (Col1 >> 8) & 0xff;
    int B1 = Col1 & 0xff;
    int R2 = (Col2 >> 16) & 0xff;
    int G2 = (Col2 >> 8) & 0xff;
    int B2 = Col2 & 0xff;

    double C1 = sqrt((0.21 * R1 * R1) + (0.72 * G1 * G1) + (0.07 * B1 * B1));
    double C2 = sqrt((0.21 * R2 * R2) + (0.72 * G2 * G2) + (0.07 * B2 * B2));
    //Another formula: sqrt(0.299 * R ^ 2 + 0.587 * G ^ 2 + 0.114 * B ^ 2)

    BGCol = (C1 < C2) ? Col1 : Col2;
    FGCol = (BGCol == Col1) ? Col2 : Col1;

    if (BGCol == FGCol)
    {
        cerr << "***ABORT***\tUnable to determine foreground and background colors in DirArt image file.\n";
        return false;
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool DecodeBmp()
{
    const size_t BIH = 0x0e;                                            //Offset of Bitmap Info Header within raw data
    const size_t DATA_OFFSET = 0x0a;                                    //Offset of Bitmap Data Start within raw data
    const size_t MINSIZE = sizeof(tagBITMAPINFOHEADER) + BIH;           //Minimum header size

    if (ImgRaw.size() < MINSIZE)
    {
        cerr << "***ABORT***\tThe size of this BMP file is smaller than the minimum size allowed.\n";
        return false;
    }

    memcpy(&BmpInfoHeader, &ImgRaw[BIH], sizeof(BmpInfoHeader));

    //if (BmpInfoHeader.biWidth % 128 != 0)
    //{
        //cerr << "***ABORT***\tUnsupported BMP size. The image must be 128 pixels (16 chars) wide or a multiple of it if resized.\n";
        //return false;
    //}

    if ((BmpInfoHeader.biCompression != 0) && (BmpInfoHeader.biCompression != 3))
    {
        cerr << "***ABORT***\tUnsupported BMP format. Sparkle can only work with uncompressed BMP files.\nT";
        return false;
    }

    int ColMax = (BmpInfoHeader.biBitCount < 24) ? (1 << BmpInfoHeader.biBitCount) : 0;

    PBITMAPINFO BmpInfo = (PBITMAPINFO)new char[sizeof(BITMAPINFOHEADER) + (ColMax * sizeof(RGBQUAD))];

    //Copy info header into structure
    memcpy(&BmpInfo->bmiHeader, &BmpInfoHeader, sizeof(BmpInfoHeader));

    //Copy palette into structure
    for (size_t i = 0; i < (size_t)ColMax; i++)
    {
        memcpy(&BmpInfo->bmiColors[i], &ImgRaw[0x36 + (i * 4)], sizeof(RGBQUAD));
    }

    //Calculate data offset
    size_t DataOffset = (size_t)ImgRaw[DATA_OFFSET] + (size_t)(ImgRaw[DATA_OFFSET + 1] * 0x100) + (size_t)(ImgRaw[DATA_OFFSET + 2] * 0x10000) + (size_t)(ImgRaw[DATA_OFFSET + 3] * 0x1000000);

    //Calculate length of pixel rows in bytes
    size_t RowLen = ((size_t)BmpInfo->bmiHeader.biWidth * (size_t)BmpInfo->bmiHeader.biBitCount) / 8;

    //BMP pads pixel rows to a multiple of 4 in bytes
    size_t PaddedRowLen = (RowLen % 4) == 0 ? RowLen : RowLen - (RowLen % 4) + 4;
    //size_t PaddedRowLen = ((RowLen + 3) / 4) * 4;

    size_t CalcSize = DataOffset + (BmpInfo->bmiHeader.biHeight * PaddedRowLen);

    if (ImgRaw.size() != CalcSize)
    {
        cerr << "***ABORT***\tCorrupted BMP file size.\n";

        delete[] BmpInfo;

        return false;
    }

    //Calculate size of our image vector (we will use 4 bytes per pixel in RGBA format)
    size_t BmpSize = (size_t)BmpInfo->bmiHeader.biWidth * 4 * (size_t)BmpInfo->bmiHeader.biHeight;

    //Resize image vector
    Image.resize(BmpSize, 0);

    size_t BmpOffset = 0;

    if (ColMax != 0)    //1 bit/pixel, 4 bits/pixel, 8 bits/pixel modes - use palette data
    {
        int BitsPerPx = BmpInfo->bmiHeader.biBitCount;   //1         4          8
        int bstart = 8 - BitsPerPx;                      //1-bit: 7; 4-bit:  4; 8-bit =  0;
        int mod = 1 << BitsPerPx;                        //1-bit: 2; 4-bit: 16; 8-bit: 256;

        for (int y = (BmpInfo->bmiHeader.biHeight - 1); y >= 0; y--)    //Pixel rows are read from last bitmap row to first
        {
            size_t RowOffset = DataOffset + (y * PaddedRowLen);

            for (size_t x = 0; x < RowLen; x++)                         //Pixel row are read left to right
            {
                unsigned int Pixel = ImgRaw[RowOffset + x];

                for (int b = bstart; b >= 0; b -= BitsPerPx)
                {
                    int PaletteIndex = (Pixel >> b) % mod;

                    Image[BmpOffset + 0] = BmpInfo->bmiColors[PaletteIndex].rgbRed;
                    Image[BmpOffset + 1] = BmpInfo->bmiColors[PaletteIndex].rgbGreen;
                    Image[BmpOffset + 2] = BmpInfo->bmiColors[PaletteIndex].rgbBlue;
                    Image[BmpOffset + 3] = 0xff;
                    BmpOffset += 4;
                }
            }
        }
    }
    else
    {
        int BytesPerPx = BmpInfo->bmiHeader.biBitCount / 8;    //24 bits/pixel: 3; 32 bits/pixel: 4

        for (int y = (BmpInfo->bmiHeader.biHeight - 1); y >= 0; y--)    //Pixel rows are read from last bitmap row to first
        {
            size_t RowOffset = DataOffset + (y * PaddedRowLen);

            for (size_t x = 0; x < RowLen; x += BytesPerPx)              //Pixel row are read left to right
            {
                Image[BmpOffset + 0] = ImgRaw[RowOffset + x + 2];
                Image[BmpOffset + 1] = ImgRaw[RowOffset + x + 1];
                Image[BmpOffset + 2] = ImgRaw[RowOffset + x + 0];
                Image[BmpOffset + 3] = 0xff;
                BmpOffset += 4;
            }
        }
    }

    ImgWidth = BmpInfo->bmiHeader.biWidth;
    ImgHeight = BmpInfo->bmiHeader.biHeight;

    delete[] BmpInfo;

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

unsigned char IdentifyChar(int PixelCnt, size_t cx, size_t cy)
{

    for (size_t i = 0; i < 256; i++)
    {
        if (PixelCnt == PixelCntTab[i])
        {
            size_t px = i % 16;
            size_t py = i / 16;
            bool Match = true;
            for (size_t y = 0; y < 8; y++)
            {
                for (size_t x = 0; x < 8; x++)
                {
                    size_t PixelX = cx + ((size_t)Mplr * x);
                    size_t PixelY = cy + ((size_t)Mplr * y);
                    unsigned int ThisCol = GetPixel(PixelX, PixelY);
                    unsigned char DACol = 0;
                    
                    if (ThisCol == FGCol)
                    {
                        DACol = 1;
                    }

                    size_t CharSetPos = (py * 8 * 128) + (y * 128) + (px * 8) + x;  //Only check upper case charset

                    if (DACol != CharSetTab[CharSetPos])
                    {
                        Match = false;
                        break;
                    }
                }//Next x
                if (!Match)
                {
                    break;
                }//End if
            }//Next y
            if (Match)
            {
                return (unsigned char)i;
            }//End if
        }//End if
    }//Next i

    return (unsigned char)32;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool Import384()
{

    size_t cy = ScrTop;

    //FIND DIR HEADER

    bool HeaderFound = false;

    while (cy < ScrTop + ScrHeight)
    {
        if (IdentifyChar(64-12, ScrLeft + (size_t)Mplr * 8 * 2, cy) == 0xa2)
        {
            //HEADER FOUND
            unsigned char Entry[16]{};
            size_t Idx = 0;

            for (int j = 0; j < 16; j++)
            {
                Entry[j] = 0x20;
            }

            for (size_t cx = ScrLeft + (size_t)Mplr * 8 * 3; cx < ScrLeft + (size_t)Mplr * 8 * 19; cx += (size_t)Mplr * 8)
            {
                int PixelCnt = 0;
                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FGCol)
                        {
                            PixelCnt++;
                        }
                    }//End x
                }//End y

                unsigned char ThisChar = IdentifyChar(PixelCnt, cx, cy);

                if (ThisChar != 0xa2)
                {
                    Entry[Idx++] = ThisChar & 0x7f;
                }
                else
                {
                    break;
                }
            }//Next cx

            //HEADER
            for (int i = 0; i < 16; i++)
            {
                unsigned int C = Entry[i];
                OutDisk[OutTrack[DirTrack] + OutFormatDiskNameOffset + i] = Petscii2DirArt[C];
            }

            Idx = 0;
            for (int j = 0; j < 16; j++)
            {
                Entry[j] = 0x20;
            }

            for (size_t cx = ScrLeft + (size_t)Mplr * 8 * 21; cx < ScrLeft + (size_t)Mplr * 8 * 26; cx += (size_t)Mplr * 8)
            {
                int PixelCnt = 0;
                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FGCol)
                        {
                            PixelCnt++;
                        }
                    }//End x
                }//End y

                unsigned char ThisChar = IdentifyChar(PixelCnt, cx, cy);

                if (ThisChar != 0xa2)
                {
                    Entry[Idx++] = ThisChar & 0x7f;
                }
                else
                {
                    break;
                }
            }//Next cx

            //ID
            for (int i = 0; i < 5; i++)
            {
                unsigned int C = Entry[i];
                OutDisk[OutTrack[DirTrack] + OutFormatDiskIdOffset + i] = Petscii2DirArt[C];
            }
            HeaderFound = true;
        }

        cy += (size_t)Mplr * 8;

        if (HeaderFound)
        {
            break;
        }

    }

    if (!HeaderFound)
    {
        cy = ScrTop;        //Reset cy if we didn't find a dir header line, otherwise continue from current cy
    }

    bool EntryFound = false;

    while (cy < ScrTop + ScrHeight)
    {
        if (IdentifyChar(12, ScrLeft + (size_t)Mplr * 8 * 5, cy) == 0x22)
        {
            EntryFound = true;
            
            unsigned char Entry[16]{};
            size_t Idx = 0;

            for (int j = 0; j < 16; j++)
            {
                Entry[j] = 0xa0;
            }

            for (size_t cx = ScrLeft + (size_t)Mplr * 8 * 6; cx < ScrLeft + (size_t)Mplr * 8 * 22; cx += (size_t)Mplr * 8)
            {
                int PixelCnt = 0;
                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FGCol)
                        {
                            PixelCnt++;
                        }
                    }//End x
                }//End y

                unsigned char ThisChar = IdentifyChar(PixelCnt, cx, cy);

                if (ThisChar != 0x22)
                {
                    Entry[Idx++] = ThisChar;
                }
                else
                {
                    break;
                }
            }//Next cx

            string sType = "";

            for (size_t cx = ScrLeft + (size_t)Mplr * 8 * 23; cx < ScrLeft + (size_t)Mplr * 8 * 28; cx += (size_t)Mplr * 8)
            {
                int PixelCnt = 0;
                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FGCol)
                        {
                            PixelCnt++;
                        }
                    }//End x
                }//End y

                unsigned char ThisChar = IdentifyChar(PixelCnt, cx, cy);
                
                ThisChar = Petscii2DirArt[ThisChar];
                
                if (ThisChar != 32)
                {
                    sType += ThisChar;
                }

            }//Next cx

            if (sType == "*SEQ")
            {
                FileType = 0x01;
            }
            else if (sType == "*PRG")
            {
                FileType = 0x02;
            }
            else if (sType == "*USR")
            {
                FileType = 0x03;
            }
            else if (sType == "DEL<")
            {
                FileType = 0xc0;
            }
            else if (sType == "SEQ<")
            {
                FileType = 0xc1;
            }
            else if (sType == "PRG<")
            {
                FileType = 0xc2;
            }
            else if (sType == "USR<")
            {
                FileType = 0xc3;
            }
            else if (sType == "REL<")
            {
                FileType = 0xc4;
            }
            else if (sType == "DEL")
            {
                FileType = 0x80;
            }
            else if (sType == "SEQ")
            {
                FileType = 0x81;
            }
            else if (sType == "PRG")
            {
                FileType = 0x82;
            }
            else if (sType == "USR")
            {
                FileType = 0x83;
            }
            else if (sType == "REL")
            {
                FileType = 0x84;
            }
            else
            {
                FileType = 0x80;    //Default file type is DEL
            }

            int EntryNumBlocks = 0;
            int Decimal = 1;
            for (size_t cx = ScrLeft + (size_t)Mplr * 8 * 4; cx >= ScrLeft; cx -= (size_t)Mplr * 8)
            {
                int PixelCnt = 0;
                for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
                {
                    for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                    {
                        if (GetPixel(cx + x, cy + y) == FGCol)
                        {
                            PixelCnt++;
                        }
                    }//End x
                }//End y

                unsigned char ThisChar = IdentifyChar(PixelCnt, cx, cy);
                if (ThisChar != 32)
                {
                    EntryNumBlocks += Decimal * (ThisChar - 0x30);
                    Decimal *= 10;
                }

            }//Next cx

            EntryIndex++;

            if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
            {
                FindNextDirPos();

                if (DirPos != 0)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0

                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 28] = EntryNumBlocks % 0x100;
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 29] = EntryNumBlocks / 0x100;

                    for (int i = 0; i < 16; i++)
                    {
                        unsigned int C = Entry[i];
                        if (C != 0xa0)
                        {
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[C];
                        }
                        else
                        {
                            OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = 0xa0;
                        }
                    }
                }
                else
                {
                    return true;
                }
            }

        }
        else
        {
            if (EntryFound)
            {
                break;
            }
        }
        cy += (size_t)Mplr * 8;
    }

    if (EntryFound)
    {
        //DO NOT IMPORT NUMBER OF FREE BLOCKS - IT IS DETERMINED BY THE BAM OF THE FINAL DISK
    }

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void FindMplr()
{

    if (ImgWidth % 384 == 0)
    {
        HasBorders = true;
        Mplr = ImgWidth / 384;

        unsigned int Col = GetPixel(0, 0);

        bool Match = true;

        for (size_t y = 0; y < (size_t)Mplr * 35; y++)
        {
            for (size_t x = 0; x < (size_t)ImgWidth; x++)
            {
                if (GetPixel(x, y) != Col)
                {
                    HasBorders = false;
                    Mplr = ImgWidth / 128;
                    Match = false;
                    break;
                }
            }
            if (!Match)
            {
                break;
            }
        }

        if (Match)
        {
            for (size_t y = ImgHeight - (size_t)Mplr * 37; y < (size_t)ImgHeight; y++)
            {
                for (size_t x = 0; x < (size_t)ImgWidth; x++)
                {
                    if (GetPixel(x, y) != Col)
                    {
                        HasBorders = false;
                        Mplr = ImgWidth / 128;
                        Match = false;
                        break;
                    }
                }
                if (!Match)
                {
                    break;
                }
            }

        }

        if (Match)
        {
            for (size_t y = (size_t)Mplr * 35; y < ImgHeight - (size_t)Mplr * 37; y++)
            {
                for (size_t x = 0; x < (size_t)Mplr * 32; x++)
                {
                    if (GetPixel(x, y) != Col)
                    {
                        HasBorders = false;
                        Mplr = ImgWidth / 128;
                        Match = false;
                        break;
                    }
                }
                if (!Match)
                {
                    break;
                }
            }

        }

        if (Match)
        {
            for (size_t y = (size_t)Mplr * 35; y < ImgHeight - (size_t)Mplr * 37; y++)
            {
                for (size_t x = (size_t)Mplr * 352; x < (size_t)ImgWidth; x++)
                {
                    if (GetPixel(x, y) != Col)
                    {
                        HasBorders = false;
                        Mplr = ImgWidth / 128;
                        Match = false;
                        break;
                    }
                }
                if (!Match)
                {
                    break;
                }
            }
        }
    }
    else
    {
        HasBorders = false;
        Mplr = ImgWidth / 128;
    }

}

bool Import128()
{
    int PixelCnt = 0;

    for (size_t cy = 0; cy < ImgHeight; cy += (size_t)Mplr * 8)
    {
        unsigned int Entry[16]{};
        for (size_t cx = 0; cx < ImgWidth; cx += (size_t)Mplr * 8)
        {
            PixelCnt = 0;
            for (size_t y = 0; y < (size_t)Mplr * 8; y += (size_t)Mplr)
            {
                for (size_t x = 0; x < (size_t)Mplr * 8; x += (size_t)Mplr)
                {
                    if (GetPixel(cx + x, cy + y) == FGCol)
                    {
                        PixelCnt++;
                    }
                }//End x
            }//End y
            Entry[cx / ((size_t)Mplr * 8)] = 32;

            for (size_t i = 0; i < 256; i++)
            {
                if (PixelCnt == PixelCntTab[i])
                {
                    size_t px = i % 16;
                    size_t py = i / 16;
                    bool Match = true;
                    for (size_t y = 0; y < 8; y++)
                    {
                        for (size_t x = 0; x < 8; x++)
                        {
                            size_t PixelX = cx + ((size_t)Mplr * x);
                            size_t PixelY = cy + ((size_t)Mplr * y);
                            unsigned int ThisCol = GetPixel(PixelX, PixelY);
                            unsigned char DACol = 0;
                            if (ThisCol == FGCol)
                            {
                                DACol = 1;
                            }

                            size_t CharSetPos = (py * 8 * 128) + (y * 128) + (px * 8) + x;  //Only check upper case charset

                            if (DACol != CharSetTab[CharSetPos])
                            {
                                Match = false;
                                break;
                            }
                        }//Next x
                        if (!Match)
                        {
                            break;
                        }//End if
                    }//Next y
                    if (Match)
                    {
                        Entry[cx / ((size_t)Mplr * 8)] = i;
                        break;
                    }//End if
                }//End if
            }//Next i
        }//Next cx

        EntryIndex++;

        if ((EntryIndex >= FirstImportedEntry) && (EntryIndex <= LastImportedEntry))
        {
            FindNextDirPos();

            if (DirPos != 0)
            {
                if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] == 0)
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 0] = FileType;      //"DEL"
                }
                if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] == 0)            //Update T:S pointer only if it doesn't exits
                {
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 1] = (unsigned char)OutFormatDirTrack; //Directory track
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 2] = 0;             //Sector 0
                }

                for (int i = 0; i < 16; i++)
                {
                    unsigned int C = Entry[i];
                    OutDisk[OutTrack[DirTrack] + (DirSector * 256) + DirPos + 3 + i] = Petscii2DirArt[C];
                }
            }
            else
            {
                return true;
            }
        }
    }//Next cy

    return true;
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

bool ImportFromImage()
{
    ImgRaw.clear();
    Image.clear();

    if (ReadBinaryFile(InFileName, ImgRaw) == -1)
    {
        cerr << "***ABORT***\tUnable to open image DirArt file.\n";
        return false;
    }
    else if (ImgRaw.size() == 0)
    {
        cerr << "***ABORT***\tThe DirArt file cannot be 0 bytes long.\n";
        return false;
    }

    if (InputType == "png")
    {
        //Load and decode PNG image using LodePNG (Copyright (c) 2005-2023 Lode Vandevenne)
        unsigned int error = lodepng::decode(Image, ImgWidth, ImgHeight, ImgRaw);

        if (error)
        {
            cout << "***ABORT***\tPNG decoder error: " << error << ": " << lodepng_error_text(error) << "\n";
            return false;
        }
    }
    else if (InputType == "bmp")
    {
        if (!DecodeBmp())
        {
            return false;
        }
    }
    
    //Here we have the image decoded in Image vector of unsigned chars, 4 bytes representing a pixel in RGBA format

    if ((ImgWidth % 128 != 0) && (ImgWidth % 384 != 0))
    {
        cerr << "***ABORT***\tUnsupported image size. The image must be 128 pixels (16 chars) wide or a multiple of it if resized.\n";
        return false;
    }

    FindMplr();

    ScrLeft = (HasBorders ? 32 * (size_t)Mplr : 0);
    ScrTop = (HasBorders ? 35 * (size_t)Mplr : 0);
    ScrWidth = (HasBorders ? 320 * (size_t)Mplr : (size_t)ImgWidth);
    ScrHeight = (HasBorders ? ImgHeight - 72 * (size_t)Mplr : (size_t)ImgHeight);

    if (!IdentifyColors())
    {
        return false;
    }

    if (HasBorders)  //(ImgWidth % 384 == 0)
    {
        return Import384();
    }
    else
    {
        return Import128();
    }
 
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

void ShowInfo()
{
    cout << "DART is a command-line tool that imports C64 directory art from a variety of source file types to D64, D81, and D82 disk\n";
    cout << "images. It can also create PNG and animated GIF outputs of the directory art.\n\n";

    cout << "Usage:\n";
    cout << "------\n";
    cout << "dart input -o [output.d64/d81/d82/png/gif] -m [target machine] -n [\"disk name\"] -i [\"disk id\"]\n";
    cout << "           -s [skipped entries] -t [default entry type] -f [first imported entry] -l [last imported entry]\n\n";

    cout << "input - the file from which the directory art will be imported. See accepted file types below.\n\n";

	cout << "-o [output.d64/output.d81/output.d82/output.png/output.gif] - the output disk/image file to which the directory art will\n";
    cout << "       be imported. This parameter is optional and it will be ignored if it is used with KickAss ASM input files that\n";
    cout << "       include the 'filename' disk parameter. If an output is not specified then DART will create an input_dart.d64\n";
    cout << "       file. If the output file is a PNG or GIF then DART will create a PNG \"screenshot\" of the directory listing or\n";
    cout << "       an animated GIF instead of a disk image file. If there are less than 23 entries then the ouput PNG's size will be\n";
    cout << "       384 x 272 pixels (same as a VICE screenshot). If there are at least 23 entries then the height will be\n";
    cout << "       ((n + 4) * 8) + 72 pixels. The -s option will be ignored if the output is a PNG or GIF (you can't append entries\n";
	cout << "       to an existing PNG or GIF).\n\n";

	cout << "-m [target machine] - determines the target machine, and consequently, the maximum number of directory entries. The\n";
	cout << "       following values are accepted: c64, pet8, pet16, and pet32. The C64 can load and display up to 1214 directory\n";
	cout << "       entries. PET machines with 8k RAM can handle 222, with 16k 478, and with 32k maximum 990 directory entries.\n";
	cout << "       This parameter is optional. If not specified, DART will use c64 as default value.\n\n";

    cout << "-n [\"disk name\"] - the output disk's name (left side of the topmost inverted row of the directory listing), max.\n";
    cout << "       16 characters. Wrap text in double quotes. This parameter is optional and it will be ignored if it is used\n";
    cout << "       with D64 and ASM files that contain this information.\n\n";

    cout << "-i [\"disk id\"] - the output disk's ID (right side of the topmost inverted row of the directory listing), max. 5\n";
    cout << "       characters. Wrap text in double quotes. This parameter is optional and it will be ignored if it is used with\n";;
    cout << "       D64 and ASM files that contain this information.\n\n";

    cout << "-s [skipped entries] - the number of entries in the directory of the output disk (.d64/.d81/.d82) that you don't want to\n";
    cout << "       overwrite. E.g. use 1 if you want to leave the first entry untouched. To append the directory art to the end of\n";
    cout << "       the existing directory, use 'all' instead of a numeric value. This parameter is optional. If not specified, the\n";
    cout << "       default value is 0 and DART will overwrite all existing directory entries.\n\n";

    cout << "-t [default entry type] - DART will use the file type specified here for each directory art entry, if not otherwise\n";
    cout << "       defined in the input file. Accepted values include: del, prg, usr, seq, *del, del<, etc. This parameter is\n";
    cout << "       optional. If not specified, DART will use del as default entry type. The -t option will be ignored if the\n";
    cout << "       type is specified in the input file (ASM or D64, see below).\n\n";

    cout << "-f [first imported entry] - a numeric value (1-based) which is used by DART to determine the first DirArt entry to be\n";
    cout << "       imported. This parameter is optional. If not specified, DART will start import with the first DirArt entry.\n\n";

    cout << "-l [last imported entry] - a numeric value (1-based) which DART uses to determine the last DirArt entry to be\n";
    cout << "       imported. This parameter is optional. If not specified, DART will finish import after the last DirArt entry.\n\n";

    cout << "- [palette number (00-22) for PNG output] - a numeric value (0-based) which DART uses to determine the palette to be\n";
    cout << "       used for a PNG or GIF output. You can choose from 23 palettes that are available in VICE 3.8:\n\n";
    cout << "               00 - C64HQ              08 - Godot              16 - Pepto PAL\n";
    cout << "               01 - C64S               09 - PALette            17 - Pepto PAL old\n";
    cout << "               02 - CCS64              10 - PALette 6569R1     18 - Pixcen\n";
    cout << "               03 - ChristopherJam     11 - PALette 6569R5     19 - Ptoing\n";
    cout << "               04 - Colodore           12 - PALette 8565R2     20 - RGB\n";
    cout << "               05 - Community Colors   13 - PC64               21 - VICE 3.8 Original\n";
    cout << "               06 - Deekay             14 - Pepto NTSC Sony    22 - VICE 3.8 Internal\n";
    cout << "               07 - Frodo              15 - Pepto NTSC         \n\n";
    cout << "       If not specified, DART will use Pepto PAL (palette No. 16) as default.\n\n";

    cout << "You can only import from one input file at a time. DART will overwrite the existing directory entries in the output\n";
    cout << "file (after skipping the number of entries defined with the -s option) with the new, imported ones, leaving only the\n";
    cout << "track:sector pointers intact. To attach the imported DirArt to the end of the existing directory, use the -s option\n";
    cout << "with 'all' instead of a number. This allows importing multiple DirArts into the same output disk image as long as there\n";
    cout << "is free directory space. The new entries' type can be modified with the -t option or it can be defined separately in D64\n";
    cout << "and KickAss ASM input files. You can also define the first and last DirArt entries you want to import from the input\n";
    cout << "file using the -f and -l options. Both can take 1-based numbers as values (i.e., 1 means first).\n\n";

    cout << "Accepted input file types:\n";
    cout << "--------------------------\n";
    cout << "D64  - DART will import all directory entries from the input file. The disk name, ID, and the entry types will also\n";
    cout << "D81    be imported. The track and sector pointers will be left untouched in the output disk image. The -n and -i options\n";
    cout << "D82    will be ignored.\n\n";

    cout << "PRG  - DART accepts two file formats: screen RAM grabs (40-byte long char rows of which the first 16 are used as dir\n";
    cout << "       entries, can have more than 25 char rows) and $a0 byte terminated directory entries*. If an $a0 byte is not\n";
    cout << "       detected sooner, then 16 bytes are imported per directory entry. DART then skips up to 24 bytes or until an\n";
    cout << "       $a0 byte detected. Example source code for $a0-terminated .PRG (KickAss format, must be compiled):\n\n";

    cout << "           * = $1000              // Address can be anything, will be skipped by DART\n";
    cout << "           .text \"hello world!\"   // This will be upper case once compiled\n";
    cout << "           .byte $a0              // Terminates directory entry\n";
    cout << "           .byte $30,$31,$32,$33,$34,$35,$36,$37,$38,$39,$01,$02,$03,$04,$05,$06,$a0\n\n";

    cout << "       *Char code $a0 (inverted space) is also used in standard directories to mark the end of entries.\n\n";

    cout << "BIN  - DART will treat this file type the same way as PRGs, without the first two header bytes.\n\n";

    cout << "ASM  - KickAss ASM DirArt source file. Please refer to Chapter 11 in the Kick Assembler Reference Manual for details.\n";
    cout << "       The ASM file may contain both disk and file parameters within [] brackets. DART recognizes the 'filename',\n";
    cout << "       'name', and 'id' disk parameters and the 'name' and 'type' file parameters. If disk parameters are provided\n";
    cout << "       they will overwrite the -o, -n, and -i options. If a 'type' file parameter is specified then it will be used\n";
    cout << "       instead of the default entry type defined by the -t option.\n";
    cout << "       Example:\n\n";

    cout << "           .disk [filename= \"Test.d64\", name=\"test disk\", id=\"-g*p-\"]\n";
    cout << "           {\n";
    cout << "               [name = \"0123456789ABCDEF\", type = \"prg\"],\n";
    cout << "               [name = @\"\\$75\\$69\\$75\\$69\\$B2\\$69\\$75\\$69\\$75\\$ae\\$B2\\$75\\$AE\\$20\\$20\\$20\", type=\"del\"],\n";
    cout << "           }\n\n";

    cout << "C    - Marq's PETSCII Editor C array file. This file type can also be produced using Petmate. This is essentially a\n";
    cout << "       C source file which consists of a single unsigned char array declaration initialized with the dir entries.\n";
    cout << "       If present, DART will use the 'META:' comment after the array to determine the dimensions of the DirArt.\n\n";

    cout << "PET  - This format is supported by Marq's PETSCII Editor and Petmate. DART will use the first two bytes of the input\n";
    cout << "       file to determine the dimensions of the DirArt, but it will ignore the next three bytes (border and background\n";
    cout << "       colors, charset) as well as color RAM data. DART will import max. 16 chars per directory entry.\n\n";

    cout << "JSON - This format can be created using Petmate. DART will import max. 16 chars from each character row.\n\n";

    cout << "PNG  - Portable Network Graphics image file. Image input files can only use two colors (background and foreground).\n";
    cout << "       DART will try to identify the colors by looking for a space character. If none found, it will use the darker\n";
    cout << "       of the two colors as background color. Image files must display the uppercase charset and their appearance\n";
    cout << "       cannot rely on command characters. DART accepts two input image formats: one without boders and another one\n"; 
    cout << "       with (VICE) borders.\n\n";   

    cout << "       - Borderless images must have a width of exactly 16 characters (128 pixels) and the height must be a multiple\n";
    cout << "       of 8 pixels. Images can only contain directory entries without a directory header and entry type identifiers.\n\n";

    cout << "       - Images with borders must have a width of 384 pixels where the border is 32 pixels on each side. The height\n";
    cout << "       must include a 35-pixel top and a 37-pixel bottom border (as in VICE). The \"screen\" portion of the image\n";
    cout << "       must be 320 pixels wide and at least 200 pixels tall or more if the DirArt has more entries than what would\n";
    cout << "       fit on a standard screen. The  image can also include a directory header with a disk name and ID, and entry\n";
    cout << "       types. Bordered images can be created by listing the directory in VICE and then saving a screenshot. DART\n";
    cout << "       can also create this format.\n";

    cout << "BMP  - Bitmap image file. Same rules and limitations as with PNGs.\n\n";

    cout << "Any other file type will be handled as a binary file and will be treated as PRGs without the first two header bytes.\n\n";

    cout << "Example 1:\n";
    cout << "----------\n\n";

    cout << "dart MyDirArt.pet\n\n";

    cout << "DART will create MyDirArt_dart.d64 (if it doesn't already exist) and will import all DirArt entries from MyDirArt.pet\n";
    cout << "into it, overwriting all existing directory entries, using del as entry type.\n\n";

    cout << "Example 2a:\n";
    cout << "-----------\n\n";

    cout << "dart MyDirArt.c -o MyDemo.d64 -n \"demo 2026\" -i \"-g*p-\"\n\n";

    cout << "Example 2b:\n";
    cout << "-----------\n\n";

    cout << "dart MyDirArt.c -o MyDemo.d82 -n \"petpeeve \" -i \"-rab-\"\n\n";

    cout << "Example 2c:\n";
    cout << "-----------\n\n";

    cout << "dart MyDirArt.c -o MyDemo.d81 -n \"demo 1581\" -i \"-rab-\"\n\n";

    cout << "DART will import the DirArt from a Marq's PETSCII Editor C array file into MyDemo.d64/MyDemo.d82/MyDemo.d81 overwriting\n";
    cout << "all existing directory entries using del as entry type, and it will update the disk name & ID in the output disk image.\n\n";

    cout << "Example 3:\n";
    cout << "----------\n\n";

    cout << "dart MyDirArt.asm -o MyDemo.d64 -s all\n\n";

    cout << "DART will append the DirArt from a KickAss ASM source file to the existing directory entries of MyDemo.d64.\n\n";

    cout << "Example 4:\n";
    cout << "----------\n\n";

    cout << "dart MyDirArt1.png -o MyDemo.d64 -s 1 -t prg\n";
    cout << "dart MyDirArt2.png -o MyDemo.d64 -s all -f 3 -l 7\n\n";

    cout << "DART will first import the DirArt from a PNG image file into MyDemo.d64 overwriting all directory entries except\n";
    cout << "the first one, using prg as entry type. Then DART will append entries 3-7 from the second PNG file to the directory\n";
    cout << "of MyDemo.d64 (keeping all already existing entries in it), using del as (default) entry type.\n\n";

    cout << "Example 5:\n";
    cout << "----------\n\n";

    cout << "dart MyDirArt.d64 -o MyDirArt1.png -p 18\n\n";

    cout << "DART will import the DirArt from a D64 file and convert it to a PNG, using palette 18 (Pixcen).\n\n";

    cout << "DART uses the LodePNG library by Lode Vandevenne (http://lodev.org/lodepng/) to encode and decode PNG files,\n";
    cout << "and gif.h by Charlie Tangora (https://github.com/charlietangora/gif-h) to create animated GIFs.\n\n";
}

//----------------------------------------------------------------------------------------------------------------------------------------------------

int main(int argc, char* argv[])
{
    cout << "\n";
    cout << "************************************************************\n";
    cout << "DART 1.5  -  Directory Art Importer by Sparta (C)  2022-2026\n";
	cout << "************************************************************\n";
	cout << "with D81 and D82 disk image format support by Bodo^Rabenauge\n";
	cout << "\n";

    if (argc == 1)
    {

    #ifdef DEBUG
		string FN = "TEST-HeaderTokens-vs-DART";
		
		InFileName = "c:/darttest/Bugs/" + FN + ".d82";
        OutFileName = "c:/darttest/Bugs/" + FN + ".gif";
        //argSkippedEntries = "8";
        //argFirstImportedEntry = "16";
        //argEntryType = "del";
        //argPalette = "18";
		argTargetMachine = "pet32";
		if (!ConfigureHost())
		{
			cerr << "***ABORT***\tUnrecognized target machine type: " << argTargetMachine << "\n";
			return EXIT_FAILURE;
		}
	#else
        cout << "Usage: dart input [options]\n";
        cout << "options:    -o <output.d64> or <output.d81> or <output.d82> or <output.png> or <output.gif>\n";
		cout << "            -m <target machine>\n";
		cout << "            -n <\"disk name\">\n";
        cout << "            -i <\"disk id\">\n";
        cout << "            -s <skipped entries in output disk image>\n";
        cout << "            -t <default entry type>\n";
        cout << "            -f <first imported entry>\n";
        cout << "            -l <last imported entry>\n";
        cout << "            -p <palette number (00-22) for png output>\n\n";
        cout << "Help:  dart -h\n";
        return EXIT_SUCCESS;
    #endif
    }

    vector <string> args;
    args.resize(argc);

    for (int c = 0; c < argc; c++)
    {
        args[c] = argv[c];
    }

    int i = 1;

    while (i < argc)
    {
        if (i == 1)
        {
            InFileName = args[1];
        }
        else if ((args[i] == "-o") || (args[i] == "-O"))        //output D64
        {
            if (i + 1 < argc)
            {
                OutFileName = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -o [output.d64/output.d81/output.d82/output.png/output.gif] value.\n";
                return EXIT_FAILURE;
            }
        }
		else if ((args[i] == "-m") || (args[i] == "-M"))		//target machine/model
		{
			if (i + 1 < argc)
			{
				argTargetMachine = args[++i];

				if (!ConfigureHost())
				{
					cerr << "***ABORT***\tUnrecognized target machine type: " << argTargetMachine << "\n";
					return EXIT_FAILURE;
				}
			}
			else
			{
				cerr << "***ABORT***\tMissing option -m [target machine] value.\n";
				return EXIT_FAILURE;
			}
		}
		else if ((args[i] == "-n") || (args[i] == "-N"))       //disk name in output D64
        {
            if (i + 1 < argc)
            {
				argDiskName = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -n [disk name] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-i") || (args[i] == "-I"))       //disk ID in output D64
        {
            if (i + 1 < argc)
            {
                argDiskID = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -i [disk id] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-s") || (args[i] == "-S"))       //skipped entries in output D64's directory
        {
            if (i + 1 < argc)
            {
                argSkippedEntries = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -s [skipped entries] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-t") || (args[i] == "-T"))       //default entry type in output D64
        {
            if (i + 1 < argc)
            {
                argEntryType = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -t [default entry type] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-f") || (args[i] == "-F"))       //first imported entry from input
        {
            if (i + 1 < argc)
            {
                argFirstImportedEntry = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -f [first imported entry] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-l") || (args[i] == "-L"))       //last imported entry from input
        {
            if (i + 1 < argc)
            {
                argLastImportedEntry = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -l [last imported entry] value.\n";
                return EXIT_FAILURE;
            }
        }
        else if ((args[i] == "-p") || (args[i] == "-P"))       //last imported entry from input
        {
            if (i + 1 < argc)
            {
                argPalette = args[++i];
            }
            else
            {
                cerr << "***ABORT***\tMissing option -p [palette] value.\n";
                return EXIT_FAILURE;
            }
        }
        else
        {
            cerr << "***ABORT***\tUnrecognized option: " << args[i] << "\n";
            return EXIT_FAILURE;
        }
        i++;
    }
    
    if (InFileName.empty())
    {
        cerr << "***ABORT***\tMissing input file name!\n";
        return EXIT_FAILURE;
    }

    if (InFileName == "-h")
    {
        ShowInfo();
        return EXIT_SUCCESS;
    }

    if (argSkippedEntries == "all")
    {
        AppendMode = true;
    }
    else if (!argSkippedEntries.empty())
    {
        if (IsNumeric(argSkippedEntries))
        {
            NumSkippedEntries = ConvertStringToInt(argSkippedEntries);
        }
        else
        {
            cerr << "***ABORT***\tUnrecognized option -s [skipped entries] value!\n";
            return EXIT_FAILURE;
        }
    }

    for (size_t i = 0; i < argEntryType.length(); i++)
    {
        argEntryType[i] = toupper(argEntryType[i]);
    }
    
    if (argEntryType == "*SEQ")
    {
        FileType = 0x01;
    }
    else if (argEntryType == "*PRG")
    {
        FileType = 0x02;
    }
    else if (argEntryType == "*USR")
    {
        FileType = 0x03;
    }
    else if (argEntryType == "DEL<")
    {
        FileType = 0xc0;
    }
    else if (argEntryType == "SEQ<")
    {
        FileType = 0xc1;
    }
    else if (argEntryType == "PRG<")
    {
        FileType = 0xc2;
    }
    else if (argEntryType == "USR<")
    {
        FileType = 0xc3;
    }
    else if (argEntryType == "REL<")
    {
        FileType = 0xc4;
    }
    else if (argEntryType == "DEL")
    {
        FileType = 0x80;
    }
    else if (argEntryType == "SEQ")
    {
        FileType = 0x81;
    }
    else if (argEntryType == "PRG")
    {
        FileType = 0x82;
    }
    else if (argEntryType == "USR")
    {
        FileType = 0x83;
    }
    else if (argEntryType == "REL")
    {
        FileType = 0x84;
    }
    else
    {
        cerr << "***ABORT***\tUnrecognized option -t [default file type] value!\n";
        return EXIT_FAILURE;
    }

    if (!argFirstImportedEntry.empty())
    {
        if (IsNumeric(argFirstImportedEntry))
        {
            FirstImportedEntry = ConvertStringToInt(argFirstImportedEntry);
        }
        else
        {
            cerr << "***ABORT***\tThe value of option -f [first imported entry] must be numeric.\n";
            return EXIT_FAILURE;
        }
    }
    else
    {
        argFirstImportedEntry = "1";
    }

    if (!argLastImportedEntry.empty())
    {
        if (IsNumeric(argLastImportedEntry))
        {
            LastImportedEntry = ConvertStringToInt(argLastImportedEntry);
        }
        else
        {
            cerr << "***ABORT***\tThe value of option -l [last imported entry] must be numeric.\n";
            return EXIT_FAILURE;
        }
    }
    else
    {
        argLastImportedEntry = "last";
    }

    if (!fs::exists(InFileName))
    {
        cerr << "***ABORT***The following DirArt file does not exist:\n\n" << InFileName << "\n";
        return EXIT_FAILURE;
    }

    if (!argPalette.empty())
    {
        if (IsNumeric(argPalette))
        {
            PaletteIdx = ConvertStringToInt(argPalette);
            if ((PaletteIdx < 0) || (PaletteIdx >= NumPalettes))
            {
                cerr << "***ABORT***\tOption -p [palette] must have a value between 00-22.\n";
                return EXIT_FAILURE;
            }
        }
        else
        {
            cerr << "***ABORT***\tOption -p [palette] must have a numeric value.\n";
            return EXIT_FAILURE;
        }
    }
    else
    {
        argPalette = "16";
        PaletteIdx = 16;
    }

    CorrectFilePathSeparators();        //Replace "\" with "/" which is recognized by Windows as well

    //Find the input file's extension
    int ExtStart = InFileName.length();

    for (int i = InFileName.length() - 1; i >= 0; i--)
    {
        if (InFileName[i] == '/')
        {
            //We've reached a path separator before a "." -> no extension
            break;
        }
        else if (InFileName[i] == '.')
        {
            ExtStart = i + 1;
            break;
        }
    }

    for (size_t i = ExtStart; i < InFileName.length(); i++)
    {
        InputType += tolower(InFileName[i]);
    }

    if (OutFileName.empty())
    {
        //Output file name not provided, use input file name without its extension to create output d64 file name
        OutFileName = InFileName.substr(0, InFileName.size() - InputType.size() - 1) + "_dart.d64";
    }

    for (int i = OutFileName.length() - 1; i >= 0; i--)
    {
        if (OutFileName[i] == '/')
        {
            //We've reached a path separator before a "." -> no extension
            break;
        }
        else if (OutFileName[i] == '.')
        {
            ExtStart = i + 1;
            break;
        }
    }

    for (size_t i = ExtStart; i < OutFileName.length(); i++)
    {
        OutputType += tolower(OutFileName[i]);
    }

    if ((OutputType != "png") && (OutputType != "gif") && (OutputType != "d64") && (OutputType != "d81") && (OutputType != "d82"))
    {
        cerr << "***ABORT***\tUnrecognized output file type: " << OutFileName << "\n";
        return EXIT_FAILURE;
    }

	ConfigureInFormat(InputType);
	
	if (OutputType == "png" || OutputType == "gif")
	{
		ConfigureOutFormat(InputType);
	}
	else
	{
		ConfigureOutFormat(OutputType);
	}

    CreateTrackTable();

    if (!OpenOutFile())
    {
        return EXIT_FAILURE;
    }

    string Msg = "";

    if ((FirstImportedEntry != 1) || (LastImportedEntry != 0xffff))
    {
        Msg = "Importing DirArt entries: " + argFirstImportedEntry + " through " + argLastImportedEntry + "\n";
    }
    else
    {
        Msg = "Importing DirArt entries: all\n";
    }

    if (((OutputType == "d64") || (OutputType == "d81") || (OutputType == "d82")) && (InputType != "asm"))
    {
        if (AppendMode)
        {
            Msg += "Import mode: Append, skipping all existing directory entries in " + OutFileName + "\n";

            //Let's find the last used dir entry slot, we will continue with the next, empty one
            if (!FindLastUsedDirPos())
                return EXIT_FAILURE;
        }
        else
        {
            if (!SkipDirEntries())
                return EXIT_FAILURE;    //Currently there is no failure mode in SkipDirEntries()...

            if (AppendMode)
            {
                Msg += "Import mode: Append, skipping all " + to_string(NumDirEntries) + " existing directory entries in " + OutFileName + "\n";
            }
            else
            {
                Msg += "Import mode: Overwrite";
                if (NumSkippedEntries > 0)
                {
                    Msg += ", skipping " + argSkippedEntries + " directory " + ((NumSkippedEntries == 1) ? "entry in " : "entries in ") + OutFileName + "\n";
                }
                else
                {
                    Msg += "\n";
                }
            }
        }
    }

    Msg += "Default DirArt entry type: " + argEntryType + "\n";

    if (InputType == "d64" || InputType == "d81" || InputType == "d82")
    {
		cout <<"Importing DirArt from D" << InputType.substr(1, 2) << " disk image file...\n" << Msg;
        if (!ImportFromDiskImage())          //Import from a disk image (D64, D81, D82)
            return EXIT_FAILURE;
    }
	else if (InputType == "txt")
    {
        cout << "Importing DirArt from text file...\n" << Msg;
        if (!ImportFromTxt())               //Import from a text file, 16 characters per text line
            return EXIT_FAILURE;
    }
    else if (InputType == "prg")
    {
        cout << "Importing DirArt from PRG...\n" << Msg;
        if (!ImportFromBinary())            //Import from a PRG file, first 16 bytes from each 40, or until 0xa0 charaxter found
            return EXIT_FAILURE;
    }
    else if (InputType == "c")
    {
        cout << "Importing DirArt from Marq's PETSCII Editor C array file...\n" << Msg;
        if (!ImportFromCArray())            //Import from Marq's PETSCII Editor C array file to D64
            return EXIT_FAILURE;
    }
    else if (InputType == "asm")
    {
        cout << "Importing DirArt from KickAss ASM source...\n" << Msg;
        if (!ImportFromAsm())               //Import KickAss ASM dirart file to D64
            return EXIT_FAILURE;
    }
    else if (InputType == "json")
    {
        cout << "Importing DirArt from JSON source...\n" << Msg;
        if (!ImportFromJson())              //Import from a JSON file
            return EXIT_FAILURE;
    }
    else if (InputType == "pet")
    {
        cout << "Importing DirArt from PET source...\n" << Msg;
        if (!ImportFromPet())               //Import from PET binary
            return EXIT_FAILURE;
    }
    else if (InputType == "png")
    {
        cout << "Importing DirArt from PNG image...\n" << Msg;
        if (!ImportFromImage())             //Import from PNG image using LodePNG (Copyright (c) 2005-2023 Lode Vandevenne)
            return EXIT_FAILURE;
    }
    else if (InputType == "bmp")
    {
        cout << "Importing DirArt from BMP image...\n" << Msg;
        if (!ImportFromImage())             //Import from BMP image
            return EXIT_FAILURE;
    }
    else
    {
        cout << "Importing DirArt from binary file...\n" << Msg;
        if (!ImportFromBinary())            //Import from any other file, first 16 bytes of each 40 or until 0xa0 character found
            return EXIT_FAILURE;
    }

    //Finally, update the directory header and ID (done separately for ASM and D64 input files)
    if ((InputType != "asm") && (InputType != "d64"))
    {
        SetDiskNameAndId(argDiskName, argDiskID);
    }

    if ((OutputType == "d64") || (OutputType == "d81") || (OutputType == "d82"))
    {
        if (!WriteDiskImage(OutFileName))
        {
            return EXIT_FAILURE;
        }
    }
    else if (OutputType == "png")
    {
        cout << "Converting DirArt to PNG using palette No. " << C64PaletteNames[PaletteIdx] << "\n";
        if (!ConvertD64ToPng())
        {
            return EXIT_FAILURE;
        }
        cout << "Done!\n";
    }
    else if (OutputType == "gif")
    {
        cout << "Converting DirArt to GIF using palette No. " << C64PaletteNames[PaletteIdx];
        if (!ConvertD64ToGif())
        {
            return EXIT_FAILURE;
        }
        cout << "Done!\n";
    }

    if (NumDirEntries == MaxNumDirEntries)
    {
        cout << "\nNumber of directory entries has reached the maximum of " << (dec) << MaxNumDirEntries << ".\n";
    }
    else if (NumDirEntries > 0)
    {
        cout << "\nNumber of directory entries: " << (dec) << NumDirEntries << "\n";
    }

    int NumFreeSectors = 0;

    if (DirTrack == OutFormatDirTrack)
    {
        NumFreeSectors = GetTrackFreeSectors(OutDisk, OutFormatDirTrack);
        NumFreeEntries = NumFreeSectors * 8;
        for (int i = 2; i < 256; i += 32)
        {
            if (OutDisk[OutTrack[DirTrack] + (DirSector * 256) + i] == 0)
            {
                NumFreeEntries++;
            }
        }
    }

    cout << "Directory entry slots remaining unused on track " << dec << OutFormatDirTrack << ": " << dec << NumFreeEntries << "\n";

    if ((DirTrack != OutFormatDirTrack) && (DirTrack != 0))
    {
        cout << "DirArt extends beyond track " << dec << OutFormatDirTrack << ".\n";
    }

    return EXIT_SUCCESS;
}
    
