"""Musica original de Abuse 3DS -> data/music/*.abm (IMA ADPCM estereo, 22050 Hz, en bucle).
Uso: gcc -O2 -o ima tools/audio/ima.c; python tools/audio/gen_music.py ./ima [tema|todos] [carpeta para .wav]"""
import sys, os, wave, zlib, subprocess, numpy as np
R = 22050; HERE = os.path.dirname(os.path.abspath(__file__)); hz = lambda m: 440*2**((m-69)/12)
SC = dict(menor=[0,2,3,5,7,8,10], frigio=[0,1,3,5,7,8,10], arm=[0,2,3,5,7,8,11], frigdom=[0,1,4,5,7,8,10], locrio=[0,1,3,5,6,8,10], dorico=[0,2,3,5,7,9,10])
T = lambda d: np.arange(int(d*R))/R
def filt(x, lo, hi, o=2):
    n = len(x); m = 2*n; f = np.maximum(np.fft.rfftfreq(m, 1/R), .1); return np.fft.irfft(np.fft.rfft(x, m)/np.sqrt(1+(f/hi)**(2*o))/np.sqrt(1+(lo/f)**(2*o)), m)[:n]
def rel(t, r): return np.clip((t[-1]-t)/r, 0, 1)
def vco(m, t, cut, det=(0,), odd=False, vib=0):
    """Diente de sierra (o cuadrada) sin aliasing, con filtro que se mueve: cut(t) en Hz"""
    y = np.zeros_like(t); c = np.broadcast_to(cut, t.shape); v = vib*np.sin(2*np.pi*5.3*t)*np.minimum(1, t/.3)
    for d in det:
        f = hz(m+d); p = 2*np.pi*f*(t+v/5.3/6)+d*40
        for k in range(1, 40, 2 if odd else 1):
            if f*k > 9500: break
            y += np.sin(k*p)/k/(1+(k*f/c)**4)**.5
    return y/len(det)
# --- instrumentos ---
def bass(m, d, b): t = T(d); return np.tanh(2.2*vco(m, t, 260+b*1500*np.exp(-t*11), (0, .09)))*np.minimum(1, t/.003)*np.exp(-t*2)*rel(t, .02)
def sub(m, d, b): t = T(d); return np.tanh(1.5*vco(m, t, 330+80*np.sin(2*np.pi*.5*t), (0, .06)))*np.minimum(1, t/.05)*rel(t, .15)
def gtr(m, d, b): t = T(d); x = sum(vco(m+i, t, 3500, (-.05, .06)) for i in (0, 7, 12)); return filt(np.tanh(5*x), 110, 2600, 3)*np.minimum(1, t/.004)*np.exp(-t*.8)*rel(t, .03)
def pluck(m, d, b): t = T(d+.25); return vco(m, t, 350+b*3000*np.exp(-t*13), (-.05, .05), True)*np.minimum(1, t/.002)*np.exp(-t*6)*rel(t, .1)
def lead(m, d, b): t = T(d+.12); return np.tanh(1.6*vco(m, t, 900+b*1600*np.minimum(1, t/.08), (-.07, 0, .07), False, .006))*np.minimum(1, t/.012)*np.exp(-t*.6)*rel(t, .12)
def horn(m, d, b): t = T(d+.25); return vco(m, t, 250+1300*b*np.minimum(1, t/.18)*np.exp(-t*.5), (-.04, .04), False, .004)*np.minimum(1, t/.07)*rel(t, .25)
def bell(m, d, b): t = T(d+1.2); f = hz(m); return np.sin(2*np.pi*f*t+1.8*np.exp(-4*t)*np.sin(2*np.pi*f*3.51*t))*np.minimum(1, t/.002)*np.exp(-t*2.8)*rel(t, .4)
def choir(m, d, b):
    t = T(d+.5); y = np.zeros_like(t)
    for q in (-.08, .03, .09):
        f = hz(m+q); p = 2*np.pi*f*(t+.0012*np.sin(2*np.pi*(4.7+q*5)*t))+q*50
        for k in range(1, 24):
            h = f*k
            if h > 5000: break
            y += np.sin(k*p+k*k*.3)/k**.6*(np.exp(-((h-520)/170)**2)+.55*np.exp(-((h-900)/200)**2)+.22*np.exp(-((h-2600)/420)**2)+.05)
    return y*np.minimum(1, t/.35)*rel(t, .5)*.7
