import json,struct,sys,os,math
from array import array
import zlib
def png(path,w,h,px):
    raw=b''.join(b'\0'+bytes(px[y*w:(y+1)*w]) for y in range(h))
    c=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,h,8,0,0,0,0))+c(b'IDAT',zlib.compress(raw))+c(b'IEND',b''))
def load(p):
    d=open(p,'rb').read()
    n=struct.unpack_from('<I',d,12)[0]; j=json.loads(d[20:20+n]); bin0=20+n+8
    T=[]; V=[]
    for m in j['meshes']:
        for pr in m['primitives']:
            def acc(i):
                a=j['accessors'][i]; bv=j['bufferViews'][a['bufferView']]
                off=bin0+bv.get('byteOffset',0)+a.get('byteOffset',0)
                code={5126:'f',5125:'I',5123:'H',5121:'B'}[a['componentType']]
                k={'SCALAR':1,'VEC3':3}[a['type']]
                size=array(code).itemsize*k; stride=bv.get('byteStride',size)
                if stride==size: r=array(code); r.frombytes(d[off:off+size*a['count']]); return r
                r=array(code)
                for q in range(a['count']): r.frombytes(d[off+q*stride:off+q*stride+size])
                return r
            base=len(V)//3; V.extend(acc(pr['attributes']['POSITION']))
            T.extend(base+i for i in acc(pr['indices'])) if 'indices' in pr else T.extend(range(base,len(V)//3))
    return V,T,sorted(j['meshes'][0]['primitives'][0]['attributes'])
def render(V,T,yaw,S=420):
    c,s=math.cos(yaw),math.sin(yaw)
    X=[c*V[i]+s*V[i+2] for i in range(0,len(V),3)]; Z=[-s*V[i]+c*V[i+2] for i in range(0,len(V),3)]; Y=V[1::3]
    x0,x1,y0,y1=min(X),max(X),min(Y),max(Y); k=(S-12)/max(x1-x0,y1-y0)
    X=[(x-(x0+x1)/2)*k+S/2 for x in X]; Y=[S/2-(y-(y0+y1)/2)*k for y in Y]; Z=[z*k for z in Z]
    zb=[-1e18]*(S*S); px=bytearray([70])*(S*S)
    L=(-0.35,0.5,0.79)
    for t in range(0,len(T),3):
        a,b,cc=T[t],T[t+1],T[t+2]
        ax,ay,az=X[a],Y[a],Z[a]; bx,by,bz=X[b],Y[b],Z[b]; qx,qy,qz=X[cc],Y[cc],Z[cc]
        area=(bx-ax)*(qy-ay)-(by-ay)*(qx-ax)
        if area==0: continue
        ux,uy,uz=bx-ax,ay-by,bz-az; vx,vy,vz=qx-ax,ay-qy,qz-az
        nx,ny,nz=uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx
        if nz<=0: continue
        l=math.sqrt(nx*nx+ny*ny+nz*nz) or 1
        g=int(35+205*max(0,(nx*L[0]+ny*L[1]+nz*L[2])/l))
        for y in range(max(0,int(min(ay,by,qy))),min(S-1,int(max(ay,by,qy))+1)+1):
            for x in range(max(0,int(min(ax,bx,qx))),min(S-1,int(max(ax,bx,qx))+1)+1):
                w1=((x+.5-ax)*(qy-ay)-(y+.5-ay)*(qx-ax))/area
                w2=((bx-ax)*(y+.5-ay)-(by-ay)*(x+.5-ax))/area
                if w1<-0.01 or w2<-0.01 or w1+w2>1.01: continue
                z=az+w1*(bz-az)+w2*(qz-az); i=y*S+x
                if z>zb[i]: zb[i]=z; px[i]=g
    return px
out=sys.argv[1]; files=sys.argv[2:]
sheet=bytearray([70])*(1680*420*len(files))
for r,p in enumerate(files):
    V,T,attr=load(p)
    for q in range(4):
        px=render(V,T,q*math.pi/2)
        for y in range(420): o=(r*420+y)*1680+q*420; sheet[o:o+420]=px[y*420:(y+1)*420]
    print(os.path.basename(p),attr,flush=True)
png(out,1680,420*len(files),sheet)
