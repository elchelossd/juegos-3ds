"""Genera la voz de Brasa (PCM16 mono, 24000 Hz) en romfs/voice a partir de source/lines.def.
Voz sintetica Kokoro-82M (licencia Apache 2.0) con sherpa-onnx. No imita a ninguna persona concreta.
Uso: python host/gen_voice.py carpeta_del_modelo [archivo .wav de muestra]"""
import os, re, sys, wave, numpy as np, sherpa_onnx as so
d = sys.argv[1]
tts = so.OfflineTts(so.OfflineTtsConfig(model=so.OfflineTtsModelConfig(num_threads=4, kokoro=so.OfflineTtsKokoroModelConfig(
    model=d+'/model.int8.onnx', voices=d+'/voices.bin', tokens=d+'/tokens.txt', data_dir=d+'/espeak-ng-data'))))
lines = re.findall(r'^L\((\w+), "([^"]+)"', open('source/lines.def', encoding='utf8').read(), re.M)
DEMO = (0, 2, 10, 17, 22, 31, 37, 46, 57); demo, total, top = [], 0, 0
for i, (g, t) in enumerate(lines):
    f = f'romfs/voice/{i:02d}.pcm'
    if os.path.exists(f):  # ya hecha: borra el archivo para regenerarla
        p = open(f, 'rb').read(); total += len(p); top = max(top, len(p))
        if i in DEMO: demo += [p, bytes(24000)]
        continue
    a = tts.generate(t, sid=1, speed=0.92 if g.startswith('SCENE') or g == 'ENDING' else 1.0)
    assert a.sample_rate == 24000
    x = np.array(a.samples); loud = np.where(np.abs(x) > .012)[0]
    x = x[max(0, loud[0]-480):loud[-1]+1900]; x = x/np.abs(x).max()
    x = np.tanh(x*1.8); x *= .88/np.abs(x).max()          # algo de compresion para el altavoz
    x[:120] *= np.linspace(0, 1, 120); x[-900:] *= np.linspace(1, 0, 900)
    p = (x*32767).astype('<i2').tobytes(); open(f, 'wb').write(p)
    total += len(p); top = max(top, len(p))
    if i in DEMO: demo += [p, bytes(24000)]
print(len(lines), 'frases', total//1024, 'KB; la mayor', top//1024, 'KB')
if len(sys.argv) > 2:
    with wave.open(sys.argv[2], 'wb') as w: w.setparams((1, 2, 24000, 0, 'NONE', '')); w.writeframes(b''.join(demo))
