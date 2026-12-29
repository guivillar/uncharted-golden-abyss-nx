"""the runtime's words (game_texts.h) out of launcher.cpp, which is not built for the Switch"""
import sys,re
s=open(sys.argv[1]+'/src/launcher/launcher.cpp',encoding='utf-8').read()
o='#include "game_texts.h"\n#include <cstdlib>\n#include <cstring>\n'
for l in ('English','Portuguese'):
    a=s.index('const char* const kGameTexts%s[GT_COUNT] = {'%l); o+=s[a:s.index('\n};',a)+3].replace('const char* const','static const char* const',1)+'\n'
o+='''extern "C" const char* game_text(int id) {
    if (id < 0 || id >= GT_COUNT) return "";
    static const bool pt = [] { const char* l = getenv("NX_LANGUAGE"); return l && !strcmp(l, "pt"); }();
    return (pt ? kGameTextsPortuguese : kGameTextsEnglish)[id];
}
'''
open(sys.argv[2],'w',encoding='utf-8').write(o)
