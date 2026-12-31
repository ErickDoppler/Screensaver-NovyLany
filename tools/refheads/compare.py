# The reference heads (left of each pair) beside generated ones (right), from the same places, shaded alike.
#   lanyfaces build/refheads/heads.txt heads     then     python tools/refheads/compare.py
import os,sys,pickle,math
here=os.path.dirname(os.path.abspath(__file__))
ROOT=os.path.dirname(os.path.dirname(here)); WORK=os.path.join(ROOT,'build','refheads')
exec(open(os.path.join(here,'glbview.py')).read().split("out=sys.argv[1]")[0].split("def load")[0])
R,V,parts,T,base=pickle.load(open(os.path.join(WORK,'fitted.pkl'),'rb'))
heads=[]
for l in open(os.path.join(WORK,'heads.txt')):
    a=l.split()
    if a[0]=='face': heads.append(({},[]))
    elif a[0]=='m': heads[-1][0][int(a[1])]=tuple(map(float,a[2:5]))
    else: heads[-1][1].append(tuple(map(float,a[1:4])))
def ball(c,r=0.0124):
    P=[];t=[];na,nb=12,18
    for i in range(na+1):
        u=math.pi*i/na
        for j in range(nb):
            v=2*math.pi*j/nb; P.append((c[0]+r*math.sin(u)*math.cos(v),c[1]+r*math.cos(u),c[2]+r*math.sin(u)*math.sin(v)))
    for i in range(na):
        for j in range(nb):
            a,b,cc,d=i*nb+j,i*nb+(j+1)%nb,(i+1)*nb+(j+1)%nb,(i+1)*nb+j; t+=[(a,b,cc),(a,cc,d)]
    return P,t
def withballs(m,v):
    P=list(v); tri=[t for t in T]
    for e in (0,1):
        q,s=ball(m[e]); n=len(P); P+=q; tri+=[tuple(n+i for i in t) for t in s]
    return P,tri
S=300
def render(P,tri,yaw,cen,half):
    # looked at from before (-z), turned about the upright
    c,s=math.cos(yaw),math.sin(yaw)
    Q=[]
    for x,y,z in P:
        x,y,z=x-cen[0],y-cen[1],z-cen[2]
        Q.append((-(c*x+s*z), y, -(-s*x+c*z)))
    k=S/(2*half); zb=[-1e18]*(S*S); px=bytearray([70])*(S*S); L=(-0.35,0.45,0.82)
    for a,b,cc in tri:
        A,B,C=Q[a],Q[b],Q[cc]
        ax,ay,bx,by,qx,qy=A[0]*k+S/2,S/2-A[1]*k,B[0]*k+S/2,S/2-B[1]*k,C[0]*k+S/2,S/2-C[1]*k
        if max(ax,bx,qx)<0 or min(ax,bx,qx)>S or max(ay,by,qy)<0 or min(ay,by,qy)>S: continue
        area=(bx-ax)*(qy-ay)-(by-ay)*(qx-ax)
        if area==0: continue
        u=[B[i]-A[i] for i in range(3)]; v=[C[i]-A[i] for i in range(3)]
        n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]); l=math.sqrt(sum(q*q for q in n)) or 1
        if n[2]<0: n=tuple(-q for q in n)
        g=int(30+215*max(0,sum(n[i]*L[i] for i in range(3))/l))
        for y in range(max(0,int(min(ay,by,qy))),min(S-1,int(max(ay,by,qy))+1)+1):
            for x in range(max(0,int(min(ax,bx,qx))),min(S-1,int(max(ax,bx,qx))+1)+1):
                w1=((x+.5-ax)*(qy-ay)-(y+.5-ay)*(qx-ax))/area; w2=((bx-ax)*(y+.5-ay)-(by-ay)*(x+.5-ax))/area
                if w1<-0.01 or w2<-0.01 or w1+w2>1.01: continue
                z=A[2]+w1*(B[2]-A[2])+w2*(C[2]-A[2]); i=y*S+x
                if z>zb[i]: zb[i]=z; px[i]=g
    return px
names=list(R)
views=[('front',0,(0,-0.02,0),0.105),('quarter',0.7,(0,-0.02,0),0.105),('profile',1.5708,(0,-0.02,-0.02),0.105),('eye',0,(-0.0315,0.012,-0.07),0.026),('mouth',0,(0,-0.058,-0.07),0.040)]
W=S*2*len(views)+4*len(views); H=(S+4)*len(names)
sheet=bytearray([255])*(W*H)
for r,n in enumerate(names):
    Lm,Wv,Tr,res=R[n]; rt=[tuple(Tr[i:i+3]) for i in range(0,len(Tr),3)]
    mm,mv=heads[r]; mP,mt=withballs(mm,mv)
    for c,(nm,yaw,cen,half) in enumerate(views):
        for side,(P,tri) in enumerate(((Wv,rt),(mP,mt))):
            px=render(P,tri,yaw,cen,half); x0=c*(2*S+4)+side*S
            for y in range(S): o=(r*(S+4)+y)*W+x0; sheet[o:o+S]=px[y*S:(y+1)*S]
    print(n,flush=True)
png(os.path.join(WORK,'compare_a.png'),W,(S+4)*3,sheet[:W*(S+4)*3])
png(os.path.join(WORK,'compare_b.png'),W,(S+4)*3,sheet[W*(S+4)*3:])