def pad(m, d, b): t = T(d+.6); return vco(m, t, 420+500*b*(1+np.sin(2*np.pi*.11*t+m)), (-.1, -.03, .05, .11))*np.minimum(1, t/.6)*rel(t, .6)
# --- percusion ---
class Kit:
    def __init__(s, g): s.g = g; s.c = {}
    def nz(s, d, lo, hi, q): x = filt(s.g.normal(size=int(d*R)), lo, hi); return x/np.abs(x).max()*np.exp(-T(d)*q)
    def __call__(s, k):
        k += str(s.g.integers(2))
        if k not in s.c: s.c[k] = getattr(s, k[:-1])()
        return s.c[k]
    def kick(s): t = T(.28); return np.tanh(2*np.sin(2*np.pi*(47*t+115*(1-np.exp(-t*32))/32))*np.exp(-t*11))+.2*s.nz(.28, 1800, 7000, 140)
    def snare(s): t = T(.24); return .8*s.nz(.24, 700, 8000, 19)+.6*np.sin(2*np.pi*185*t)*np.exp(-t*24)
    def clank(s): t = T(.5); r = s.g.uniform(.96, 1.05); return sum(np.sin(2*np.pi*f*r*t+f)*np.exp(-t*q) for f, q in ((317, 9), (742, 12), (1183, 14), (1966, 18), (3121, 26)))*.3+.4*s.nz(.5, 1200, 7000, 45)
    def hat(s): return s.nz(.05, 6500, 10800, 75)
    def ohat(s): return s.nz(.22, 5500, 10800, 16)
    def tom(s): t = T(.4); return np.sin(2*np.pi*(78*t+60*(1-np.exp(-t*18))/18))*np.exp(-t*8)+.15*s.nz(.4, 300, 3000, 40)
    def steam(s): t = T(.7); return s.nz(.7, 1800, 8500, 5)*np.minimum(1, t/.02)
    def tick(s): t = T(.03); return np.sin(2*np.pi*3100*t)*np.exp(-t*170)
    def crash(s): return s.nz(1.6, 2500, 10500, 2.8)
