// AdjustMoni.dll compatibility: global function AdjustMoni(dictionary).
//
// The Windows plugin (used by The House in Fata Morgana to place its Yes/No
// dialog) works out which monitor a first rectangle lies on, then moves a
// second rectangle so that it fits on that monitor. Behaviour rebuilt from
// what the plugin does, as read in its machine code:
//
//  - first rectangle: "window" (a Window, through its HWND), else "left",
//    "top" and "right"/"bottom" or "width"/"height";
//  - second rectangle: "window2", else "left2", "top2" and
//    "right2"/"bottom2" or "width2"/"height2";
//  - with a second rectangle, the result is %[ x, y ]: its left/top, moved
//    so that it does not cross the monitor's left/top edge, then its
//    right/bottom edge (the right/bottom correction wins);
//  - without one, the result is the monitor rectangle
//    %[ left, top, right, bottom ].
//
// krkr2 has a single screen, so the monitor is always the desktop; the
// first rectangle only chose between monitors and is not needed here.
#include "ncbind.hpp"
#include "visual/impl/TVPScreen.h"

#define NCB_MODULE_NAME TJS_W("AdjustMoni.dll")

namespace {
    struct Rect {
        tjs_int left = 0, top = 0, right = 0, bottom = 0;
    };

    bool HasMember(iTJSDispatch2 *dict, const tjs_char *name) {
        tTJSVariant value;
        return TJS_SUCCEEDED(dict->PropGet(TJS_MEMBERMUSTEXIST, name, nullptr,
                                           &value, dict)) &&
            value.Type() != tvtVoid;
    }

    tjs_int GetInt(iTJSDispatch2 *dict, const tjs_char *name) {
        tTJSVariant value;
        dict->PropGet(0, name, nullptr, &value, dict);
        return value.Type() == tvtVoid ? 0 : (tjs_int)value.AsInteger();
    }

    // Rectangle of a Window object: its left, top, width and height.
    Rect WindowRect(iTJSDispatch2 *dict, const tjs_char *key) {
        tTJSVariant value;
        dict->PropGet(0, key, nullptr, &value, dict);
        Rect r;
        if(value.Type() != tvtObject)
            return r;
        iTJSDispatch2 *window = value.AsObjectNoAddRef();
        r.left = GetInt(window, TJS_W("left"));
        r.top = GetInt(window, TJS_W("top"));
        r.right = r.left + GetInt(window, TJS_W("width"));
        r.bottom = r.top + GetInt(window, TJS_W("height"));
        return r;
    }

    // Second rectangle; false when the dictionary gives none.
    bool TargetRect(iTJSDispatch2 *dict, Rect &r) {
        if(HasMember(dict, TJS_W("window2"))) {
            r = WindowRect(dict, TJS_W("window2"));
            return true;
        }
        if(!HasMember(dict, TJS_W("left2")))
            return false;
        r.left = GetInt(dict, TJS_W("left2"));
        r.top = GetInt(dict, TJS_W("top2"));
        if(HasMember(dict, TJS_W("right2"))) {
            r.right = GetInt(dict, TJS_W("right2"));
            r.bottom = GetInt(dict, TJS_W("bottom2"));
        } else if(HasMember(dict, TJS_W("width2"))) {
            r.right = r.left + GetInt(dict, TJS_W("width2"));
            r.bottom = r.top + GetInt(dict, TJS_W("height2"));
        }
        // As in the plugin: "left2" alone still counts as a second
        // rectangle, with right/bottom left at zero.
        return true;
    }

    void SetInt(iTJSDispatch2 *dict, const tjs_char *name, tjs_int value) {
        tTJSVariant v(value);
        dict->PropSet(TJS_MEMBERENSURE, name, nullptr, &v, dict);
    }

    tjs_error AdjustMoni(tTJSVariant *result, tjs_int count,
                         tTJSVariant **args, iTJSDispatch2 *) {
        if(count < 1)
            return TJS_E_BADPARAMCOUNT;
        if(args[0]->Type() != tvtObject)
            return TJS_E_INVALIDPARAM;
        iTJSDispatch2 *dict = args[0]->AsObjectNoAddRef();

        Rect monitor;
        monitor.left = tTVPScreen::GetDesktopLeft();
        monitor.top = tTVPScreen::GetDesktopTop();
        monitor.right = monitor.left + tTVPScreen::GetDesktopWidth();
        monitor.bottom = monitor.top + tTVPScreen::GetDesktopHeight();

        iTJSDispatch2 *out = TJSCreateDictionaryObject();
        Rect target;
        if(TargetRect(dict, target)) {
            tjs_int x = target.left, y = target.top;
            if(target.left < monitor.left)
                x = monitor.left;
            if(target.top < monitor.top)
                y = monitor.top;
            if(monitor.right < target.right)
                x = monitor.right - (target.right - target.left);
            if(monitor.bottom < target.bottom)
                y = monitor.bottom - (target.bottom - target.top);
            SetInt(out, TJS_W("x"), x);
            SetInt(out, TJS_W("y"), y);
        } else {
            SetInt(out, TJS_W("left"), monitor.left);
            SetInt(out, TJS_W("top"), monitor.top);
            SetInt(out, TJS_W("right"), monitor.right);
            SetInt(out, TJS_W("bottom"), monitor.bottom);
        }
        if(result)
            *result = tTJSVariant(out, out);
        out->Release();
        return TJS_S_OK;
    }
} // namespace

NCB_REGISTER_FUNCTION(AdjustMoni, AdjustMoni);
