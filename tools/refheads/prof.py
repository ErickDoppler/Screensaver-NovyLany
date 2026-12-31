import os,pickle,math,sys
here=os.path.dirname(os.path.abspath(__file__))
ROOT=os.path.dirname(os.path.dirname(here)); WORK=os.path.join(ROOT,'build','refheads'); os.makedirs(WORK,exist_ok=True)
exec(open(os.path.join(here,'glbview.py')).read().split("out=sys.argv[1]")[0].split("def load")[0])
R,V,parts,T,base=pickle.load(open(os.path.join(WORK,'fitted.pkl'),'rb'))
def cut(P,tri,axis,val):
    segs=[]
    for t in tri:
        p=[P[i] for i in t]; d=[q[axis]-val for q in p]; h=[]
        for i in range(3):
            j=(i+1)%3
            if (d[i]<0)!=(d[j]<0):
                f=d[i]/(d[i]-d[j]); h.append(tuple(p[i][c]+(p[j][c]-p[i][c])*f for c in range(3)))
        if len(h)==2: segs.append(h)
    return segs
S=560
def line(px,W,a,b,g,thick):
    n=int(max(abs(b[0]-a[0]),abs(b[1]-a[1])))+1
    for i in range(n+1):
        x=int(a[0]+(b[0]-a[0])*i/n); y=int(a[1]+(b[1]-a[1])*i/n)
        for dx in range(thick):
            for dy in range(thick):
                if 0<=x+dx<S and 0<=y+dy<S: px[(y+dy)*S+x+dx]=g
names=list(R)
mineT=[t for t in T if all(parts[i]<2 for i in t)]
def panel(name,axis,val,to,clip):
    px=bytearray([255])*(S*S)
    L,W,Tr,res=R[name]; tri=[tuple(Tr[i:i+3]) for i in range(0,len(Tr),3)]
    for P,tt,g,th in ((W,tri,150,2),(V,mineT,0,1)):
        for a,b in cut(P,tt,axis,val):
            if clip(a) and clip(b): line(px,S,to(a),to(b),g,th)
    return px
def sheet(path,axis,val,to,clip):
    out=bytearray([0])*(S*3*S*2)
    for i,n in enumerate(names):
        px=panel(n,axis,val,to,clip); r,c=divmod(i,3)
        for y in range(S-2): o=(r*S+y)*S*3+c*S; out[o:o+S-2]=px[y*S:y*S+S-2]
    png(path,S*3,S*2,out)
# midline profile: looks to the left of the picture
sheet(os.path.join(WORK,'profile.png'),0,0.0002,lambda p:((p[2]+0.145)*2500+30,(0.085-p[1])*2500),lambda p:p[2]<0.0 and -0.14<p[1]<0.085)
for nm,y in (('sec_eye',base[2][1]),('sec_nose',base[10][1]),('sec_mouth',base[11][1]),('sec_chin',base[15][1]+0.014)):
    sheet(os.path.join(WORK,nm+'.png'),1,y+0.0001,lambda p:(280+p[0]*3400,40+(p[2]+0.110)*3400),lambda p:p[2]<0.01)
