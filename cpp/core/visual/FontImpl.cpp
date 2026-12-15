#include "FontImpl.h"
#include "FontSystem.h"
#include <ft2build.h>
#include FT_TRUETYPE_IDS_H
#include FT_SFNT_NAMES_H
#include FT_TRUETYPE_TABLES_H
#include FT_FREETYPE_H
#include "StorageIntf.h"
#include "DebugIntf.h"
#include "MsgIntf.h"
#include <map>
#include <cmath>
#include "Application.h"
#include "Platform.h"
#include "TVPLog.h"
#include "ConfigManager/IndividualConfigManager.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <cocos/platform/CCFileUtils.h>
#include "StorageImpl.h"
#include "BinaryStream.h"

tTJSHashTable<ttstr, TVPFontNamePathInfo, tTVPttstrHash> TVPFontNames;
extern FontSystem *TVPFontSystem; // null until the first layer is created
static ttstr TVPResolvedDefaultFontName;
const ttstr &TVPGetDefaultFontName() { return TVPResolvedDefaultFontName; }
void TVPGetAllFontList(std::vector<ttstr> &list) {
    auto itend = TVPFontNames.GetLast();
    for(auto it = TVPFontNames.GetFirst(); it != itend; ++it) {
        list.push_back(it.GetKey());
    }
}

static FT_Library TVPFontLibrary;

const FT_Library TVPGetFontLibrary() {

    if(!TVPFontLibrary) {
        FT_Error error = FT_Init_FreeType(&TVPFontLibrary);
        if(error)
            TVPThrowExceptionMessage(
                (ttstr(TJS_W("Initialize FreeType failed, error = ")) +
                 TJSIntegerToString((tjs_int)error))
                    .c_str());
        TVPInitFontNames();
    }
    return TVPFontLibrary;
}

void TVPReleaseFontLibrary() {
    if(TVPFontLibrary) {
        FT_Done_FreeType(TVPFontLibrary);
    }
}
//---------------------------------------------------------------------------
// A family usually comes as several files carrying the same family name
// (Regular, Bold, Italic...). Windows keeps them all and picks one by the
// requested weight and slant; this table keeps one file per name, and used
// to keep whichever came last, so the order in which a directory was listed
// decided whether a game's text came out in the regular, bold or italic
// face. Keep the face Windows would pick for a plain request instead: bold
// and italic text is then synthesised from it, as for single-file families.
//
// FreeType's family_name is the typographic family (name ID 16) when the
// font has one, so it gathers faces that Windows lists under other names:
// "Libre Franklin Medium" and "Libre Franklin Black" both have the
// typographic family "Libre Franklin", which on Windows (name ID 1) is only
// the Bold and Bold Italic files. A face registered under a name that is
// not its Windows family name therefore ranks after every face whose
// Windows family name it is; within each group, the upright face closest to
// normal weight wins.
static ttstr TVPWindowsFamilyName(FT_Face face) {
    const FT_UInt count = FT_Get_Sfnt_Name_Count(face);
    for(FT_UInt j = 0; j < count; ++j) {
        FT_SfntName name;
        if(FT_Get_Sfnt_Name(face, j, &name) ||
           name.name_id != TT_NAME_ID_FONT_FAMILY ||
           name.platform_id != TT_PLATFORM_MICROSOFT ||
           name.encoding_id != TT_MS_ID_UNICODE_CS ||
           name.language_id != TT_MS_LANGID_ENGLISH_UNITED_STATES)
            continue;
        std::vector<tjs_char> tmp(name.string_len / 2 + 1);
        for(FT_UInt k = 0; k < name.string_len / 2; ++k)
            tmp[k] = (name.string[k * 2] << 8) | name.string[k * 2 + 1];
        return ttstr(&tmp.front());
    }
    return ttstr();
}

static int TVPFontFaceRank(FT_Face face) {
    int weight = (face->style_flags & FT_STYLE_FLAG_BOLD) ? 700 : 400;
    if(const auto *os2 =
           static_cast<const TT_OS2 *>(FT_Get_Sfnt_Table(face, FT_SFNT_OS2)))
        if(os2->version != 0xFFFF && os2->usWeightClass != 0)
            weight = os2->usWeightClass;
    const int distance = weight > 400 ? weight - 400 : 400 - weight;
    return ((face->style_flags & FT_STYLE_FLAG_ITALIC) ? 1000 : 0) + distance;
}

// Rank of a face registered under its FreeType family_name.
static int TVPFamilyNameRank(FT_Face face) {
    const ttstr windowsName = TVPWindowsFamilyName(face);
    const bool otherName = !windowsName.IsEmpty() &&
        windowsName != ttstr((tjs_nchar *)face->family_name);
    return (otherName ? 10000 : 0) + TVPFontFaceRank(face);
}

