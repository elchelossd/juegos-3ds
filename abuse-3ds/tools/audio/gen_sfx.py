"""Efectos de Abuse 3DS -> data/sfx/*.wav (mono, 16 bits, 22050 Hz).
Los organicos parten de Freedoom (tools/audio/freedoom, licencia BSD); el resto es sintesis.
Uso: python tools/audio/gen_sfx.py   (necesita numpy)"""
import os, wave, zlib, numpy as np
R = 22050; HERE = os.path.dirname(os.path.abspath(__file__)); OUT = HERE+'/../../data/sfx/'
rng = np.random.default_rng(5); made = {}
def T(d): return np.arange(int(d*R))/R
def filt(x, lo=0, hi=20000, order=2):
    n = len(x); m = 2*n; f = np.maximum(np.fft.rfftfreq(m, 1/R), .1)
    g = 1/np.sqrt(1+(f/hi)**(2*order))
    if lo: g = g/np.sqrt(1+(lo/f)**(2*order))
    return np.fft.irfft(np.fft.rfft(x, m)*g, m)[:n]
def noise(d, lo=0, hi=20000): x = filt(rng.normal(size=int(d*R)), lo, hi); return x/np.abs(x).max()
def ph(f, t): return 2*np.pi*np.cumsum(np.broadcast_to(f, t.shape))/R
def sine(f, t): return np.sin(ph(f, t))
def saw(f, t):
    f = np.broadcast_to(f, t.shape); p = ph(f, t); return sum(np.sin(k*p)/k*(f*k < 10000) for k in range(1, 24))*.6
def E(t, a, q): return np.minimum(1, t/a)*np.exp(-t*q)
def fd(name, rate=1, lo=0, hi=20000, start=0, dur=None, q=0):
    """Muestra de Freedoom: rate>1 mas aguda y corta; q: caida extra"""
    with wave.open(f'{HERE}/freedoom/{name}.wav') as w:
        assert w.getsampwidth() in (1, 2) and w.getnchannels() == 1
        r = w.getframerate(); b = w.readframes(w.getnframes())
        x = np.frombuffer(b, '<i2')/32768 if w.getsampwidth() == 2 else np.frombuffer(b, np.uint8)/128-1
    x = x-x.mean(); step = rate*r/R; x = np.interp(np.arange(0, len(x)-1, step), np.arange(len(x)), x)
    x = x[int(start*R):]; x = x[:int(dur*R)] if dur else x
    x = filt(x, lo, hi)*np.exp(-np.arange(len(x))/R*q); return x/np.abs(x).max()
def at(*parts):
    """Suma de (segundo, onda, volumen)"""
    n = max(int(s*R)+len(x) for s, x, v in parts); y = np.zeros(n)
    for s, x, v in parts: i = int(s*R); y[i:i+len(x)] += x*v
    return y
def room(x, tail=.4, wet=.3, hi=5000):
    n = int(tail*R); ir = rng.normal(size=n)*np.exp(-np.arange(n)/R*6/tail); ir = filt(ir, 150, hi); ir /= np.sqrt((ir**2).sum())
    m = len(x)+n; w = np.fft.irfft(np.fft.rfft(x, m)*np.fft.rfft(ir, m), m); y = np.zeros(m); y[:len(x)] = x; return y+wet*w
def boom(d, f0=95, f1=32, q=6): t = T(d); return sine(f1+(f0-f1)*np.exp(-t*12), t)*E(t, .002, q)
def ring(d, fs, q, seed=0):
    t = T(d); r = np.random.default_rng(seed); return sum(np.sin(2*np.pi*f*t+r.uniform(0, 6))*np.exp(-t*q*(1+i*.35))/(1+i*.3) for i, f in enumerate(fs))
