import sys,os,math
here=os.path.dirname(os.path.abspath(__file__))
ROOT=os.path.dirname(os.path.dirname(here)); WORK=os.path.join(ROOT,'build','refheads'); os.makedirs(WORK,exist_ok=True)
exec(open(os.path.join(here,'ref.py')).read().replace("if __name__=='__main__' and sys.argv[1]=='view':","if False:"))
# picked in the pictures (620 px): pupil R,L; corners outerR,innerR,innerL,outerL; root; tip; base; alarR,alarL; mouthR,L; lipUp; lipLow; chin
NAMES="outR inR inL outL root tip base alR alL moR moL lipU lipL chin".split()
P={
'Woman2':("28,18,-15,0.45,0.50,1.8",[(285,268),(392,262),(538,245),(612,222),(455,240),(478,352),(482,385),(422,372),(538,352),(400,494),(568,440),(482,455),(500,515),(525,605)]),
'Woman3':("28,0,0,0.50,0.45,1.8",[(105,262),(215,268),(325,268),(425,262),(270,250),(258,385),(258,412),(208,395),(315,395),(175,497),(355,495),(250,468),(250,530),(245,612)]),
'Woman4':("45,0,0,0.52,0.45,1.7",[(115,235),(230,240),(370,238),(482,232),(295,225),(295,378),(295,408),(238,385),(358,385),(210,470),(395,462),(305,448),(300,510),(300,592)]),
'Woman5':("25,-26,13,0.55,0.45,2.0",[(135,130),(250,148),(372,170),(488,188),(318,145),(285,275),(288,305),(228,278),(343,295),(180,380),(365,405),(275,355),(268,425),(232,555)]),
'OldLady1':("22,12,-9,0.45,0.50,1.9",[(145,248),(242,255),(375,255),(485,242),(310,240),(298,365),(298,395),(242,380),(365,380),(195,442),(440,448),(305,452),(305,520),(305,578)]),
'OldLady2':("30,6,-5,0.47,0.52,2.0",[(110,122),(200,115),(330,108),(428,88),(265,100),(255,215),(265,242),(200,228),(330,220),(150,315),(410,295),(268,308),(280,365),(280,455)]),
}
# mine
base={}; pop=[]; V=[]; parts=[]; T=[]; cur=None
for l in open(os.path.join(WORK,os.environ.get('MINE','mine.txt'))):
    a=l.split()
    if a[0]=='face': cur=base if a[1]=='base' else {}; 
    if a[0]=='face' and a[1]!='base': pop.append(cur)
    elif a[0]=='m': cur[int(a[1])]=tuple(map(float,a[2:5]))
    elif a[0]=='v': V.append(tuple(map(float,a[1:4]))); parts.append(int(a[4]))
    elif a[0]=='t': T.append(tuple(map(int,a[1:4])))
EyeL,EyeR,InL,InR,OutL,OutR,BrL,BrR,Root,Tip,Base,MoL,MoR,LipU,LipL,Chin,JawL,JawR,BoneL,BoneR,EarL,EarR=range(22)
def mine(m): return {'outR':m[OutR],'inR':m[InR],'inL':m[InL],'outL':m[OutL],'root':m[Root],'tip':m[Tip],'base':m[Base],'moR':m[MoR],'moL':m[MoL],'lipU':m[LipU],'lipL':m[LipL],'chin':m[Chin]}
def sub(a,b): return (a[0]-b[0],a[1]-b[1],a[2]-b[2])
def dist(a,b): return math.sqrt(sum(q*q for q in sub(a,b)))
def mean(p): return tuple(sum(q[i] for q in p)/len(p) for i in range(3))
def similar(src,dst):
    cs,cd=mean(src),mean(dst); A=[sub(p,cs) for p in src]; B=[sub(p,cd) for p in dst]
    M=[[sum(a[i]*b[j] for a,b in zip(A,B)) for j in range(3)] for i in range(3)]
    (xx,xy,xz),(yx,yy,yz),(zx,zy,zz)=M
    N=[[xx+yy+zz,yz-zy,zx-xz,xy-yx],[yz-zy,xx-yy-zz,xy+yx,zx+xz],[zx-xz,xy+yx,-xx+yy-zz,yz+zy],[xy-yx,zx+xz,yz+zy,-xx-yy+zz]]
    sh=sum(abs(v) for r in N for v in r); q=[1.0,0.1,0.1,0.1]
    for _ in range(3000):
        q=[sum(N[i][j]*q[j] for j in range(4))+sh*q[i] for i in range(4)]; n=math.sqrt(sum(v*v for v in q)); q=[v/n for v in q]
    w,x,y,z=q
    R=[[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]
    rot=lambda p: tuple(sum(R[i][j]*p[j] for j in range(3)) for i in range(3))
    s=sum(sum(a*b for a,b in zip(rot(p),d)) for p,d in zip(A,B))/sum(v*v for p in A for v in p)
    return lambda p: tuple(s*c+d for c,d in zip(rot(sub(p,cs)),cd))
def fit(marks):
    out={}
    for name,(view,pts) in P.items():
        n,O,T_,k,mx,my,px,zb=one(name+':'+view,620)
        L={}
        for nm,(u,v) in zip(NAMES,pts):
            best=None
            for r in range(0,14):
                c=[zb[(v+dy)*620+u+dx] for dy in range(-r,r+1) for dx in range(-r,r+1) if 0<=u+dx<620 and 0<=v+dy<620 and zb[(v+dy)*620+u+dx]>-1e17]
                if c: best=sorted(c)[len(c)//2]; break
            L[nm]=(-((u-310)/k+mx),(310-v)/k+my,-(best/k))
        use=['outR','inR','inL','outL','root','base','chin']
        S=similar([L[q] for q in use],[marks[q] for q in use])
        L={q:S(p) for q,p in L.items()}
        W=[S((-O[3*i],O[3*i+1],-O[3*i+2])) for i in range(len(O)//3)]
        out[name]=(L,W,T_,sum(dist(L[q],marks[q]) for q in use)/len(use)*1000)
    return out
def measure(L):
    eR=mean([L['outR'],L['inR']]); eL=mean([L['outL'],L['inL']]); ey=(eR[1]+eL[1])/2
    io=dist(eR,eL)
    m={'eye width':(dist(L['outR'],L['inR'])+dist(L['outL'],L['inL']))/2,'between inner corners':dist(L['inR'],L['inL']),'eye slant':((L['outR'][1]-L['inR'][1])+(L['outL'][1]-L['inL'][1]))/2,
       'eyes to nose base':ey-L['base'][1],'eyes to mouth':ey-(L['moR'][1]+L['moL'][1])/2,'eyes to chin':ey-L['chin'][1],
       'nose length':dist(L['root'],L['base']),'tip before the base':L['base'][2]-L['tip'][2],'tip above the base':L['tip'][1]-L['base'][1],
       'mouth width':dist(L['moR'],L['moL']),'philtrum':dist(L['base'],L['lipU']),'lips':dist(L['lipU'],L['lipL']),'lip to chin':dist(L['lipL'],L['chin']),
       'root behind tip':L['root'][2]-L['tip'][2],'chin behind lip':L['chin'][2]-L['lipU'][2]}
    if 'alR' in L: m['nose width']=dist(L['alR'],L['alL'])
    return {k:v*1000/(io*1000)*62.0 for k,v in m.items()}
