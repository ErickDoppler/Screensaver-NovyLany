# ref.py view out.png S name:pitch,yaw,roll[,cx,cy,zoom] ...   (degrees; cx, cy, zoom: the middle of the picture as a part of it)
import sys,math,struct,pickle,os
here=os.path.dirname(os.path.abspath(__file__))
ROOT=os.path.dirname(os.path.dirname(here)); WORK=os.path.join(ROOT,'build','refheads'); os.makedirs(WORK,exist_ok=True)
exec(open(os.path.join(here,'glbview.py')).read().split("out=sys.argv[1]")[0].split("sheet=bytearray")[0])
def turned(V,pitch,yaw,roll):
    p,y,r=map(math.radians,(pitch,yaw,roll))
    cy,sy,cp,sp,cr,sr=math.cos(y),math.sin(y),math.cos(p),math.sin(p),math.cos(r),math.sin(r)
    n=len(V)//3; O=[0.0]*(3*n)
    for i in range(n):
        x,h,z=V[3*i],V[3*i+1],V[3*i+2]
        x,z=cy*x+sy*z,-sy*x+cy*z
        h,z=cp*h-sp*z,sp*h+cp*z
        x,h=cr*x-sr*h,sr*x+cr*h
        O[3*i],O[3*i+1],O[3*i+2]=x,h,z
    return O
def frame(O,cx,cyy,zoom,S):
    X=O[0::3];Y=O[1::3]
    x0,x1,y0,y1=min(X),max(X),min(Y),max(Y); span=max(x1-x0,y1-y0)
    k=S/span*zoom; mx=x0+(x1-x0)/2+(cx-0.5)*span; my=y0+(y1-y0)/2-(cyy-0.5)*span
    return k,mx,my
def draw(O,T,k,mx,my,S):
    n=len(O)//3
    X=[(O[3*i]-mx)*k+S/2 for i in range(n)]; Y=[S/2-(O[3*i+1]-my)*k for i in range(n)]; Z=[O[3*i+2]*k for i in range(n)]
    zb=[-1e18]*(S*S); px=bytearray([70])*(S*S); L=(-0.35,0.45,0.82)
    for t in range(0,len(T),3):
        a,b,c=T[t],T[t+1],T[t+2]
        ax,ay,bx,by,qx,qy=X[a],Y[a],X[b],Y[b],X[c],Y[c]
        if max(ax,bx,qx)<0 or min(ax,bx,qx)>S or max(ay,by,qy)<0 or min(ay,by,qy)>S: continue
        area=(bx-ax)*(qy-ay)-(by-ay)*(qx-ax)
        if area==0: continue
        az,bz,qz=Z[a],Z[b],Z[c]
        ux,uy,uz=bx-ax,ay-by,bz-az; vx,vy,vz=qx-ax,ay-qy,qz-az
        nx,ny,nz=uy*vz-uz*vy,uz*vx-ux*vz,ux*vy-uy*vx
        if nz<=0: continue
        l=math.sqrt(nx*nx+ny*ny+nz*nz) or 1
        g=int(30+215*max(0,(nx*L[0]+ny*L[1]+nz*L[2])/l))
        for y in range(max(0,int(min(ay,by,qy))),min(S-1,int(max(ay,by,qy))+1)+1):
            for x in range(max(0,int(min(ax,bx,qx))),min(S-1,int(max(ax,bx,qx))+1)+1):
                w1=((x+.5-ax)*(qy-ay)-(y+.5-ay)*(qx-ax))/area
                w2=((bx-ax)*(y+.5-ay)-(by-ay)*(x+.5-ax))/area
                if w1<-0.01 or w2<-0.01 or w1+w2>1.01: continue
                z=az+w1*(bz-az)+w2*(qz-az); i=y*S+x
                if z>zb[i]: zb[i]=z; px[i]=g
    return px,zb
def cached(name):
    c=os.path.join(WORK,name+'.pkl')
    if os.path.exists(c): return pickle.load(open(c,'rb'))
    p=os.path.join(ROOT,'docs','Models','Lady',name+'.glb')
    V,T,_=load(p if os.path.exists(p) else os.path.join(ROOT,'docs','Models','MAN',name+'.glb'))
    pickle.dump((array('f',V),array('I',T)),open(c,'wb')); return V,T
def one(spec,S):
    name,v=spec.split(':'); v=[float(q) for q in v.split(',')]
    cx,cyy,zoom=(v[3:6] if len(v)>3 else (0.5,0.5,0.95))
    V,T=cached(name); O=turned(V,v[0],v[1],v[2]); k,mx,my=frame(O,cx,cyy,zoom,S)
    px,zb=draw(O,T,k,mx,my,S)
    return name,O,T,k,mx,my,px,zb
if __name__=='__main__' and sys.argv[1]=='view':
    out=sys.argv[2]; S=int(sys.argv[3]); specs=sys.argv[4:]
    cols=min(3,len(specs)); rows=(len(specs)+cols-1)//cols
    W=S*cols; sheet=bytearray([70])*(W*S*rows)
    for i,sp in enumerate(specs):
        px=one(sp,S)[6]
        for g in range(1,10):      # ticks every tenth, at the rim
            q=g*S//10
            for d in range(14 if g!=5 else 26): px[q*S+d]=255; px[d*S+q]=255
        r,c=divmod(i,cols)
        for y in range(S): o=(r*S+y)*W+c*S; sheet[o:o+S]=px[y*S:(y+1)*S]
    png(out,W,S*rows,sheet)