static void TVPAddFontName(const ttstr &name,
                           const TVPFontNamePathInfo &info) {
    if(const TVPFontNamePathInfo *known = TVPFontNames.Find(name))
        if(known->Rank < info.Rank)
            return;
    TVPFontNames.Add(name, info);
    if(TVPFontSystem)
        TVPFontSystem->NotifyFontAdded(name);
}

//---------------------------------------------------------------------------
static int TVPInternalEnumFonts(
    FT_Byte *pBuf, int buflen, const ttstr &FontPath,
    const std::function<tTJSBinaryStream *(TVPFontNamePathInfo *)> &getter) {
    unsigned int faceCount = 0;
    FT_Face fontface;
    FT_Error error =
        FT_New_Memory_Face(TVPGetFontLibrary(), pBuf, buflen, 0, &fontface);
    if(error) {
        TVPAddLog(ttstr(TJS_W("Load Font \"") + FontPath + "\" failed (" +
                        TJSIntegerToString((int)error) + ")"));
        return faceCount;
    }
    int nFaceNum = fontface->num_faces;
    for(int i = 0; i < nFaceNum; ++i) {
        if(i > 0) {
            if(FT_New_Memory_Face(TVPGetFontLibrary(), pBuf, buflen, i,
                                  &fontface)) {
                continue;
            }
        }
        if(FT_IS_SCALABLE(fontface)) {
            FT_UInt namecount = FT_Get_Sfnt_Name_Count(fontface);
            int addCount = 0;
            for(FT_UInt j = 0; j < namecount; ++j) {
                FT_SfntName name;
                if(FT_Get_Sfnt_Name(fontface, j, &name)) {
                    continue;
                }
                if(name.name_id != TT_NAME_ID_FONT_FAMILY) {
                    continue;
                }
                if(name.platform_id != TT_PLATFORM_MICROSOFT) {
                    continue;
                }
                switch(name.language_id) { // for CJK names
                    case TT_MS_LANGID_JAPANESE_JAPAN:
                    case TT_MS_LANGID_CHINESE_GENERAL:
                    case TT_MS_LANGID_CHINESE_TAIWAN:
                    case TT_MS_LANGID_CHINESE_PRC:
                    case TT_MS_LANGID_CHINESE_HONG_KONG:
                    case TT_MS_LANGID_CHINESE_SINGAPORE:
                    case TT_MS_LANGID_KOREAN_EXTENDED_WANSUNG_KOREA:
                    case TT_MS_LANGID_KOREAN_JOHAB_KOREA:
                        break;
                    default:
                        continue;
                }
                ttstr fontname;
                if(name.encoding_id == TT_MS_ID_UNICODE_CS) {
                    std::vector<tjs_char> tmp;
                    int namelen = name.string_len / 2;
                    tmp.resize(namelen + 1);
                    for(int k = 0; k < namelen; ++k) {
                        tmp[k] = (name.string[k * 2] << 8) |
                            (name.string[k * 2 + 1]);
                    }
                    fontname = &tmp.front();
                } else {
                    continue;
                }
                TVPFontNamePathInfo info;
                info.Path = FontPath;
                // face index inside the file, not the name-record index: with
                // the latter, a collection's faces registered under their
                // localized names (e.g. the three faces of msgothic.ttc)
                // could not be opened and fell back to the default font.
                info.Index = i;
                info.Getter = getter;
                info.Rank = TVPFontFaceRank(fontface);
                TVPAddFontName(fontname, info);
                addCount = 1;
            }
            /*if (!addCount)*/ {
                ttstr fontname((tjs_nchar *)fontface->family_name);
                TVPFontNamePathInfo info;
                info.Path = FontPath;
                info.Index = i;
                info.Getter = getter;
                info.Rank = TVPFamilyNameRank(fontface);
                TVPAddFontName(fontname, info);
            }
            ++faceCount;
        }

        FT_Done_Face(fontface);
    }
    return faceCount;
}

/**
 *  only support little word!!!
 * @param FontPath font path str
 * @return load failed return 0, otherwise > 0
 */
int TVPEnumFontsProc(const ttstr &FontPath) {
    if(!TVPIsExistentStorageNoSearch(FontPath)) {
        return 0;
    }

    tTJSBinaryStream *Stream = TVPCreateStream(FontPath, TJS_BS_READ);
    if(!Stream) {
        return 0;
    }
    int bufflen = Stream->GetSize();
    std::vector<FT_Byte> buf;
    buf.resize(bufflen);
    Stream->ReadBuffer(&buf.front(), bufflen);
    delete Stream;
    return TVPInternalEnumFonts(&buf.front(), bufflen, FontPath, nullptr);
}

tTJSBinaryStream *TVPCreateFontStream(const ttstr &fontname) {
    TVPFontNamePathInfo *info = TVPFindFont(fontname);
    if(!info) {
        info = TVPFontNames.Find(TVPResolvedDefaultFontName);
        if(!info)
            return nullptr;
    }
    if(info->Getter) {
        return info->Getter(info);
    }
    return TVPCreateBinaryStreamForRead(info->Path, TJS_W(""));
}

