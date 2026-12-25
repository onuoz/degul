# 구운 그림과 그물을 게임이 읽을 파일로 묶는다 → ../assets
import json, base64, os, sys
import numpy as np, cv2
from PIL import Image
from scipy.spatial import cKDTree
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets',''); os.makedirs(OUT, exist_ok=True)
rd=lambda fn: np.asarray(Image.open(fn).convert('RGB'))
def save(a, name, q, small=None):
    im=Image.fromarray(a)
    if name.endswith('.webp'): im.save(OUT+name, quality=q, method=6)
    else: im.save(OUT+name, quality=q, subsampling=0, optimize=True, progressive=True)
    return os.path.getsize(OUT+name)
def half(a, s, srgb=False): return cv2.resize(a, (s, s), interpolation=cv2.INTER_AREA)
def halfN(a, s):
    n=a.astype(np.float32)/127.5-1; n=cv2.resize(n,(s,s),interpolation=cv2.INTER_AREA); n/=np.linalg.norm(n,axis=2,keepdims=True)+1e-6; return np.clip((n*.5+.5)*255+.5,0,255).astype(np.uint8)
sizes={}
pages=len({e['pg'] for e in json.load(open('out/meta.json'))})
for p in range(pages):
    c=rd(f'out/page{p}-color.ppm'); n=rd(f'out/page{p}-normal.ppm'); o=rd(f'out/page{p}-orm.ppm'); g=rd(f'out/page{p}-glow.ppm')
    if p==pages-1: c,n,o,g=half(c,1024),halfN(n,1024),half(o,1024),half(g,1024)      # 중간과 멀리 볼 그물은 작게만 보여서 절반 크기면 된다
    sizes[f'c{p}.webp']=save(c,f'c{p}.webp',80); sizes[f'n{p}.jpg']=save(n,f'n{p}.jpg',70); sizes[f'o{p}.jpg']=save(half(o,1024),f'o{p}.jpg',74); sizes[f'g{p}.jpg']=save(half(g,1024),f'g{p}.jpg',80)
    k=768 if p==pages-1 else 1024; sizes[f'c{p}-s.webp']=save(half(c,k),f'c{p}-s.webp',80); sizes[f'n{p}-s.jpg']=save(halfN(n,k),f'n{p}-s.jpg',74); sizes[f'o{p}-s.jpg']=save(half(o,512),f'o{p}-s.jpg',74); sizes[f'g{p}-s.jpg']=save(half(g,512),f'g{p}-s.jpg',80)
# ----- 이어 붙여도 티가 안 나는 바닥 무늬 -----
def noise(n, beta, seed, lo=0, hi=1e9):
    r=np.random.default_rng(seed); f=np.fft.fft2(r.standard_normal((n,n))); k=np.hypot(*np.meshgrid(np.fft.fftfreq(n)*n,np.fft.fftfreq(n)*n)); k[0,0]=1; a=k**(-beta/2); a[(k<lo)|(k>hi)]=0; a[0,0]=0; h=np.fft.ifft2(f*a).real; return h/h.std()
def nrm(h, s): gx=(np.roll(h,-1,1)-np.roll(h,1,1))*s; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*s; l=np.sqrt(gx*gx+gy*gy+1); return -gx/l, -gy/l
def u8(a): return np.clip((a*.5+.5)*255+.5,0,255).astype(np.uint8)
N=512; h=noise(N,3.2,1,2,60)*1.6+noise(N,2.0,2,20,250)*.16; dim=noise(N,3.0,9,6,40); h-=np.clip(dim-1.1,0,2)*1.2
nx,ny=nrm(h,.62); v=noise(N,3.4,3,1,30); save(np.dstack([u8(nx),u8(ny),np.clip(128+v*46,0,255).astype(np.uint8)]),'snow.jpg',84)
N=1024; r=np.random.default_rng(5); Y,X=np.mgrid[0:N,0:N]/N; wx=noise(N,3.4,11,2,40)*.012; wy=noise(N,3.4,12,2,40)*.012; P=np.stack([(X+wx)%1,(Y+wy)%1],-1).reshape(-1,2)
def cells(k): t=cKDTree(r.random((k,2)),boxsize=1); d,_=t.query(P,k=2,workers=-1); return ((d[:,1]-d[:,0]).reshape(N,N))*np.sqrt(k)
a=cells(26); b=cells(150); w1=np.exp(-(a/.035)**2); w2=np.exp(-(b/.05)**2)*np.clip(noise(N,3,13,1,12)*.5+.15,0,1); halo=np.exp(-(a/.20)**2)*np.clip(.5+noise(N,2.6,14,3,80)*.45,0,1)
scr=np.clip(noise(N,1.2,15,40,300)*.10,0,.3); m=np.clip(w1*.95+w2*.6+halo*.36+scr,0,1); h=noise(N,3.2,16,1,30)*2.0-w1*3.0-w2*1.2+noise(N,2,17,30,300)*.10; nx,ny=nrm(h,.30)
save(np.dstack([u8(nx),u8(ny),(m*255).astype(np.uint8)]),'ice.jpg',84)
# ----- 그물 -----
meta=json.load(open('out/meta.json')); raw=open('out/mesh.bin','rb').read()
rows=[[e['n'],e['v'],e['l'],e['pg'],e['lo'],e['hi'],e['vo'],e['vc'],e['io'],e['ic']] for e in meta]
js='// 조각한 모형의 그물 (sculpt 도구가 만든 파일). 한 줄에 [이름, 변형, 단계(0 가까이, 1 중간, 2 멀리), 그림 장, 상자 아래, 상자 위, 꼭짓점 자리, 꼭짓점 수, 면 자리, 면 수]. 꼭짓점은 상자 안 자리를 0..65535 로 적은 x, y, z, u, v\nwindow.DD_MESH = {\n  list: [\n'+',\n'.join('    '+json.dumps(x,separators=(',',':')) for x in rows)+'\n  ],\n  deco: '+open('out/deco.json').read().strip()+',\n  data: "'+base64.b64encode(raw).decode()+'"\n};\n'
open(OUT+'mesh.js','w').write(js); sizes['mesh.js']=len(js)
sizes['snow.jpg']=os.path.getsize(OUT+'snow.jpg'); sizes['ice.jpg']=os.path.getsize(OUT+'ice.jpg')
big=sum(v for k,v in sizes.items() if '-s.' not in k); sm=sum(v for k,v in sizes.items() if '-s.' in k)+sizes['mesh.js']+sizes['snow.jpg']+sizes['ice.jpg']
print({k:round(v/1024) for k,v in sizes.items()}); print('full %.2f MB, small %.2f MB'%(big/1e6,sm/1e6))
