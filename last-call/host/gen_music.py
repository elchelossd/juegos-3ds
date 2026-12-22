"""Compone las cuatro canciones (PCM16 mono, 22050 Hz) en romfs/music. Todas comparten el tema de Brasa.
Uso: python host/gen_music.py [carpeta para copias .wav]   (necesita numpy)"""
import sys, wave, numpy as np
R = 22050; rng = np.random.default_rng(11)
hz = lambda m: 440*2**((m-69)/12)
MINOR = [0, 2, 3, 5, 7, 8, 10]; MAJOR = [0, 2, 4, 5, 7, 9, 11]
def T(d): return np.arange(int(d*R))/R
def env(t, a, decay, rel=.04):
    return np.minimum(1, t/a)*np.exp(-t*decay)*np.minimum(1, (t[-1]-t)/rel)
def add(f, t, hs): return sum(a*np.sin(2*np.pi*f*k*t)*np.exp(-t*q) for k, a, q in hs if f*k < 10000)
# --- instrumentos: (nota, duracion) -> onda ---
def epiano(m, d): t = T(d+.35); f = hz(m); return np.sin(2*np.pi*f*t+1.3*np.exp(-5*t)*np.sin(2*np.pi*f*t)+.25*np.exp(-14*t)*np.sin(2*np.pi*f*7*t))*env(t, .004, 1.9, .3)*(1+.15*np.sin(2*np.pi*4.6*t))
def bass(m, d): t = T(d); return add(hz(m), t, [(1, 1, 1), (2, .7, 3), (3, .4, 5), (4, .2, 8), (5, .1, 9)])*env(t, .006, 1.4, .05)
def vibes(m, d): t = T(d+.7); return add(hz(m), t, [(1, 1, 0), (4, .28, 4), (9.8, .07, 16)])*env(t, .003, 2.4, .4)*(1+.2*np.sin(2*np.pi*5.2*t))
def nylon(m, d): t = T(d+.25); return add(hz(m), t, [(k, 1/k**1.1, .9*k) for k in range(1, 9)])*env(t, .003, 1.6, .2)
def reed(m, d):
    t = T(d+.05); vib = .012*np.sin(2*np.pi*5.1*t)*np.minimum(1, t/.35); f = hz(m)
    ph = 2*np.pi*f*(t+np.cumsum(vib)/R)
    return sum(a*np.sin(k*ph) for k, a in ((1, 1), (2, .22), (3, .42), (4, .1), (5, .16), (7, .05)) if f*k < 9000)*env(t, .045, .25, .09)
def organ(m, d): t = T(d); return add(hz(m), t, [(1, 1, 0), (2, .6, 0), (3, .4, 0), (4, .3, 0), (6, .12, 0)])*env(t, .008, .6, .03)
def lead(m, d):
    t = T(d+.06); ph = 2*np.pi*hz(m)*(t+.0009*np.sin(2*np.pi*5.8*t)*np.minimum(1, t/.2))
    return np.tanh(1.8*sum(np.sin(k*ph)/k for k in range(1, 8) if hz(m)*k < 9000))*env(t, .01, .7, .06)
def pad(m, d):
    t = T(d+.6); return sum(sum(np.sin(2*np.pi*hz(m)*k*q*t+k)/k**1.6 for k in range(1, 6)) for q in (.997, 1.003))*np.minimum(1, t/.5)*np.minimum(1, (t[-1]-t)/.6)
def box(m, d): t = T(d+.9); return add(hz(m+12), t, [(1, 1, 0), (2.9, .3, 9), (6.2, .1, 20)])*env(t, .002, 3, .5)
# --- percusion ---
def nz(d, lo, hi, q):
    n = int(d*R); s = np.fft.rfft(rng.normal(size=n)); f = np.fft.rfftfreq(n, 1/R); s[(f < lo) | (f > hi)] = 0
    x = np.fft.irfft(s, n); t = np.arange(n)/R; return x/np.abs(x).max()*np.exp(-t*q)*np.minimum(1, t/.001)
def kick(): t = T(.22); return np.sin(2*np.pi*(48*t+70*(1-np.exp(-t*30))/30))*np.exp(-t*14)+.12*nz(.22, 1500, 5000, 120)
def snare(): t = T(.18); return .7*nz(.18, 900, 8000, 22)+.5*np.sin(2*np.pi*190*t)*np.exp(-t*26)
def brush(): return nz(.20, 2500, 9500, 14)
def hat(): return nz(.06, 6000, 10500, 60)
def ride(): t = T(.35); return .6*nz(.35, 5500, 10500, 12)+.12*np.sin(2*np.pi*4300*t)*np.exp(-t*9)
def shaker(): return nz(.08, 4500, 10500, 38)
def rim(): t = T(.05); return np.sin(2*np.pi*1650*t)*np.exp(-t*90)+.3*nz(.05, 1000, 5000, 90)
def tom(m): t = T(.3); return np.sin(2*np.pi*(hz(m)*t+30*(1-np.exp(-t*20))/20))*np.exp(-t*9)
# --- el tema: por compas, (tiempo, grado de la escala, duracion) ---
A = [[(0,4,1.5),(1.5,5,.5),(2,4,1),(3,2,1)], [(0,3,1.5),(1.5,4,.5),(2,3,2)], [(0,3,1.5),(1.5,4,.5),(2,3,1),(3,1,1)], [(0,2,3)],
     [(0,2,1),(1,4,1),(2,7,2)], [(0,8,1.5),(1.5,7,.5),(2,5,2)], [(0,4,1),(1,6,1),(2,8,1),(3,6,1)], [(0,7,3)]]
