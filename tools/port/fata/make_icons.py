#!/usr/bin/env python3
"""Launcher icons of the fata flavor, made from the title screen of your own copy of the game.

usage: make_icons.py SOURCE RES_FOLDER [PREVIEW_FOLDER]

SOURCE is either the game's folder (the French title screen, 800x600, is
read from its data_fr.xp3, in place) or that title screen as a .jpg file.
RES_FOLDER receives mipmap-<density>/ic_launcher*.png (adaptive background,
foreground and monochrome layers, legacy square icon); the icons committed
in platforms/android/app/res-fata were made this way. With PREVIEW_FOLDER,
icone-finale.png shows the result on a dark tile, as a launcher would.

The foreground is the "Fata Morgana" logo of the title screen (its top-right
corner, edges faded out); the background is a blurred crop of the title
screen's dark backdrop, with no character art. Requires ffmpeg on PATH. The
ffmpeg used for the committed icons was 9.1; another version may give
slightly different pixels.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'common'))
import xp3lib  # noqa: E402

# bgimage/<"opening" in katakana>.jpg in data_fr.xp3
TITLE = 'bgimage/\u30aa\u30fc\u30d7\u30cb\u30f3\u30b0.jpg'
DENS = [('mdpi', 108, 48), ('hdpi', 162, 72), ('xhdpi', 216, 96), ('xxhdpi', 324, 144), ('xxxhdpi', 432, 192)]

# logo box in the title screen; its edges fade out over FONDU source pixels
X, Y, W, H, FONDU = 500, 2, 300, 200, 18
FADE = f"min(1\\,min(min(X\\,{W-1}-X)\\,min(Y\\,{H-1}-Y))/{FONDU})"
LOGO = f"crop={W}:{H}:{X}:{Y},format=gbrap,geq=r='r(X,Y)':g='g(X,Y)':b='b(X,Y)'"


def ff(graph, out, *inputs):
    args = [a for i in inputs for a in ('-i', i)]
    subprocess.run(['ffmpeg', '-v', 'error', '-y', *args, '-filter_complex', graph, '-frames:v', '1', out],
                   check=True)


def title_screen(source, tmp):
    if os.path.isfile(source):
        return source
    with open(os.path.join(source, 'data_fr.xp3'), 'rb') as f:
        _, entries = xp3lib.read_index(f)
        for e in entries:
            if e['name'].replace('\\', '/') == TITLE:
                path = os.path.join(tmp, 'title.jpg')
                with open(path, 'wb') as out:
                    out.write(xp3lib.read_raw(f, e))
                return path
    sys.exit('title screen not found in data_fr.xp3')


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    res = sys.argv[2]
    preview = sys.argv[3] if len(sys.argv) == 4 else None
    with tempfile.TemporaryDirectory() as tmp:
        src = title_screen(sys.argv[1], tmp)

        # Launchers show about 264 of the 432 units of an adaptive icon:
        # logo 250 wide, its letters centred.
        def fg(c, canvas, out, alpha):
            w = round(canvas * 250 / 432)
            ff(f"[0]{c}:a='{alpha}',scale={w}:-1:flags=lanczos,format=rgba,"
               f"pad={canvas}:{canvas}:(ow-iw)/2+{round(canvas*8/432)}:(oh-ih)/2-{round(canvas*12/432)}"
               ":color=black@0", out, src)

        for d, canvas, legacy in DENS:
            p = os.path.join(res, 'mipmap-' + d)
            os.makedirs(p, exist_ok=True)
            b, f, m, sq = (os.path.join(p, 'ic_launcher%s.png' % s)
                           for s in ('_background', '_foreground', '_monochrome', ''))
            ff(f"[0]crop=200:200:600:330,scale={canvas}:{canvas}:flags=lanczos,"
               f"gblur=sigma={max(1, canvas/100)},format=rgb24", b, src)
            fg(LOGO, canvas, f, f'255*{FADE}')
            fg(f"crop={W}:{H}:{X}:{Y},format=gbrap,geq=r='255':g='255':b='255'", canvas, m,
               f'clip((0.3*r(X,Y)+0.59*g(X,Y)+0.11*b(X,Y)-30)*1.6\\,0\\,255)*{FADE}')
            vis = round(canvas * 264 / 432)
            ff(f"[0][1]overlay=format=auto,crop={vis}:{vis},scale={legacy}:{legacy}:flags=lanczos,format=rgb24",
               sq, b, f)

    if preview:
        os.makedirs(preview, exist_ok=True)
        p = os.path.join(res, 'mipmap-xxxhdpi/ic_launcher')
        r = ("format=rgba,geq=r='r(X,Y)':g='g(X,Y)':b='b(X,Y)':"
             "a='255*lte(pow(abs(X-W/2)/(W/2),4)+pow(abs(Y-H/2)/(H/2),4),1)'")
        ff(f"[0][1]overlay=format=auto,crop=264:264,scale=432:432:flags=lanczos,{r},split[a][a2];"
           "[a2]scale=170:-1:flags=lanczos[s];"
           "color=0x2b3440:s=1150x512:d=1[c];color=0x4a6fa5:s=264x264:d=1[k];[2]crop=264:264[mm];"
           f"[k][mm]overlay,scale=432:432,{r}[mo];"
           "[c][a]overlay=40:40[t];[t][s]overlay=494:171[t];[t][mo]overlay=690:40",
           os.path.join(preview, 'icone-finale.png'),
           p + '_background.png', p + '_foreground.png', p + '_monochrome.png')


if __name__ == '__main__':
    main()