VOL = dict(bass=.30, sub=.24, gtr=.17, pluck=.15, lead=.17, horn=.24, bell=.12, choir=.052, pad=.10, kick=.50, snare=.26, clank=.20, hat=.07, ohat=.07, tom=.34, steam=.06, tick=.07, crash=.12)
SEND = dict(bass=.03, sub=.05, gtr=.12, pluck=.35, lead=.35, horn=.45, bell=.7, choir=.7, pad=.5, kick=.03, snare=.25, clank=.5, tom=.3, steam=.5, tick=.4, crash=.5)
EQ = lambda f: f/(f+70)*(.34+.66/(1+(260/np.maximum(f, 1))**2))*(1+1.5/(1+(1500/np.maximum(f, 1))**2))
def make(name, s):
    g = np.random.default_rng(zlib.crc32(name.encode())); kit = Kit(g); sc = SC[s['esc']]; key = s['tono']; q = 15/s['bpm']; form = s['forma']
    L = round(len(form)*8*16*q*R); dry = np.zeros((2, L)); wet = np.zeros((2, L)); pump = np.ones(L); cache = {}; sw = s.get('swing', 0)
    deg = lambda d: key+12*(d//7)+sc[d % 7]
    def fit(d, n, bar, ch):  # una nota larga no debe chocar con su acorde
        return d-1 if n >= 6 and (d-ch[bar % len(ch)]) % 7 in (3, 5) else d
    def put(step, x, kind, v=1, pan=0):
        st = step+(sw if int(step) % 2 else 0); i0 = int(st*q*R)+(int(g.integers(-40, 40)) if kind not in ('kick', 'bass') else 0); i = (i0+np.arange(len(x))) % L
        a = (pan+1)*np.pi/4; y = x*v*VOL[kind]
        for c, k in ((0, np.cos(a)*1.414), (1, np.sin(a)*1.414)): dry[c, i] += y*k; wet[c, i] += y*k*SEND.get(kind, .1)
    def note(step, fn, d, n, v=1, pan=0, b=.5):
        k = (fn, d, n, round(b, 1))
        if k not in cache: cache[k] = globals()[fn](deg(d), n*q, b)
        put(step, cache[k], fn, v, pan)
    for si, (sec, layers) in enumerate(form):
        ch = s['ac'+sec]; layers = layers.split(); b0 = si/len(form)
        for bar in range(8):
            t0 = (si*8+bar)*16; c = ch[bar % len(ch)]; last = bar == 7; bri = .35+.4*np.sin(np.pi*(si*8+bar)/(len(form)*8)); low = c if c < 4 else c-7
            for l in layers:
                if l == 'bajo':
                    for k, x in enumerate(s['bajo'][bar % len(s['bajo'])]):
                        if x != '.': note(t0+k, 'bass', low+{'o': 0, '8': 7, '5': 4, 'b': 1, '7': 6, '3': 2}[x]-7*s.get('grave', 1), 1.7, 1 if k % 4 == 0 else .82, 0, bri)
                elif l == 'sub' : note(t0, 'sub', low-7, 15.5, 1)
                elif l == 'guit':
                    for k, x in enumerate(s['guit'][bar % len(s['guit'])]):
                        if x != '.': n = 1; r = s['guit'][bar % len(s['guit'])]; n += len(r[k+1:])-len(r[k+1:].lstrip('-')); x != '-' and [note(t0+k, 'gtr', low+(1 if x == 'b' else 0)-7, n, .9, p) for p in (-.55, .55)]
                elif l == 'pad':
                    for i, d in enumerate((c, c+2, c+4)): note(t0, 'pad', d-(7 if c > 3 else 0), 16, 1, (-.6, .6, 0)[i], bri)
                elif l == 'coro':
                    for i, d in enumerate((c, c+4, c+7+(2 if bar % 2 else 0))): note(t0, 'choir', d-(7 if c > 3 else 0), 16, 1, (0, -.5, .5)[i])
                elif l in ('arp', 'arpb'):
                    pat = s['arp']
                    for k in range(16):
                        x = pat[(k+(16 if bar % 2 else 0)) % len(pat)]
                        if x != '.': note(t0+k, 'pluck', c+(0, 2, 4, 7, 9, 11, 1, 6)[int(x)]+(7 if l == 'arpb' else 0)-(7 if c > 3 else 0), 1, 1 if k % 4 == 0 else .7, .7*np.sin(k*.9+bar), bri+.2*np.sin(bar))
                elif l in ('mel', 'trompa', 'camp', 'mel8'):
                    fn = dict(mel='lead', mel8='lead', trompa='horn', camp='bell')[l]; tune = s['mel'+sec]
                    for k, d, n in tune:
                        if k//16 == bar: note(si*128+k, fn, fit(d, n, bar, ch)+(7 if l in ('mel8', 'camp') else 0), n*.96, 1, .15 if fn == 'lead' else -.2, .55)
                elif l == 'eco':  # la melodia, lejos y retrasada
                    for k, d, n in s['mel'+sec]:
                        if k//16 == bar: note(si*128+k+3, 'bell', fit(d, n, bar, ch)+7, 2, .5, .7 if k % 2 else -.7)
                elif l in s['bat']:
                    for kind, row in s['bat'][l].items():
                        row = row if isinstance(row, (list, tuple)) else [row]; r = row[bar % len(row)]
                        if last and l != 'aire' and kind == 'kick': r = r[:8]+'x.x.x.xx' if si % 2 else r
                        for k, x in enumerate(r):
                            if x == '.': continue
                            v = {'x': 1, 'o': .6, '-': .35}[x]; put(t0+k, kit(kind), kind, v*g.uniform(.92, 1.05), dict(hat=.3, ohat=-.3, clank=.45*(-1)**(k//4), tick=.6*np.sin(k), steam=-.4).get(kind, 0))
                            if kind == 'kick' and v == 1: i = (int((t0+k)*q*R)+np.arange(int(.2*R))) % L; pump[i] = np.minimum(pump[i], .45+.55*np.arange(len(i))/len(i))
                    if last and kind and l != 'aire':
                        for k in range(8, 16, 1 if si % 2 else 2): put(t0+k, kit('tom' if k < 14 else 'snare'), 'tom', .35+.07*(k-8), (k-12)/6)
            if bar == 0 and si and any(l in s['bat'] and l != 'aire' for l in layers): put(t0, kit('crash'), 'crash')
            if last:  # subida hacia la seccion siguiente
                t = T(14*q); x = filt(g.normal(size=len(t)), 500, 7000); put(t0+2, x/np.abs(x).max()*(t/t[-1])**2.5, 'crash', .5, 0)
            if bar in (2, 5) and g.random() < .5: put(t0+int(g.integers(16)), kit('clank'), 'clank', .35, float(g.uniform(-.8, .8)))
    n = int(1.9*R); f = np.fft.rfftfreq(L, 1/R); out = []
    for c in (0, 1):  # reverberacion circular: la cola del final suena al principio y el bucle no se nota
        ir = g.normal(size=n)*np.exp(-np.arange(n)/R*3.3); ir[:int(.018*R)] = 0; ir /= np.sqrt((ir**2).sum())
        w = np.fft.irfft(np.fft.rfft(wet[c])*np.fft.rfft(ir, L)/(1+(f/4200)**2)**.5, L); y = dry[c]*(.55+.45*pump)+.6*w*pump
        out.append(np.fft.irfft(np.fft.rfft(y)*EQ(f), L))  # pensado para los altavoces de la consola
    out = np.array(out); out = np.tanh(out/np.sqrt((out**2).mean())*.2*1.15); out *= .88/np.abs(out).max(); pcm = (out.T*32767).astype('<i2').tobytes()
    abm = subprocess.run([sys.argv[1]], input=pcm, stdout=subprocess.PIPE, check=True).stdout; open(f'{HERE}/../../data/music/{name}.abm', 'wb').write(abm)
    if len(sys.argv) > 3:
        with wave.open(f'{sys.argv[3]}/{name}.wav', 'wb') as w: w.setparams((2, 2, R, 0, 'NONE', '')); w.writeframes(pcm)
    e = [np.sqrt((out[:, i*L//len(form):(i+1)*L//len(form)]**2).mean()) for i in range(len(form))]; S = np.abs(np.fft.rfft(out.mean(0)))**2
    print(f'{name:9s}{L/R:6.1f}s rms {np.sqrt((out**2).mean()):.3f} por seccion', ' '.join(f'{x:.2f}' for x in e), f'| graves<200 {S[f<200].sum()/S.sum():.0%}, agudos>2k {S[f>2000].sum()/S.sum():.0%}, salto {np.abs(out[:,0]-out[:,-1]).max():.3f}')
AIRE = dict(tick='..x...o.....x..-', steam=('................', '........x.......'))
F = 'x...x...x...x...'; N = '................'
def bat(kick, snare='....x.......x...', hat='x.x.x.x.x.x.x.x.', clank='......x.........', ohat=N): return dict(aire=AIRE, suave=dict(kick=kick, hat=hat), fuerte=dict(kick=kick, snare=snare, hat=hat, clank=clank, ohat=ohat), metal=dict(clank=(clank, 'x.....x...x.....'), tom='x..x..x.....x.x.'))
TEMAS = dict(
 intro=dict(tono=50, esc='arm', bpm=84, acA=[0,5,3,4,0,5,1,4], acB=[3,0,5,4,3,0,1,4], bajo=['o.....o...o.....'], arp='0.2.3.2.1.2.3.2.', bat=bat('x.....x...x.....', '........x.......', 'x...x...x...x...', '....x.......x..o'),
  melA=[(0,4,10),(10,3,2),(12,2,4),(16,5,12),(28,4,4),(32,3,8),(40,2,4),(44,1,4),(48,4,14),(64,7,10),(74,6,2),(76,4,4),(80,5,8),(88,7,8),(96,8,8),(104,5,8),(112,6,14)],
  melB=[(0,7,6),(6,8,2),(8,9,8),(16,7,14),(32,5,6),(38,7,2),(40,9,8),(48,8,14),(64,10,8),(72,9,4),(76,8,4),(80,7,14),(96,8,6),(102,7,2),(104,5,8),(112,4,14)],
  forma=[('A','sub pad aire'),('A','sub pad coro trompa aire'),('B','bajo pad trompa coro suave'),('A','bajo arp coro mel fuerte'),('B','bajo guit coro mel fuerte'),('A','sub pad camp aire arp')], guit=['x-------x---x---']),
 acero=dict(tono=50, esc='frigio', bpm=108, acA=[0,0,1,0,0,0,5,1], acB=[5,5,3,3,1,1,0,6], bajo=['o.oo..o.o.oo8.b.','o.oo..o.o.o.7.8.'], arp='0..3..2.0..4..1.', bat=bat('x..x..x.x..x....', '....x.......x..-'),
  melA=[(0,0,3),(3,1,3),(6,0,6),(16,4,3),(19,3,3),(22,1,8),(36,1,2),(38,3,2),(40,4,8),(48,3,3),(51,1,3),(54,0,8),(64,0,3),(67,1,3),(70,4,6),(80,7,3),(83,5,3),(86,4,8),(98,5,4),(102,4,2),(104,3,6),(112,1,12)],
  melB=[(0,9,8),(8,7,4),(12,5,4),(16,7,14),(32,5,8),(40,4,4),(44,3,4),(48,5,14),(64,8,6),(70,7,2),(72,5,8),(80,4,14),(96,7,14),(112,6,12)],
  forma=[('A','bajo aire metal'),('A','bajo suave arp'),('A','bajo fuerte mel'),('B','bajo guit fuerte coro'),('A','sub pad eco metal aire'),('B','bajo fuerte arp trompa'),('A','bajo guit fuerte mel')], guit=['x--x--x-x--x----','x--x--x-x-b-----']),
 tuneles=dict(tono=48, esc='menor', bpm=92, acA=[0,0,3,3,5,5,4,4], acB=[2,2,6,6,3,3,4,4], swing=.18, bajo=['o.....o..o......','o.....o..5..7...'], arp='0...2..3....1...', bat=bat('x.........x.....', '....x.......x...', '..x...x...x...x-', '..........o..x..'),
  melA=[(4,4,6),(10,3,2),(12,2,10),(36,5,6),(42,4,2),(44,3,10),(68,7,6),(74,5,2),(76,4,10),(100,3,4),(104,2,4),(108,1,10)],
  melB=[(0,6,8),(8,8,8),(16,9,12),(32,8,8),(40,6,8),(48,5,12),(64,7,8),(72,9,8),(80,10,12),(96,8,8),(104,6,8),(112,4,14)],
  forma=[('A','sub aire camp'),('A','bajo suave arp'),('B','bajo suave pad trompa'),('A','bajo fuerte arp mel'),('B','sub coro aire eco'),('A','bajo fuerte pad trompa arp')], guit=[N]),
 colmena=dict(tono=47, esc='frigdom', bpm=100, acA=[0,1,0,1,0,1,3,1], acB=[3,3,1,1,5,5,1,0], bajo=['o..o..o...o..b..','o..o..o...b.o...'], arp='0612.216', bat=bat('x..x......x.....', '....x..-.-..x...', 'x..x..x..x..x.x.', 'x..x..x.........'),
  melA=[(0,4,2),(2,5,2),(4,4,2),(6,2,6),(16,1,2),(18,2,2),(20,1,2),(22,0,8),(32,4,2),(34,5,2),(36,7,2),(38,8,6),(48,7,2),(50,5,2),(52,4,10),(64,8,3),(67,7,3),(70,5,6),(80,4,3),(83,2,3),(86,1,6),(96,3,4),(100,2,4),(104,1,4),(108,0,4),(112,1,14)],
  melB=[(0,10,12),(16,9,4),(20,8,4),(24,7,8),(32,8,12),(48,5,14),(64,7,6),(70,8,6),(76,9,4),(80,12,12),(96,8,14),(112,7,14)],
  forma=[('A','sub arp aire'),('A','bajo arp metal'),('A','bajo arp fuerte mel'),('B','sub coro arpb suave'),('A','bajo fuerte trompa arpb'),('B','bajo fuerte coro mel')], guit=[N]),
 turbina=dict(tono=52, esc='menor', bpm=126, acA=[0,0,0,0,5,5,6,6], acB=[3,3,5,5,0,0,6,4], bajo=['o.oo.oo.o.oo.o8.','o.oo.oo.o.oo.7.8'], arp='0.23.2.30.24.2.1', bat=bat(F, '....x.......x...', '..x...x...x...x.', '...x......x..o..', '..x...x...x...x.'),
  melA=[(0,7,6),(6,6,2),(8,4,8),(24,4,4),(28,6,4),(32,7,6),(38,8,2),(40,9,8),(56,8,4),(60,7,4),(64,9,6),(70,8,2),(72,7,8),(80,5,14),(96,6,6),(102,7,2),(104,8,8),(112,6,14)],
  melB=[(0,5,4),(4,7,4),(8,10,8),(16,9,14),(32,7,4),(36,9,4),(40,12,8),(48,11,14),(64,11,8),(72,9,8),(80,7,14),(96,8,8),(104,9,8),(112,8,14)],
  forma=[('A','bajo aire'),('A','bajo suave arp'),('A','bajo fuerte arp mel'),('B','bajo fuerte pad trompa'),('A','sub pad arpb eco'),('A','bajo guit fuerte'),('B','bajo guit fuerte mel arp')], guit=['x-.x-.x-.x-.x-..']),
 sotano=dict(tono=45, esc='locrio', bpm=80, acA=[0,0,1,1,0,0,5,4], acB=[3,3,2,1,3,3,1,1], bajo=['o.........o.....'], arp='0.....4.....6...', bat=bat('x.........o.....', '........x.......', '....-.......-...', '......o........x'),
  melA=[(8,7,8),(24,8,8),(40,11,4),(44,10,4),(48,8,12),(72,7,8),(88,4,8),(104,5,8),(112,4,14)],
  melB=[(0,7,16),(16,9,16),(32,8,16),(48,5,14),(64,10,16),(80,9,16),(96,8,14),(112,5,14)],
  forma=[('A','sub aire camp'),('A','sub pad metal camp'),('B','bajo suave coro'),('A','bajo fuerte trompa'),('B','sub pad coro aire eco')], guit=[N]),
 alarma=dict(tono=50, esc='arm', bpm=138, acA=[0,0,5,5,3,3,4,4], acB=[0,6,5,4,3,2,1,4], bajo=['oo8oo8oo8oo8o8o8','oo8oo8oo5oo5o7o8'], arp='02320232', bat=bat(F, '....x..-....x...', 'xoxoxoxoxoxoxoxo', 'x.......x..x....', '..x...x...x...x.'),
  melA=[(0,7,3),(3,7,3),(6,9,2),(8,8,8),(16,7,3),(19,6,3),(22,7,8),(32,9,3),(35,9,3),(38,11,2),(40,10,8),(48,9,3),(51,8,3),(54,7,8),(64,10,6),(70,9,2),(72,8,8),(80,7,8),(88,5,8),(96,8,6),(102,7,2),(104,6,8),(112,4,6),(118,6,2),(120,8,6)],
  melB=[(0,11,12),(12,9,4),(16,10,12),(28,8,4),(32,9,12),(44,7,4),(48,8,14),(64,7,12),(76,5,4),(80,6,12),(92,4,4),(96,5,8),(104,7,8),(112,6,14)],
  forma=[('A','bajo arp aire'),('A','bajo arp fuerte'),('A','bajo fuerte mel guit'),('B','bajo fuerte coro trompa'),('A','sub pad eco suave'),('B','bajo arp fuerte coro'),('A','bajo guit fuerte mel arpb'),('B','bajo guit fuerte mel')], guit=['x.xx.xx.x.xx.xx.']),
 oxido=dict(tono=45, esc='frigio', bpm=96, acA=[0,0,0,1,0,0,3,1], acB=[5,5,6,6,3,3,1,1], bajo=['o..o....o..o..b.','o..o....o.b.o...'], arp='0..2..4.0..2..6.', bat=bat('x..x....x.x.....', '....x.......x...', 'x...x...x...x...', '..x.......x....x'),
  melA=[(0,7,12),(12,8,4),(16,7,8),(24,4,8),(32,5,12),(44,4,4),(48,3,4),(52,1,10),(64,7,12),(76,9,4),(80,8,8),(88,7,8),(96,5,8),(104,3,8),(112,1,14)],
  melB=[(0,9,8),(8,11,8),(16,12,14),(32,10,8),(40,8,8),(48,6,14),(64,7,8),(72,9,8),(80,10,14),(96,8,14),(112,5,14)],
  forma=[('A','guit metal'),('A','bajo guit fuerte'),('A','bajo guit fuerte trompa'),('B','sub coro suave arp'),('A','sub pad aire camp'),('B','bajo guit fuerte mel coro')], guit=['x--x----x--x--b-','x--x----x-b-x---']),
 reactor=dict(tono=53, esc='dorico', bpm=118, acA=[0,0,3,3,0,0,6,6], acB=[5,5,2,2,3,3,4,4], grave=2, bajo=['o...o.o...o.o.8.'], arp='0123454321234321', bat=bat('x...x...x...x.x.', '....x.......x...', '..x...x...x..xx.', '.......x......x.', '......x.......x.'),
  melA=[(0,4,12),(12,5,4),(16,6,14),(32,7,12),(44,6,4),(48,5,14),(64,8,8),(72,7,4),(76,6,4),(80,7,14),(96,6,8),(104,5,4),(108,4,4),(112,3,14)],
  melB=[(0,9,8),(8,8,4),(12,7,4),(16,9,14),(32,11,8),(40,9,8),(48,8,14),(64,7,8),(72,8,4),(76,9,4),(80,10,14),(96,8,14),(112,6,14)],
  forma=[('A','arp aire sub'),('A','arp bajo suave'),('B','arp bajo fuerte pad'),('A','arp bajo fuerte trompa'),('B','sub coro arpb eco'),('A','arp bajo fuerte mel'),('B','arpb bajo fuerte mel coro')], guit=[N]),
 vacio=dict(tono=50, esc='menor', bpm=72, acA=[0,5,2,6,0,5,3,4], acB=[3,6,2,5,3,0,1,4], bajo=['o...............'], arp='0..2..3..2..4...', bat=bat('x.........x.....', '........o.......', '....-.......-...', '..............o.'),
  melA=[(0,9,8),(8,8,4),(12,7,4),(16,9,12),(32,8,8),(40,6,4),(44,4,4),(48,6,14),(64,7,8),(72,8,4),(76,9,4),(80,11,12),(96,10,8),(104,8,8),(112,8,14)],
  melB=[(0,7,12),(12,8,4),(16,10,12),(32,9,12),(44,8,4),(48,7,14),(64,5,8),(72,7,8),(80,9,14),(96,8,8),(104,5,8),(112,6,14)],
  forma=[('A','pad sub aire'),('A','pad sub camp arp'),('B','coro sub trompa arp'),('A','pad sub suave mel'),('B','coro pad camp aire')], guit=[N]),
 caza=dict(tono=48, esc='menor', bpm=132, acA=[0,0,6,6,5,5,4,4], acB=[3,3,0,0,5,5,1,4], bajo=['o.o8o.o8o.o8o.78','o.o8o.o8o.o5o.78'], arp='0.3.2.3.0.4.2.1.', bat=bat('x.....x.x.x.....', '....x.......x..-', 'x.xxx.xxx.xxx.xx', '........x.......', '......x.........'),
  melA=[(0,4,3),(3,7,3),(6,8,2),(8,9,6),(14,8,2),(16,7,12),(32,3,3),(35,6,3),(38,7,2),(40,8,6),(46,7,2),(48,6,12),(64,5,3),(67,7,3),(70,9,2),(72,10,6),(78,9,2),(80,7,12),(96,8,6),(102,7,2),(104,6,6),(110,5,2),(112,4,14)],
  melB=[(0,10,8),(8,9,4),(12,8,4),(16,9,8),(24,7,8),(32,8,4),(36,7,4),(40,4,8),(48,7,14),(64,9,8),(72,8,4),(76,7,4),(80,9,8),(88,12,8),(96,11,14),(112,8,14)],
  forma=[('A','bajo metal'),('A','bajo fuerte arp'),('A','bajo fuerte trompa'),('B','bajo guit fuerte mel'),('A','sub coro arpb aire'),('A','bajo suave eco arp'),('B','bajo fuerte coro trompa'),('A','bajo guit fuerte mel')], guit=['x-..x-..x-..x-x-']),
 victoria=dict(tono=50, esc='dorico', bpm=100, acA=[0,3,6,2,0,3,4,4], acB=[2,6,3,0,2,6,3,4], bajo=['o...o...o.5.8...'], arp='0.2.3.4.3.2.3.2.', bat=bat('x.....x.x.......', '....x.......x...', 'x.x.x.x.x.x.x.x.', '................'),
  melA=[(0,4,6),(6,5,2),(8,7,8),(16,8,6),(22,7,2),(24,5,8),(32,6,6),(38,8,2),(40,10,8),(48,9,14),(64,11,8),(72,9,4),(76,8,4),(80,7,8),(88,9,8),(96,8,14),(112,8,14)],
  melB=[(0,9,8),(8,11,8),(16,10,14),(32,8,8),(40,10,8),(48,9,14),(64,9,4),(68,10,4),(72,11,8),(80,13,14),(96,12,8),(104,10,8),(112,11,14)],
  forma=[('A','pad sub trompa'),('B','pad bajo arp trompa suave'),('A','bajo arp fuerte mel coro'),('B','bajo fuerte mel coro arpb'),('A','pad camp sub')], guit=[N]))
if __name__ == '__main__':
    want = sys.argv[2] if len(sys.argv) > 2 else 'todos'
    if want == 'lista': print('\n'.join(TEMAS))
    else: [make(n, TEMAS[n]) for n in TEMAS if want in ('todos', n)]