B = [[(0,10,2),(2,9,1),(3,8,1)], [(0,8,1.5),(1.5,6,.5),(2,6,2)], [(0,9,2),(2,8,1),(3,7,1)], [(0,7,1.5),(1.5,5,.5),(2,5,2)],
     [(0,5,1),(1,7,1),(2,10,2)], [(0,9,1.5),(1.5,8,.5),(2,7,2)], [(0,8,1),(1,6,1),(2,4,1),(3,6,1)], [(0,8,3)]]
CA = [0, 3, 6, 2, 5, 1, 4, 0]; CB = [3, 6, 2, 5, 3, 0, 4, 4]
def song(name, key, scale, bpm, form, swing=.5):
    """form: lista de (seccion, instrumento de la melodia, octava, estilo, intensidad)"""
    b = 60/bpm; bars = 8*len(form); buf = np.zeros(round(bars*4*b*R)); wet = np.zeros_like(buf); L = len(buf)
    def put(beat, x, v, send=.25):
        whole = int(beat); fr = beat-whole
        beat = whole+(fr*swing/.5 if fr <= .5 else swing+(fr-.5)*(1-swing)/.5)
        i = (int((beat*b+rng.normal(0, .003))*R)+np.arange(len(x))) % L
        np.add.at(buf, i, x*v); np.add.at(wet, i, x*v*send)
    def pitch(deg, chord=None):
        s = scale[deg % 7]
        if scale is MINOR and chord == 4 and deg % 7 == 6: s = 11   # sensible sobre el quinto grado
        return key+12*(deg//7)+s
    def tones(c, base):  # acorde con septima en posicion cerrada alrededor de base
        out = []
        for k in (0, 2, 4, 6):
            m = pitch(c+k, c)
            while m < base-6: m += 12
            while m >= base+6: m -= 12
            out.append(m)
        return sorted(out)
    prev_solo = 7
    for s, (sec, inst, octv, style, power) in enumerate(form):
        ch = CB if sec == 'B' else CA
        for n in range(8):
            t0 = (s*8+n)*4; c = ch[n]; nxt = ch[(n+1) % 8] if n < 7 else 0; tn = tones(c, key+12); fill = n == 7
            root = pitch(c, c); root -= 12*((root-36)//12); fifth = pitch(c+4, c); fifth -= 12*((fifth-36)//12)
            third = pitch(c+2, c); third -= 12*((third-36)//12); goal = pitch(nxt, nxt); goal -= 12*((goal-36)//12)
            # melodia
            if inst and sec in 'AB':
                for at, d, du in (A if sec == 'A' else B)[n]:
                    v = .30*(1+.12*(at == 0)); m = pitch(d, c)+12*octv
                    put(t0+at, inst(m, du*b*.95), v, .5)
                    if power >= 4: put(t0+at, inst(pitch(d-2, c)+12*octv, du*b*.95), v*.45, .5)  # segunda voz
            elif inst:  # solo improvisado: notas del acorde en los tiempos, pasos entre medias
                k = 0.
                while k < 4:
                    if rng.random() < (.45 if n % 4 == 3 else .16): k += .5; continue
                    d = prev_solo+int(rng.integers(-2, 3))
                    if k % 1 == 0: d = min((x for x in range(d-3, d+4) if (x-c) % 7 in (0, 2, 4)), key=lambda x: abs(x-d))
                    d = min(12, max(2, d)); prev_solo = d; du = .5 if rng.random() < .75 else 1
                    put(t0+k, inst(pitch(d, c)+12*octv, du*b*.9), .25+.05*(k % 1 == 0), .5); k += du
            # acompanamiento
            if style == 'swing':
                line = [root, third, fifth, goal+(1 if rng.random() < .5 else -1)] if n % 2 else [root, fifth, third+12, goal-1]
                for q, m in enumerate(line): put(t0+q, bass(m, b*.92), .42, .05)
                hits = [(.5, .35), (2.5, .35)] if n % 2 else [(0, .8), (1.5, .3)] if power < 3 else [(0, .3), (1.5, .3), (3.5, .3)]
                for at, d in hits:
                    for m in tn: put(t0+at, epiano(m, d*b), .085)
                for q in range(4):
                    if power: put(t0+q, brush() if q % 2 else ride(), .11 if q % 2 else .06)
                    if power >= 2 and q % 2: put(t0+q+.5, ride(), .05)
                    if power >= 3: put(t0+q, kick(), .14, 0)
                if fill and power >= 2:
                    for k in range(3): put(t0+2.5+k*.5, snare(), .08+.04*k)
            elif style == 'bossa':
                for at, m in ((0, root), (1.5, fifth), (2, fifth), (3.5, goal)): put(t0+at, bass(m, b*(1.2 if at in (0, 2) else .45)), .42, .05)
                for at in ((0, 1, 2.5, 3.5) if n % 2 else (.5, 1.5, 2.5)):
                    for k, m in enumerate(tn): put(t0+at+k*.012, nylon(m, .5*b), .10, .4)
                for k in range(8):
                    if power: put(t0+k*.5, shaker(), .07 if k % 2 else .035)
                if power >= 2:
                    for at in ((0, 1.5, 3) if n % 2 == 0 else (1, 2)): put(t0+at, rim(), .13, .5)
                    put(t0, kick(), .2, 0); put(t0+2, kick(), .2, 0)
                if power >= 3:
                    for m in tn[1:]: put(t0, pad(m, 4*b), .022, .6)
            elif style == 'fire':
                for k in range(8): put(t0+k*.5, bass(root+(12 if k in (3, 6) else 0), b*.42), .42, .03)
                for at in ((0, 1.5, 3) if n % 2 else (0, .75, 1.5, 2.5)):
                    for m in tn: put(t0+at, organ(m, .3*b), .050)
                for q in range(4):
                    if power >= 2: put(t0+q, kick(), .42, 0)
                    if power >= 2 and q % 2: put(t0+q, snare(), .28)
                    if power: put(t0+q+.5, hat(), .11)
                    if power >= 3: put(t0+q, hat(), .06); put(t0+q+.25, hat(), .04); put(t0+q+.75, hat(), .05)
                if fill:
                    for k, m in enumerate((55, 52, 48, 43)): put(t0+3+k*.25, tom(m), .3)
            elif style == 'half':  # respiro a mitad de velocidad
                put(t0, bass(root, 3*b), .45, .1)
                for k in range(8): put(t0+k*.5, vibes(tn[[0, 1, 2, 3, 2, 1, 2, 3][k]]+12, .4*b), .09, .7)
                for m in tn: put(t0, pad(m, 4*b), .03, .6)
                put(t0, kick(), .35, 0); put(t0+2, snare(), .18, .7)
                if fill:
                    for k in range(8): put(t0+2+k*.25, snare(), .05+.025*k)
            elif style == 'dawn':
                put(t0, bass(root, 3.6*b), .30, .1)
                for k in range(8): put(t0+k*.5, epiano(([root+12]+tn)[[0, 2, 3, 4, 3, 2, 3, 1][k]], .6*b), .13, .5)
                if power >= 2:
                    for m in tn: put(t0, pad(m, 4*b), .035, .6)
                if power >= 3:
                    for k in range(8): put(t0+k*.5, shaker(), .035)
    # reverberacion circular: la cola del final entra por el principio y el bucle no se nota
    n = int(1.3*R); ir = rng.normal(size=n)*np.exp(-np.arange(n)/R*4.2); ir[:int(.012*R)] = 0; ir /= np.sqrt((ir**2).sum())
    out = buf+.55*np.fft.irfft(np.fft.rfft(wet)*np.fft.rfft(ir, L), L)
    f = np.fft.rfftfreq(L, 1/R); out = np.fft.irfft(np.fft.rfft(out)*(f/(f+45)), L)  # el altavoz no da graves profundos
    out = np.tanh(out/np.sqrt((out**2).mean())*.24); out *= .85/np.abs(out).max(); p = (out*32767).astype('<i2').tobytes()
    open(f'romfs/music/{name}.pcm', 'wb').write(p)
    if len(sys.argv) > 1:
        with wave.open(f'{sys.argv[1]}/{name}.wav', 'wb') as w: w.setparams((1, 2, R, 0, 'NONE', '')); w.writeframes(p)
    jump = abs(out[0]-out[-1]); print(f'{name}: {L/R:.1f} s, rms {np.sqrt((out**2).mean()):.3f}, salto del bucle {jump:.3f}')
song('0', 62, MINOR, 112, [('A', vibes, 0, 'swing', 1), ('A', vibes, 0, 'swing', 2), ('B', reed, 0, 'swing', 3), ('S', epiano, 0, 'swing', 2), ('A', reed, 0, 'swing', 3)], .66)
song('1', 57, MINOR, 96, [('A', nylon, 0, 'bossa', 1), ('A', reed, 0, 'bossa', 2), ('B', reed, 0, 'bossa', 3), ('S', vibes, 0, 'bossa', 2)])
song('2', 64, MINOR, 148, [('A', organ, 0, 'fire', 2), ('A', lead, 0, 'fire', 3), ('B', lead, 0, 'fire', 4), ('A', vibes, 0, 'half', 1), ('S', lead, 0, 'fire', 3), ('B', organ, 0, 'fire', 4)])
song('3', 62, MAJOR, 84, [('A', box, 0, 'dawn', 1), ('B', reed, 0, 'dawn', 2), ('A', vibes, 0, 'dawn', 3)])