//---------------------------------------------------------------------------
#ifdef __ANDROID__
extern std::vector<ttstr> Android_GetExternalStoragePath();
extern ttstr Android_GetInternalStoragePath();
extern ttstr Android_GetApkStoragePath();
#endif
void TVPInitFontNames() {
    static bool TVPFontNamesInit = false;
    // enumlate all fonts
    if(TVPFontNamesInit)
        return;
    TVPFontNamesInit = true;
#ifdef __ANDROID__
    std::vector<ttstr> pathlist = Android_GetExternalStoragePath();
#endif
    do {
        ttstr userFont =
            IndividualConfigManager::GetInstance()->GetValue<std::string>(
                "default_font", "");
        if(!userFont.IsEmpty() && TVPEnumFontsProc(userFont))
            break;

        if(TVPEnumFontsProc(TVPGetAppPath() + "default.ttf"))
            break;
        if(TVPEnumFontsProc(TVPGetAppPath() + "default.ttc"))
            break;
        if(TVPEnumFontsProc(TVPGetAppPath() + "default.otf"))
            break;
        if(TVPEnumFontsProc(TVPGetAppPath() + "default.otc"))
            break;
#if defined(__ANDROID__)
        int fontCount = 0;
        for(const ttstr &path : pathlist) {
            fontCount += TVPEnumFontsProc(path + "/default.ttf");
            if(fontCount)
                break;
        }
        if(fontCount)
            break;

        if(TVPEnumFontsProc(Android_GetInternalStoragePath() + "/default.ttf"))
            break;
#elif defined(WIN32)
        if(TVPEnumFontsProc(TJS_W("file://./c/Windows/Fonts/msyh.ttf")))
            break;
        if(TVPEnumFontsProc(TJS_W("file://./c/Windows/Fonts/simhei.ttf")))
            break;
#endif

        { // from internal storage
            auto data = cocos2d::FileUtils::getInstance()->getDataFromFile(
                "NotoSansCJK-Regular.ttc");
            if(data.isNull()) {
                G_CoreLog.critical("can't found internal font file!");
                exit(-1);
            }
            if(TVPInternalEnumFonts(
                   data.getBytes(), data.getSize(), "NotoSansCJK-Regular.ttc",
                   [](TVPFontNamePathInfo *info) -> tTJSBinaryStream * {
                       auto data =
                           cocos2d::FileUtils::getInstance()->getDataFromFile(
                               info->Path.AsStdString());
                       auto *ret = new tTVPMemoryStream();
                       ret->WriteBuffer(data.getBytes(), data.getSize());
                       ret->SetPosition(0);
                       return ret;
                   }))
                break;
        }
    } while(false);
    if(TVPFontNames.GetCount() > 0) {
        // set default fontface name
        TVPResolvedDefaultFontName = TVPFontNames.GetLast().GetKey();
    }

    // check exePath + "/fonts/*.ttf"
    {
        std::vector<ttstr> list;
        auto lister = [&](const ttstr &name, tTVPLocalFileInfo *s) {
            if(s->Mode & (S_IFREG | S_IFDIR)) {
                list.emplace_back(name);
            }
        };
#ifdef __ANDROID__
        TVPGetLocalFileListAt(Android_GetInternalStoragePath() + "/fonts",
                              lister);
        for(const ttstr &path : pathlist) {
            TVPGetLocalFileListAt(path + "/fonts", lister);
        }
#endif
        TVPGetLocalFileListAt(TVPGetAppPath() + "/fonts", lister);
        auto itend = list.end();
        for(auto it = list.begin(); it != itend; ++it) {
            TVPEnumFontsProc(*it);
        }
    }

    if(TVPResolvedDefaultFontName.IsEmpty()) {
        TVPShowSimpleMessageBox(
            ("Could not found any font.\nPlease ensure that at "
             "least \"default.ttf\" exists"),
            "Exception Occured");
    }
}
//---------------------------------------------------------------------------
TVPFontNamePathInfo *TVPFindFont(const ttstr &fontname) {
    // check existence of font
    TVPInitFontNames();

    TVPFontNamePathInfo *info = nullptr;
    if(!fontname.IsEmpty() && fontname[0] == TJS_W('@')) { // vertical version
        info = TVPFontNames.Find(fontname.c_str() + 1);
    }
    if(!info) {
        info = TVPFontNames.Find(fontname);
    }
    return info;
}

tjs_uint32 tTVPttstrHash::Make(const ttstr &val) {
    const tjs_char *ptr = val.c_str();
    if(*ptr == 0)
        return 0;
    tjs_uint32 v = 0;
    while(*ptr) {
        v += *ptr;
        v += (v << 10);
        v ^= (v >> 6);
        ptr++;
    }
    v += (v << 3);
    v ^= (v >> 11);
    v += (v << 15);
    if(!v)
        v = (tjs_uint32)-1;
    return v;
}
