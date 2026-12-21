from pathlib import Path
import json
import struct
import cairo

base = Path(__file__).resolve().parent
catalogs = {
    lang: json.loads((base / filename).read_text(encoding="utf-8"))
    for lang, filename in (
        ("pt", "cenas.json"), ("en", "cenas.en.json"), ("es", "cenas.es.json")
    )
}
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
            parent = p / 'lopmon'
            sources = [parent / f'small-{i}.png' for i in range(15)] + [parent / f'portrait-{i}.png' for i in range(5)]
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
    put("typedef struct { const wchar_t *text, *a, *b, *ra, *rb; } Phrase;")
    put("typedef struct { int count, mask; int who[3]; const wchar_t *lines[3]; int action; } Scene;")
    put("typedef struct { const Scene *scenes; int count; } SceneGroup;")
    put("typedef struct { const Phrase *phrases[3]; int phrase_count[3]; SceneGroup groups[8]; } Catalog;")
    languages = []
    for lang, data in catalogs.items():
        assert len(data["solo"]) == 3
        solos = []
        for actor, pool in enumerate(data["solo"]):
            assert pool
            name = f"texts_{lang}_{actor}"
            put(f"static const Phrase {name}[] = {{")
            for row in pool:
                assert len(row) in (1, 5)
                fields = [literal(value) for value in row] + ["0"] * (5 - len(row))
                put("{" + ",".join(fields) + "},")
            put("};")
            solos.append(name)
        groups = []
        for key in ("0-1", "0-2", "1-2", "0-1-2"):
            participants = {int(i) for i in key.split("-")}
            mask = sum(1 << i for i in participants)
            name = f"scenes_{lang}_{mask}"
            pool = data[key]
            assert pool
            put(f"static const Scene {name}[] = {{")
            for scene in pool:
                turns = scene["turns"]
                assert 2 <= len(turns) <= 3 and {i for i, _ in turns} == participants
                speakers = ",".join(str(i) for i, _ in turns)
                lines = ",".join(literal(text) for _, text in turns)
                action = {"sit": 2, "rest": 2, "hop": 0, "bump": 1, "roar": 3}[scene["action"]]
                put(f"{{{len(turns)},{mask},{{{speakers}}},{{{lines}}},{action}}},")
            put("};")
            groups.append(f"[{mask}]={{{name},sizeof({name})/sizeof(*{name})}}")
        counts = [f"sizeof({name})/sizeof(*{name})" for name in solos]
        sections = [",".join(solos), ",".join(counts), ",".join(groups)]
        languages.append("{" + ",".join("{" + section + "}" for section in sections) + "}")
    put("static const Catalog catalogs[] = {" + ",".join(languages) + "};")
