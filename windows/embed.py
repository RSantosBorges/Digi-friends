from pathlib import Path
import json
import struct
import cairo

base = Path(__file__).resolve().parent
data = json.loads((base/'cenas.json').read_text(encoding='utf-8'))
p = base/'sprites'
def literal(s):
    # Zig/Clang compiles UTF-8 source into UTF-16 wchar_t literals for Windows.
    return 'L'+json.dumps(s,ensure_ascii=False)

with (base/'assets.h').open('w', encoding='utf-8', newline='\n') as f:
    def put(s):
        f.write(s+'\n')
    put('typedef struct { int w,h; const unsigned int *px; } Sprite;')
    files=[]
    for pet in range(3):
        if not pet:
            sources=[p/f'small-{i}.png' for i in range(15)]+[p/f'portrait-{i}.png' for i in range(5)]
        else:
            parent=p/('veemon' if pet==1 else 'growlmon')
            sources=[parent/f'{kind}-{i}.png' for kind in ('front','back') for i in range(6)]
            sources += [parent/(n+'.png') for n in ('crouch','hop','sit','portrait-0','portrait-1','portrait-2','portrait-hop','damage')]
        frames=[]
        for i,path in enumerate(sources):
            a=cairo.ImageSurface.create_from_png(str(path))
            width,height=a.get_width(),a.get_height()
            pixels=a.get_data()
            rgb=[value for row in range(height) for (value,) in struct.iter_unpack('=I',pixels[row*a.get_stride():row*a.get_stride()+width*4])]
            name=f'asset_{pet}_{i}'
            put('static const unsigned int '+name+'[]={')
            for at in range(0,len(rgb),24):
                put(','.join(format(v,'#x') for v in rgb[at:at+24])+',')
            put('};')
            frames.append('{'+f'{width},{height},{name}'+'}')
        files.append('{'+','.join(frames)+'}')
    put('static const Sprite all_frames[3][20]={'+','.join(files)+'};')
    put('typedef struct { const wchar_t *text,*a,*b,*ra,*rb; } Phrase;')
    for i,pool in enumerate(data['solo']):
        put(f'static const Phrase texts_{i}[]={{')
        for row in pool:
            put('{'+','.join([literal(v) for v in row]+['0']*(5-len(row)))+'},')
        put('};')
    put('static const Phrase *const phrases[]={texts_0,texts_1,texts_2};')
    put('static const int phrase_count[]={sizeof(texts_0)/sizeof(*texts_0),sizeof(texts_1)/sizeof(*texts_1),sizeof(texts_2)/sizeof(*texts_2)};')
    put('typedef struct { int count,mask; int who[3]; const wchar_t *lines[3]; int action; } Scene;')
    groups=[]
    for key in ('0-1','0-2','1-2','0-1-2'):
        mask = sum(1 << int(i) for i in key.split('-'))
        name = f'scenes_{mask}'
        put(f'static const Scene {name}[]={{')
        for scene in data[key]:
            turns=scene['turns']
            assert set(int(i) for i in key.split('-')) == {i for i,_ in turns}
            row='{'+f'{len(turns)},{mask},'
            row+='{'+','.join(str(i) for i,_ in turns)+'},{'+','.join(literal(t) for _,t in turns)+'},'
            row+=str({'sit':2,'rest':2,'hop':0,'bump':1,'roar':3}[scene['action']])+'},'
            put(row)
        put('};')
        groups.append(f'[{mask}]={{{name},sizeof({name})/sizeof(*{name})}}')
    put('static const struct {const Scene *scenes; int count;} groups[8]={'+','.join(groups)+'};')