def drive(x, g): return np.tanh(x/np.abs(x).max()*g)
def save(name, x, rms=.17, peak=.92, end=.02):
    """Volumen por energia de los 200 ms mas fuertes, para que todos convivan"""
    x = filt(x-x.mean(), 60); n = min(len(x), int(.2*R)); p = np.convolve(x*x, np.ones(n)/n, 'valid').max()
    x = x*rms/np.sqrt(p); a = np.abs(x); x = np.where(a > peak*.6, np.sign(x)*(peak*.6+peak*.4*np.tanh((a-peak*.6)/(peak*.4))), x)
    live = np.nonzero(np.abs(x) > .0015)[0]; x = x[:live[-1]+1]; k = min(len(x)//4, int(end*R)); x[-k:] *= np.linspace(1, 0, k); x[:22] *= np.linspace(0, 1, 22)
    with wave.open(OUT+name+'.wav', 'wb') as w: w.setparams((1, 2, R, 0, 'NONE', '')); w.writeframes((x*32767).astype('<i2').tobytes())
    made[name] = len(x)/R, np.sqrt((x**2).mean()), np.abs(x).max()
os.makedirs(OUT, exist_ok=True)

# --- armas ---
t = T(.24)  # el arma basica: seca y corta, suena cientos de veces
save('zap2', at((0, drive(saw(180+1500*np.exp(-t*26), t), 2)*E(t, .001, 20), .5), (0, noise(.12, 900, 7000)*E(T(.12), .001, 42), .6), (0, boom(.2, 190, 60, 22), .8), (0, fd('dspistol', 1.25, 200, 8000, dur=.22, q=9), .55)), .15)
save('ammo02', at((0, fd('dspistol', .9, 80, 7000, dur=.3, q=7), 1), (0, boom(.16, 150, 55, 24), .5)), .15)
t = T(.42); save('plasma03', room(at((0, drive(saw(320+900*np.exp(-t*9), t)*(1+.6*sine(47, t)), 1.6)*E(t, .004, 9), .6), (0, noise(.3, 1500, 6000)*E(T(.3), .01, 14), .3)), .25, .25), .15)
t = T(.16); save('plasma02', at((0, drive(saw(110+30*sine(60, t), t)+.5*noise(.16, 1500, 6000), 1.8)*np.sin(np.pi*t/.16)**.6, .7)), .12)
save('rocket02', at((0, fd('dsrlaunc', 1, 60, 8000, dur=1.1, q=1.6), 1), (0, boom(.4, 110, 40, 9), .5)), .17)
t = T(.26); save('throw01', filt(noise(.26, 500, 3500)*np.sin(np.pi*t/.26)**2, 300, 3000), .10)
save('grenad01', room(at((0, fd('dsbarexp', .85, 40, 7000, q=1), 1), (0, boom(.8, 105, 34, 5), .9), (0, noise(.05, 1000)*E(T(.05), .001, 70), .5)), .5, .25), .21)
save('firebmb1', at((0, fd('dsfirxpl', .9, 50, 7000), .9), (.02, fd('dsflame', 1, 100, 6000), .5), (0, boom(.5, 90, 38, 8), .5)), .18)
save('poof06', room(at((0, fd('dsrxplod', .7, 30, 6000, dur=4, q=.5), 1), (0, boom(2.4, 80, 26, 1.7), 1), (.18, fd('dsbarexp', .55, 30, 4000), .7)), 1.2, .4), .24)
save('poof05', room(at((0, fd('dsslop', 1.15, 80, 7000, dur=.8), 1), (0, boom(.25, 120, 45, 14), .7), (.03, fd('dsbarexp', 1.6, 200, 6000, dur=.5, q=4), .4)), .3, .2), .16)
for n, s, b in (('mghit01', 1, 1), ('mghit02', 2, .82)):
    save(n, at((0, ring(.18, [b*f for f in (2310, 3470, 5190, 6830)], 32, s), .5), (0, noise(.07, 1500)*E(T(.07), .001, 60), .7)), .07)
t = T(.5); save('lasrmis2', at((0, ring(.45, (1240, 1985, 3110, 4870), 11, 3), .5), (0, sine(2600*np.exp(-t*3.2)+300, t)*E(t, .002, 9), .5), (0, noise(.04, 2000)*E(T(.04), .001, 90), .4)), .11)
save('ball01', at((0, ring(.4, (210, 565, 1100, 1810, 2700), 11, 4), .8), (0, boom(.12, 160, 70, 26), .8)), .14)

# --- jugador ---
for n, x in (('plpain01', fd('dsplpain', 1, 90, 8000)), ('plpain02', fd('dsouch', 1, 90, 8000)), ('plpain04', fd('dsoof', .94, 90, 8000)), ('plpain10', fd('dsplpain', 1.14, 90, 8000, dur=.6)),
             ('pldeth02', fd('dspldeth', 1, 90, 8000)), ('pldeth04', fd('dspdiehi', .95, 90, 8000)), ('pldeth05', fd('dspldeth', .86, 90, 8000)), ('pldeth07', fd('dspdiehi', 1.1, 90, 8000))):
    save(n, room(x, .25, .12), .16)
t = T(.9); f = 70+90*np.minimum(1, t/.25)
save('fly03', at((0, noise(.9, 250, 2600)*np.minimum(1, t/.08)*np.minimum(1, (.9-t)/.4), .7), (0, drive(saw(f, t), 1.2)*np.minimum(1, t/.05)*np.minimum(1, (.9-t)/.4), .25)), .12)
t = T(.5); save('speed02', at((0, sine(220+520*(t/.5)**2, t)*np.sin(np.pi*t/.5), .4), (0, noise(.5, 700, 4500)*(t/.5)**2*np.minimum(1, (.5-t)/.08), .5)), .11)
def bell(notes, gap, q=5, d=.7, mod=2.0):
    p = []
    for i, m in enumerate(notes):
        f = 440*2**((m-69)/12); t = T(d); p.append((i*gap, np.sin(2*np.pi*f*t+1.6*np.exp(-9*t)*np.sin(2*np.pi*f*mod*t))*E(t, .003, q), 1))
    return at(*p)
save('health01', room(bell((62, 69, 74, 81), .06, 7), .5, .35), .12)
save('save05', room(at((0, bell((57, 64, 69, 76, 81), .09, 3.5, 1.1), 1), (0, sine(110, T(1.2))*np.sin(np.pi*T(1.2)/1.2), .5)), .8, .45), .13)
t = T(2.2); save('endlvl02', room(at(*[(i*.13, drive(saw(440*2**((m-69)/12)*(1+d), T(2)), .8)*E(T(2), .02, 1.7), .3) for i, m in enumerate((38, 50, 57, 62, 66, 69)) for d in (-.003, .003)]), 1.2, .5), .16)
save('ammo01', at((0, fd('dssgcock', 1.25, 200, 8000), 1), (.05, bell((79,), .1, 16, .25), .25)), .12)

# --- maquinas ---
save('switch01', at((0, fd('dsswtchn', 1.1, 100, 8000, dur=.5, q=3), 1), (0, noise(.03, 1200)*E(T(.03), .0005, 140), .6)), .14)
save('doorup01', fd('dsdoropn', 1.5, 60, 6500, dur=.95), .13); save('doorup02', fd('dsdorcls', 1.5, 60, 6500, dur=1), .13)
save('swish01', fd('dsbdopn', 1.25, 120, 7500, dur=.55), .11)
save('eleacc01', fd('dspstart', 1.1, 50, 5500), .12); save('eledec01', fd('dspstop', 1.1, 50, 5500), .12)
save('timerfst', at((0, ring(.09, (1850, 3700), 55, 6), .7), (0, noise(.01, 2000)*.5, .5)), .09)
t = T(.42); save('spring03', at((0, sine(170+260*np.exp(-t*4)+60*sine(24, t)*np.exp(-t*5), t)*E(t, .002, 7), .8), (0, ring(.2, (820, 1530, 2440), 20, 8), .3)), .14)
t = T(.8); save('force01', drive(saw(60, t)+.7*saw(90.5, t)+.6*sine(1210+240*sine(31, t), t), 1.4)*np.sin(np.pi*t/.8), .09)
t = T(.7); save('robot02', filt(saw(92+9*sine(6, t), t)*(.55+.45*sine(23, t))+.5*sine(610+70*sine(11, t), t), 80, 2600)*np.sin(np.pi*t/.7)**.7, .09)
save('cleaner', at((0, fd('dssawidl', 1, 70, 5000), 1), (0, saw(73, T(.9))*np.sin(np.pi*T(.9)/.9), .3)), .12)
save('blkfoot4', room(at((0, fd('dsbspwlk', .75, 40, 5000), .7), (0, boom(.35, 100, 36, 11), 1), (.01, ring(.3, (190, 433, 910), 14, 9), .25)), .35, .3), .19)
t = T(.5); save('elect02', at((0, noise(.5, 1500, 9000)*(rng.random(int(.5*R)//110+1).repeat(110)[:len(t)] > .45)*np.exp(-t*4), .8), (0, drive(saw(100, t), 3)*E(t, .002, 6), .35)), .14)
t = T(.9); save('lava01', at((0, fd('dsflamst', .7, 60, 3000), .8), (0, noise(.9, 60, 500)*np.sin(np.pi*t/.9), .9)), .13)
save('telept01', room(at((0, fd('dstelept', 1, 100, 8000), 1), (0, sine(200+1500*(T(.6)/.6)**2, T(.6))*np.sin(np.pi*T(.6)/.6), .25)), .6, .35), .15)
t = T(.6); save('fadeon01', at((0, sine(120*(1+.01*sine(3, t)), t)*np.minimum(1, t/.3)*np.minimum(1, (.6-t)/.2), .6), (.02, noise(.03, 3000), .25), (.17, noise(.02, 3000), .2)), .07)
p = [(s, filt(noise(.25, 150, 1800+900*rng.random())*E(T(.25), .002, 18+14*rng.random()), 80), .4+.6*rng.random()) for s in np.sort(rng.random(14)**1.4*.7)]
save('crmble01', at((0, boom(.4, 80, 40, 9), .8), (0, fd('dsrxplod', 1.3, 60, 2500, start=.3, dur=.9, q=2), .5), *p), .15)
t = T(.4); save('zap3', room(sine(1900*np.exp(-t*7)+90, t)*E(t, .004, 5)+.5*noise(.4, 800, 6000)*E(t, .01, 9), .5, .4), .15)

# --- alienigenas ---
save('adie05', at((0, fd('dsbgdth1', 1.15, 90, 8000), 1), (0, fd('dsslop', 1.5, 200, 7000, dur=.5), .4)), .15)
save('adie02', at((0, fd('dssgtdth', .9, 70, 8000), 1), (.05, fd('dsslop', 1, 100, 6000), .4)), .16)
save('adie03', at((0, fd('dsbgdth2', .85, 70, 8000), 1), (.03, fd('dsskedth', 1.1, 100, 7000, dur=1.1, q=1.5), .4)), .16)
save('ahit01', fd('dspopain', 1.2, 120, 8000), .13)
save('alien01', room(at((0, fd('dsbgsit1', 1.1, 120, 8000), 1), (0, fd('dsskesit', 1.4, 300, 8000, dur=.8, q=2), .35)), .5, .3), .15)
save('aslash01', at((0, fd('dsclaw', 1.1, 150, 8000), 1), (0, noise(.15, 1500, 7000)*np.sin(np.pi*T(.15)/.15)**2, .4)), .13)
save('aland01', at((0, boom(.16, 130, 50, 22), 1), (0, fd('dsbspwlk', 1.4, 150, 5000, dur=.25), .5)), .10)
for n, s, r in (('scream02', 'dsvilsit', .85), ('scream03', 'dsbrssit', .8), ('scream08', 'dskntsit', .75)): save(n, room(fd(s, r, 80, 3800, dur=2.2, q=.7), 1.4, .9, 3000), .11)
save('amb16', room(at((0, fd('dsbgsit2', .7, 60, 6000), 1), (0, noise(.8, 300, 2500)*(T(.8)/.8)**2, .3)), .7, .4), .15)
save('amb07', room(fd('dsdmact', .8, 60, 5000, dur=1.5), .9, .5), .13); save('amb10', room(fd('dsvilact', .7, 60, 4500), .9, .6), .12)

# --- ambiente ---
def hum(d, fs, lo, hi, trem): t = T(d); return filt(sum(saw(f*(1+.002*sine(.7, t)), t) for f in fs), lo, hi)*(1-.3+.3*sine(trem, t))*np.sin(np.pi*t/d)**.5
save('ambtech1', at((0, hum(1.8, (55, 82.6), 50, 700, 4), .6), *[(.3+i*.11, ring(.06, (f,), 50, i), .12) for i, f in enumerate((1760, 1320, 1980, 1320, 1760))]), .06)
save('ambtech2', room(at((0, ring(1.2, (118, 251, 463, 890), 3.5, 11), .7), (.02, noise(.4, 200, 1500)*E(T(.4), .01, 9), .3), (.6, hum(.9, (49,), 50, 500, 8), .3)), .9, .5), .08)
save('ambtech3', room(at((0, noise(1.4, 900, 4500)*np.minimum(1, T(1.4)/.05)*np.exp(-T(1.4)*2.6), .5), (.0, ring(.15, (340, 720), 25, 12), .5)), .6, .3), .07)
def wind(d, f0, depth, seed):
    t = T(d); r = np.random.default_rng(seed); x = np.zeros_like(t)
    for k in range(4):
        c = f0*(1+.6*k); x += filt(r.normal(size=len(t)), c*.8, c*1.2, 3)*(1+depth*np.sin(2*np.pi*(.4+.23*k)*t+r.uniform(0, 6)))/(1+k)
    return x*np.sin(np.pi*t/d)**1.2
save('ambcave1', wind(1.6, 170, .6, 1), .055)
save('ambcave2', room(at(*[(s, sine(f*(1+.35*np.exp(-T(.12)*40)), T(.12))*E(T(.12), .002, 32), v) for s, f, v in ((.05, 980, 1), (.55, 1310, .6), (.93, 870, .8))]), 1.3, .8), .07)
save('ambcave3', room(wind(2.2, 260, .8, 2), 1, .5), .06)
save('ambcave4', room(at((0, boom(.8, 60, 33, 4), 1), (.1, filt(noise(1, 60, 400)*np.exp(-T(1)*3), 40), .6)), 1.3, .7), .09)
save('ambfrst2', at(*[(s, sine(3300+400*sine(38, T(.25)), T(.25))*np.sin(np.pi*T(.25)/.25)**2*(.5+.5*sine(38, T(.25))), v) for s, v in ((0, 1), (.32, .8), (.64, .9), (1.3, .5))]), .035)
save('amb11', room(fd('dsspisit', .6, 50, 2200, dur=2.2), 1.2, .8, 2500), .09); save('amb13', room(ring(1.8, (87, 131, 196, 277), 1.6, 14)+.3*wind(1.8, 400, .5, 5), 1.2, .8), .09)

# --- menus ---
save('button02', at((0, ring(.07, (1100, 2200), 60, 15), .6), (0, noise(.015, 1500)*E(T(.015), .0005, 200), .6)), .10)
save('delobj01', fd('dstink', .8, 100, 8000), .10); save('link01', bell((76, 81), .05, 20, .2), .09)
t = T(3)
save('logo09', room(at((0, boom(1.8, 110, 31, 2.2), 1), (0, fd('dsbarexp', .6, 40, 5000), .6), (.02, ring(2.6, (147, 311, 587, 883, 1319), 1.5, 16), .35), (0, filt(saw(36.7, t)+saw(55.1, t), 40, 900)*E(t, .05, 1), .5)), 1.6, .6), .2)

import re  # nada de lo que pide el juego puede faltar: sin el archivo, se cierra
need = set(re.findall(r'"([a-z0-9]+)\.wav"', open(HERE+'/../../data/lisp/sfx.lsp').read()))
print(len(made), 'efectos,', round(sum(os.path.getsize(OUT+f) for f in os.listdir(OUT))/1e6, 2), 'MB; faltan:', need-set(made) or 'ninguno', '; de mas:', set(made)-need)
for n, (d, r, p) in sorted(made.items()): print(f'{n:9s} {d:5.2f}s rms {r:.3f} pico {p:.2f}')
