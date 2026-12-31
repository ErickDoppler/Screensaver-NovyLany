import os
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'fit.py')).read())
R=fit(mine(base))
M={n:measure(v[0]) for n,v in R.items()}
B=measure(mine(base)); PM=[measure(mine(p)) for p in pop]
print('residual mm',{n:round(v[3],1) for n,v in R.items()})
print('%-24s %6s %6s %6s |'%('(mm, eyes 62 apart)','base','popavg','popsd')+''.join('%9s'%n for n in M))
for k in next(iter(M.values())):
    if k in B:
        v=[p[k] for p in PM]; a=sum(v)/len(v); sd=(sum((q-a)**2 for q in v)/len(v))**.5
        s='%-24s %6.1f %6.1f %6.1f |'%(k,B[k],a,sd)
    else: s='%-24s %6s %6s %6s |'%(k,'-','-','-')
    print(s+''.join('%9.1f'%M[n][k] for n in M))
import pickle
pickle.dump((R,V,parts,T,base),open(os.path.join(WORK,'fitted.pkl'),'wb'))
